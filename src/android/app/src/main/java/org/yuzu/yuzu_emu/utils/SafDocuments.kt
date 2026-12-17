// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

package org.yuzu.yuzu_emu.utils

import android.database.Cursor
import android.net.Uri
import android.os.Build
import android.provider.DocumentsContract
import androidx.annotation.Keep
import java.util.concurrent.ConcurrentHashMap
import org.yuzu.yuzu_emu.YuzuApplication

@Keep
class SafDocumentEntry(
    @JvmField val uri: String,
    @JvmField val name: String,
    @JvmField val mimeType: String,
    @JvmField val size: Long
)

/** Read-only document metadata and relationships, independent of emulation sessions. */
object SafDocuments {
    private val resolver get() = YuzuApplication.appContext.contentResolver
    private val parents = ConcurrentHashMap<String, String>()
    private val columns = arrayOf(
        DocumentsContract.Document.COLUMN_DOCUMENT_ID,
        DocumentsContract.Document.COLUMN_DISPLAY_NAME,
        DocumentsContract.Document.COLUMN_MIME_TYPE,
        DocumentsContract.Document.COLUMN_SIZE
    )

    private fun documentUri(uri: Uri): Uri =
        if (FileUtil.isRootTreeUri(uri)) {
            DocumentsContract.buildDocumentUriUsingTree(uri, DocumentsContract.getTreeDocumentId(uri))
        } else {
            uri
        }

    private fun entry(cursor: Cursor, uri: Uri): SafDocumentEntry {
        val sizeColumn = cursor.getColumnIndex(DocumentsContract.Document.COLUMN_SIZE)
        return SafDocumentEntry(
            uri.toString(),
            cursor.getString(1) ?: "",
            cursor.getString(2) ?: "",
            if (sizeColumn < 0 || cursor.isNull(sizeColumn)) -1 else cursor.getLong(sizeColumn)
        )
    }

    fun getEntry(uri: Uri): SafDocumentEntry? = try {
        val document = documentUri(uri)
        resolver.query(document, columns, null, null, null)?.use { cursor ->
            if (!cursor.moveToFirst()) return@use null
            val result = entry(cursor, document)
            if (result.size >= 0 || result.mimeType == DocumentsContract.Document.MIME_TYPE_DIR) {
                result
            } else {
                // Resolve unknown sizes only for the requested file, never while listing assets.
                val size = resolver.openFileDescriptor(document, "r")?.use { it.statSize } ?: -1
                SafDocumentEntry(result.uri, result.name, result.mimeType, size)
            }
        }
    } catch (e: Exception) {
        Log.debug("[SafDocuments] Cannot query document: ${e.message}")
        null
    }

    /** Null distinguishes an inaccessible directory from a successfully enumerated empty one. */
    fun listChildren(uri: Uri): Array<SafDocumentEntry>? = try {
        val parent = documentUri(uri)
        val childrenUri = DocumentsContract.buildChildDocumentsUriUsingTree(
            parent,
            DocumentsContract.getDocumentId(parent)
        )
        resolver.query(childrenUri, columns.copyOf(3), null, null, null)?.use { cursor ->
            val entries = ArrayList<SafDocumentEntry>()
            while (cursor.moveToNext()) {
                val child = DocumentsContract.buildDocumentUriUsingTree(parent, cursor.getString(0))
                entries.add(entry(cursor, child))
            }
            // Keep only relationships actually returned by this enumeration. No recursive scan.
            parents.entries.removeAll { it.value == parent.toString() }
            entries.forEach { parents[it.uri] = parent.toString() }
            entries.toTypedArray()
        }
    } catch (e: Exception) {
        Log.debug("[SafDocuments] Cannot enumerate directory: ${e.message}")
        null
    }

    private fun parentInTree(uri: Uri): Uri? {
        val target = documentUri(uri)
        val rootId = DocumentsContract.getTreeDocumentId(target)
        val targetId = DocumentsContract.getDocumentId(target)
        if (targetId == rootId) return null
        parents[target.toString()]?.let { return Uri.parse(it) }
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.O) return null

        // Document IDs are opaque. Only the provider can describe their ancestry.
        val path = DocumentsContract.findDocumentPath(resolver, target)?.path ?: return null
        if (path.size < 2 || path.first() != rootId || path.last() != targetId) return null
        val parent = DocumentsContract.buildDocumentUriUsingTree(target, path[path.size - 2])
        parents[target.toString()] = parent.toString()
        return parent
    }

    fun getParent(uri: Uri): Uri? {
        if (DocumentsContract.isTreeUri(uri)) {
            return try {
                parentInTree(uri)
            } catch (e: Exception) {
                Log.debug("[SafDocuments] Provider cannot resolve parent: ${e.message}")
                null
            }
        }

        // A single-document URI may also be covered by an existing folder grant.
        // A file-only grant cannot authorize sibling discovery.
        val documentId = try {
            DocumentsContract.getDocumentId(uri)
        } catch (_: Exception) {
            return null
        }
        for (grant in resolver.persistedUriPermissions) {
            if (!grant.isReadPermission || !DocumentsContract.isTreeUri(grant.uri) ||
                grant.uri.authority != uri.authority
            ) continue
            try {
                val target = DocumentsContract.buildDocumentUriUsingTree(grant.uri, documentId)
                parentInTree(target)?.let { return it }
            } catch (_: Exception) {
                // The provider rejects targets outside this grant, or cannot report a path.
            }
        }
        return null
    }
}

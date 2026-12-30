#ifndef HOPNOTE_TEXTPACK_H
#define HOPNOTE_TEXTPACK_H

#include "store.h"

/*
 * Export a single page (and its image/<doc>/ & assets/<doc>/ files) as a
 * TextBundle v2 .textpack archive (standard UTF-8 ZIP).
 * Returns 1 on success, 0 on failure.
 */
int textpack_export_page(const CsStore *st, int page_idx, const wchar_t *out_path, int *out_asset_cnt);

/*
 * Import a .textpack (or .mdz) archive into the current CsStore:
 * extracts text.md (or first .md/.txt) as a new page, unpacks assets/ into
 * image/<doc>/ (images) and assets/<doc>/ (other files), and rewrites links.
 * Returns 1 on success, 0 on failure.
 */
int textpack_import_file(CsStore *st, const wchar_t *in_path, int *out_page_idx, int *out_asset_cnt);

#endif /* HOPNOTE_TEXTPACK_H */

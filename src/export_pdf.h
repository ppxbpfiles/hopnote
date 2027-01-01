#ifndef HOPNOTE_EXPORT_PDF_H
#define HOPNOTE_EXPORT_PDF_H

#include <windows.h>
#include "store.h"
#include "render.h"

/* Export the entire project (in the given sort_mode order) to a multi-page A4 PDF
 * with a printable Table of Contents and PDF left-pane Outlines mirroring the tree.
 * Returns number of PDF pages written (>0) on success, 0 on failure. */
int hopnote_export_project_pdf(
    HWND owner,
    const CsStore *st,
    const CsRenderCtx *base_rc,
    const wchar_t *project_name,
    int sort_mode,
    const wchar_t *out_pdf_path,
    int ui_lang);

#endif /* HOPNOTE_EXPORT_PDF_H */

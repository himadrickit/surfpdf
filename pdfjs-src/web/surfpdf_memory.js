/* surfpdf rendering/memory settings.
 * Edit and run `make pdfjs && sudo make install` after changes.
 * Smaller values use less page/canvas memory but can cause more re-rendering.
 * These do not cap total WebKit, worker, decoded-image, or PDF file memory.
 */

/* Minimum number of rendered page views kept for quick back/forward scrolling.
 * The viewer may retain more so that every visible page and its neighbours fit. */
const SURFPDF_PAGE_CACHE_SIZE = 4;

/* Limit each page's base render canvas to ~4 megapixels (~16 MiB RGBA before
 * overhead). The detail canvas stays enabled to retain sharpness when zoomed,
 * so this is NOT a hard limit on total per-page or process memory. */
const SURFPDF_MAX_CANVAS_PIXELS = 4 * 1024 * 1024;

/* Run pdf.js's existing idle cleanup after this many milliseconds. */
const SURFPDF_IDLE_CLEANUP_MS = 15000;

export { SURFPDF_PAGE_CACHE_SIZE, SURFPDF_MAX_CANVAS_PIXELS, SURFPDF_IDLE_CLEANUP_MS };

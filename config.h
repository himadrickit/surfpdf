/* surfpdf config — see LICENSE for copyright and license details.
 *
 * Patterned after surf's config.def.h. Copy to config.h and edit;
 * `make` will not overwrite an existing config.h.
 */

/* Where the pdf.js GENERIC build (output of `npx gulp generic` in the
 * pdf.js tree, i.e. the contents of build/generic/) is installed.
 * Must contain web/viewer.html. See README.md for the build step. */
static char *pdfjsdir   = "/usr/local/share/surfpdf/pdfjs";

/* res/inject.js, installed alongside pdfjsdir (see Makefile) */
static char *injectjs   = "/usr/local/share/surfpdf/inject.js";

/* Viewer and GTK appearance: "light" or "dark". Rebuild after changes. */
static const char *theme = "light";

/* window title: "<title> - surfpdf" vs bare title */
static char *titlesuffix = " - surfpdf";

/* pixels per scroll-by-line step (scrollby()'s arg.i is a multiple
 * of this); the scroll-by-page fraction is just a literal .f on
 * each scrollpage() binding below, since static table initializers
 * have to be compile-time constants */
static int scrollstep = 80;

/* gg-style two-key sequences: max milliseconds between the two keys;
 * used by whichever flavour's table binds a key to firstpage() the
 * way vim.keyflavour's "g" does below */
static int chordtimeout = 600;

/* modifier 0 means no modifier */
#define MODKEY GDK_CONTROL_MASK

/* -----------------------------------------------------------------
 * Keyflavours
 *
 * Each flavour below is a COMPLETE, independent keymap: there's no
 * hidden merging or fallthrough between them beyond what WebKit/
 * pdf.js itself always does (a keypress surfpdf's active table
 * doesn't claim is simply never intercepted, so it reaches the page
 * and pdf.js handles it with its own built-in bindings, same as it
 * would in Firefox — that's true for every flavour, not just
 * firefox.keyflavour). Pick the active one at startup with
 * `keyflavour` below, or override per-run with `-k <name>`. Add as
 * many flavours/tables as you like; wire a new one into surfpdf.c's
 * keypress() the same way the two below are.
 *
 * Unmodified single letters are safe in any of these tables: the
 * native side ignores all of them whenever a text field (e.g.
 * pdf.js's own find box) has focus, so typing still works there
 * regardless of which flavour is active.
 * ----------------------------------------------------------------- */

enum { FLAVOUR_FIREFOX, FLAVOUR_VIM };
static int keyflavour = FLAVOUR_VIM;

/* firefox.keyflavour — pdf.js's own bindings already cover normal
 * browsing (arrows, Home/End, Page Up/Down, Ctrl+F, Ctrl +/-/0,
 * Ctrl+P, ...), so this table is just a few extra conveniences
 * pdf.js doesn't bind itself. Add/remove freely. */
static Key firefoxkeys[] = {
    /* keyval          function          arg */
    { GDK_KEY_o,           openfile,         { 0 } },
    { GDK_KEY_y,           clipboard,        { 0 } },
    { GDK_KEY_q,           quit,             { 0 } },
};

/* vim.keyflavour */
static Key vimkeys[] = {
    /* keyval          function          arg */
    { GDK_KEY_j,           scrollby,         { .i = +1 } },
    { GDK_KEY_k,           scrollby,         { .i = -1 } },
    { GDK_KEY_d,           scrollpage,       { .f = +0.5 } },
    { GDK_KEY_u,           scrollpage,       { .f = -0.5 } },
    { GDK_KEY_g,           firstpage,        { 0 } }, /* second key of "gg" */
    { GDK_KEY_G,           lastpage,         { 0 } },
    { GDK_KEY_h,           prevpage,         { 0 } },
    { GDK_KEY_l,           nextpage,         { 0 } },
    { GDK_KEY_n,           findagain,        { .b = FALSE } },
    { GDK_KEY_N,           findagain,        { .b = TRUE } },
    { GDK_KEY_slash,       openfind,         { 0 } },
    { GDK_KEY_Escape,      closefind,        { 0 } },
    { GDK_KEY_i,           zoom,             { .i = +1 } },
    { GDK_KEY_o,           zoom,             { .i = -1 } },
    { GDK_KEY_equal,       zoom,             { .i = 0  } },
    { GDK_KEY_r,           rotate,           { .i = +1 } },
    { GDK_KEY_R,           rotate,           { .i = -1 } },
    { GDK_KEY_Tab,         togglesidebar,    { 0 } },
    { GDK_KEY_p,           presentation,     { 0 } },
    { GDK_KEY_O,           openfile,         { 0 } },
    { GDK_KEY_y,           clipboard,        { 0 } },
    { GDK_KEY_q,           quit,             { 0 } },
};

/* always-active bindings, independent of keyflavour (mirrors surf's
 * use of MODKEY so these never collide with page content) */
static MKey keys[] = {
    /* modifier   keyval       function     arg */
    { MODKEY,     GDK_KEY_n,       newwindow,   { 0 } },
    { MODKEY,     GDK_KEY_o,       openfile,    { 0 } },
    { MODKEY,     GDK_KEY_q,       quit,        { 0 } },
    { MODKEY,     GDK_KEY_w,       quit,        { 0 } },
};

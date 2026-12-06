/* Edit the colours and layout below, then run make. Values are ordinary CSS. */
#ifndef SURFPDF_CSS_H
#define SURFPDF_CSS_H
#include <glib.h>

typedef enum { CSS_THEME_LIGHT, CSS_THEME_DARK } CssTheme;

/* Dark mode colours */
#define CSS_DARK_ROOT \
":root { color-scheme: dark !important;" \
" --gb-bg: #282828; --gb-bg0: #1d2021; --gb-bg0s: #32302f;" \
" --gb-bg1: #3c3836; --gb-bg2: #504945; --gb-bg3: #665c54;" \
" --gb-fg: #ebdbb2; --gb-fg2: #d5c4a1; --gb-muted: #a89984;" \
" --gb-yellow: #fabd2f; --gb-green: #b8bb26; --gb-blue: #83a598; --gb-red: #fb4934;" \
" --gb-accent-hover: #c9cc3f;" \
" --shadow-strong: rgb(0 0 0 / 0.6); --shadow-medium: rgb(0 0 0 / 0.55);" \
" --shadow-soft: rgb(0 0 0 / 0.45); --toolbar-inner-glow: rgb(255 255 255 / 0.04); }\n"

/* Light mode colours */
#define CSS_LIGHT_ROOT \
":root { color-scheme: light !important;" \
" --gb-bg: #fbf1c7; --gb-bg0: #f9f5d7; --gb-bg0s: #f2e5bc;" \
" --gb-bg1: #ebdbb2; --gb-bg2: #d5c4a1; --gb-bg3: #bdae93;" \
" --gb-fg: #3c3836; --gb-fg2: #504945; --gb-muted: #7c6f64;" \
" --gb-yellow: #b57614; --gb-green: #79740e; --gb-blue: #076678; --gb-red: #9d0006;" \
" --gb-accent-hover: #98971a;" \
" --shadow-strong: rgb(60 56 54 / 0.22); --shadow-medium: rgb(60 56 54 / 0.20);" \
" --shadow-soft: rgb(60 56 54 / 0.18); --toolbar-inner-glow: rgb(255 255 255 / 0.35); }\n"

/* Toolbar placement and behaviour. Change these, then rebuild.
 * CSS_TOOLBAR_EDGE: "bottom" or "top".
 * CSS_TOOLBAR_AUTOHIDE: 1 to slide away, 0 to keep it visible.
 * CSS_TOOLBAR_REVEAL_PX: cursor distance from that edge which reveals it. */
#define CSS_TOOLBAR_EDGE "top"
#define CSS_TOOLBAR_AUTOHIDE 1
#define CSS_TOOLBAR_REVEAL_PX 90
#define CSS_STRINGIFY_INNER(x) #x
#define CSS_STRINGIFY(x) CSS_STRINGIFY_INNER(x)

/* Shared sizes for both themes. Use CSS lengths (px, rem, etc.). */
#define CSS_LAYOUT_ROOT \
":root {" \
" --config-toolbar-edge: " CSS_TOOLBAR_EDGE ";" \
" --config-toolbar-autohide: " CSS_STRINGIFY(CSS_TOOLBAR_AUTOHIDE) ";" \
" --config-toolbar-reveal: " CSS_STRINGIFY(CSS_TOOLBAR_REVEAL_PX) "px;" \
" --config-toolbar-bottom: 16px;" \
" --config-toolbar-height: 40px;" \
" --config-button-size: 32px;" \
" --config-toolbar-radius: 13px;" \
" --config-control-radius: 8px;" \
" --config-panel-radius: 12px;" \
" --config-sidebar-width: 300px;" \
" --config-document-bottom-padding: 104px; }\n"

/* Caller frees the returned CSS with g_free(). */
gchar *surfpdf_build_css(CssTheme theme);
#endif

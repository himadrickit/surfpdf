/* Edit the colours and layout below, then run make. Values are ordinary CSS. */
#ifndef SURFPDF_CSS_H
#define SURFPDF_CSS_H
#include <glib.h>

typedef enum { CSS_THEME_LIGHT, CSS_THEME_DARK } CssTheme;

/* Original default colours. Change the named values below and rebuild.
 * Legacy --gb-* variables in user.css also remain supported. */
/* Dark mode colours */
#define CSS_DARK_ROOT \
":root { color-scheme: dark !important;" \
" --surfpdf-surface: #282828; --surfpdf-canvas: #1d2021; --surfpdf-surface-raised: #32302f;" \
" --surfpdf-border: #3c3836; --surfpdf-border-strong: #504945; --surfpdf-scrollbar: #665c54;" \
" --surfpdf-text: #ebdbb2; --surfpdf-text-secondary: #d5c4a1; --surfpdf-text-muted: #a89984;" \
" --surfpdf-hover: #fabd2f; --surfpdf-accent: #b8bb26; --surfpdf-focus: #83a598; --surfpdf-warning: #fb4934;" \
" --surfpdf-accent-hover: #c9cc3f;" \
" --surfpdf-selection: rgb(69 133 136 / 0.65); --surfpdf-search-highlight: rgb(250 189 47 / 0.32);" \
" --surfpdf-search-selected: rgb(142 192 124 / 0.45);" \
" --shadow-strong: rgb(0 0 0 / 0.6); --shadow-medium: rgb(0 0 0 / 0.55);" \
" --shadow-soft: rgb(0 0 0 / 0.45); --toolbar-inner-glow: rgb(255 255 255 / 0.04); }\n"

/* Light mode colours */
#define CSS_LIGHT_ROOT \
":root { color-scheme: light !important;" \
" --surfpdf-surface: #fbf1c7; --surfpdf-canvas: #f9f5d7; --surfpdf-surface-raised: #f2e5bc;" \
" --surfpdf-border: #ebdbb2; --surfpdf-border-strong: #d5c4a1; --surfpdf-scrollbar: #bdae93;" \
" --surfpdf-text: #3c3836; --surfpdf-text-secondary: #504945; --surfpdf-text-muted: #7c6f64;" \
" --surfpdf-hover: #b57614; --surfpdf-accent: #79740e; --surfpdf-focus: #076678; --surfpdf-warning: #9d0006;" \
" --surfpdf-accent-hover: #98971a;" \
" --surfpdf-selection: rgb(69 133 136 / 0.65); --surfpdf-search-highlight: rgb(250 189 47 / 0.32);" \
" --surfpdf-search-selected: rgb(142 192 124 / 0.45);" \
" --shadow-strong: rgb(60 56 54 / 0.22); --shadow-medium: rgb(60 56 54 / 0.20);" \
" --shadow-soft: rgb(60 56 54 / 0.18); --toolbar-inner-glow: rgb(255 255 255 / 0.35); }\n"

/* Toolbar placement and behaviour. Change these, then rebuild.
 * CSS_TOOLBAR_EDGE: "bottom" or "top".
 * CSS_TOOLBAR_AUTOHIDE: 1 to slide away, 0 to keep it visible.
 * CSS_TOOLBAR_REVEAL_PX: cursor distance from that edge which reveals it. */
#define CSS_TOOLBAR_EDGE "bottom"
#define CSS_TOOLBAR_AUTOHIDE 1
#define CSS_TOOLBAR_REVEAL_PX 90
/* Sidebar slides in from the right when the pointer is near the edge.
 * Set AUTOHIDE to 0 to disable edge activation; Vim Tab can still toggle it. */
#define CSS_SIDEBAR_AUTOHIDE 1
#define CSS_SIDEBAR_REVEAL_PX 24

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
" --config-sidebar-autohide: " CSS_STRINGIFY(CSS_SIDEBAR_AUTOHIDE) ";" \
" --config-sidebar-reveal: " CSS_STRINGIFY(CSS_SIDEBAR_REVEAL_PX) "px;" \
" --config-sidebar-edge-offset: 12px;" \
" --config-document-bottom-padding: 104px; }\n"

/* Caller frees the returned CSS with g_free(). */
gchar *surfpdf_build_css(CssTheme theme);
#endif

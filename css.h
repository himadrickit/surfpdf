/* Edit the colours and layout below, then run make. Values are ordinary CSS. */
#ifndef SURFPDF_CSS_H
#define SURFPDF_CSS_H
#include <glib.h>

typedef enum { CSS_THEME_LIGHT, CSS_THEME_DARK } CssTheme;

/* Dark mode colours */
#define CSS_DARK_ROOT \
":root { color-scheme: dark !important;" \
" --gb-bg: #282828; --gb-bg0: #282828; --gb-bg0s: #32302f;" \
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

/* Shared sizes for both themes. Use CSS lengths (px, rem, etc.). */
#define CSS_LAYOUT_ROOT \
":root {" \
" --config-toolbar-bottom: 16px;" \
" --config-toolbar-height: 40px;" \
" --config-button-size: 32px;" \
" --config-toolbar-radius: 13px;" \
" --config-control-radius: 8px;" \
" --config-panel-radius: 12px;" \
" --config-document-bottom-padding: 104px; }\n"

/* Caller frees the returned CSS with g_free(). */
gchar *surfpdf_build_css(CssTheme theme);
#endif

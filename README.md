# surfpdf

A `surf`-style, suckless wrapper around Mozilla's pdf.js. Same idea as
surf-to-WebKit: the C binary is just window chrome (GTK3 window,
WebKit2GTK view, a one-line page/zoom indicator, a `config.h`
keybinding table). All actual PDF work — parsing, rendering, the
text layer, search, presentation mode — is pdf.js's, loaded from a
local GENERIC build.

```
surfpdf some.pdf
surfpdf https://example.com/some.pdf
surfpdf -k vim some.pdf      # vim.keyflavour's table (default)
surfpdf -k firefox some.pdf  # firefox.keyflavour's table
```

## Appearance and user CSS

Set `theme` to `"light"` or `"dark"` in `config.h` (copied from
`config.def.h`) and rebuild after changing it. Both modes include built-in
built-in stylesheets implemented in `css.c`. The original Gruvbox-style
colours are the defaults; the named variables can be edited for any palette.
Legacy `--gb-*` variables in user.css are supported. Edit the `CSS_DARK_ROOT`, `CSS_LIGHT_ROOT` and `CSS_LAYOUT_ROOT`
CSS values in `css.h`, then rebuild.
You can still edit `css.c` directly for more advanced rules. GTK dark mode depends on
your GTK theme. Neither theme recolors the PDF pages.

Optionally, surfpdf also loads `./user.css` from the working directory as a
WebKit user stylesheet, after the built-in CSS. Changes to this file only
require restarting surfpdf; no rebuild is needed. The included user.css is an empty example. Custom CSS can override the
selected theme, including forcing a different color scheme.

User CSS follows the WebKit user-origin cascade: use `!important` where
necessary to override the viewer's own styles, for example:

```css
:root { --toolbar-bg-color: #333 !important; }
```

Relative URLs inside injected CSS resolve against the viewer document, not
against `user.css`. The selected theme uses pdf.js's `color-scheme` support
and requires a WebKit version that supports its modern CSS `light-dark()`.

## Floating toolbar

In `css.h`, set `CSS_TOOLBAR_EDGE` to `"bottom"` or `"top"`,
`CSS_TOOLBAR_AUTOHIDE` to `1` or `0`, and `CSS_TOOLBAR_REVEAL_PX` to the
cursor activation distance. `CSS_LAYOUT_ROOT` contains toolbar dimensions,
edge offset and `--config-sidebar-width`. Rebuild and reinstall after edits.
The sidebar opens when the cursor reaches the right edge and closes after
leaving it. `CSS_SIDEBAR_AUTOHIDE` and `CSS_SIDEBAR_REVEAL_PX` configure this;
Vim Tab also toggles the sidebar. `--config-sidebar-width` controls its fixed
width. The toolbar stays visible while a toolbar panel is open. It requires the
updated `res/inject.js`; `make install` installs it.

## Memory and rendering

`pdfjs-src/web/surfpdf_memory.js` sets the minimum rendered-page cache,
base page-canvas pixel limit and idle cleanup delay. The defaults are four
cached pages, four megapixels per base canvas and 15 seconds. The page cache
can grow to fit the visible pages and nearby pages; the detail canvas remains
on to keep zoomed text readable. These settings do **not** cap total RAM:
WebKit processes, decoded images, the PDF, thumbnails and detail canvases
also use memory. Lower limits can make back-scrolling slower; raising the pixel
limit may improve base rendering quality. Changes require `make pdfjs` and
`sudo make install`. Compare actual RAM and scrolling with your PDFs, since
results depend on document content and WebKit.

## Page navigation

Press Ctrl+G in either keyflavour, or `gp` in Vim mode, to open the native
`:goto ` bar. Enter a page number and press Enter; Escape cancels. Vim's `gg`
and `G` still jump to the first and last pages. The pdf.js page-number and zoom
toolbar controls are hidden, but remain in the DOM because pdf.js uses them;
zoom shortcuts continue to work. Rebuild pdf.js with `make pdfjs` after updating
the viewer source, and run `make` and `make install` for the native changes.

For WebKitGTK image compatibility, the viewer requests pdf.js's non-offscreen
canvas and non-ImageDecoder paths. This is a fallback, not a guarantee for every
PDF. If an image is still missing, try another PDF viewer and provide the PDF
and any WebKit console errors for diagnosis.

## Architecture

```
surfpdf.c        GTK3 window + WebKit2GTK view + keypress -> JS calls
res/inject.js    runs inside the page; exposes window.__surfpdf.*()
                 for surfpdf.c to call, and posts page/zoom/focus
                 state back over a WebKitUserContentManager message
                 handler ("surfpdf")
pdf.js/web/      vendored GENERIC build of pdf.js (you build this,
                 see below) — viewer.html is loaded as
                 file://.../viewer.html?file=<url-encoded target>
```

surfpdf never touches a single byte of PDF content. It resolves
whatever you pass on the command line (a bare path, a `file://` URI,
or an `http(s)://` URL) to an absolute URI, URL-encodes it into
pdf.js's own `?file=` query parameter, and loads `viewer.html`. From
then on it's pdf.js's page; surfpdf only calls into
`window.__surfpdf.*()` (defined by `res/inject.js`) for keyboard
commands, and listens for `key=value;key=value`-style status
messages pdf.js's `eventBus` pushes back out.

### How the keybinding works

Exactly like surf: a `key-press-event` handler on the *window*
(not the webview) gets first look at every keypress, because GTK
runs user-connected signal handlers before a widget's own default
handler, which is what normally forwards the event down to the
focused child. So:

- `Ctrl`-prefixed bindings (new window, open, quit) are in `keys[]`
  in `config.h` and are always active regardless of keyflavour,
  modelled directly on surf's `MODKEY` table.
- each keyflavour (`firefox.keyflavour`'s `firefoxkeys[]`,
  `vim.keyflavour`'s `vimkeys[]`) is a separate, independent,
  unmodified-key table. Only the table matching the active
  `keyflavour` is ever consulted, and only while
  `res/inject.js` has told native (via `focusin`/`focusout`
  listeners) that no text field on the page currently has focus —
  otherwise every unmodified key is skipped so you can type
  normally into pdf.js's own find box.
- a keypress neither table claims returns `FALSE` from the
  handler, so GTK's default propagation continues and the keypress
  reaches the webview — i.e. pdf.js's own (arrow keys, `Ctrl+F`,
  `Ctrl+P`, `Ctrl +`/`-`/`0`, Home/End, Page Up/Down, ...) handling,
  same as it'd behave in Firefox. That's true no matter which
  keyflavour is active, which is why `firefox.keyflavour`'s own
  table only needs to add the handful of conveniences pdf.js
  doesn't already bind itself (see `config.def.h`).

Add or edit entries in either table freely — they're ordinary
`{ keyval, function, arg }` rows, and both draw from the same pool
of functions in `surfpdf.c` (`scrollby`, `gotoPage`-style helpers,
`zoom`, `rotate`, `openfind`, ...). You can also add a third
keyflavour of your own: give it a name and table in `config.h`, add
it to the `enum`, and wire a `case` for it into `keypress()`'s
`switch` in `surfpdf.c`.

## Building

You need `gtk+-3.0` and `webkit2gtk-4.1` development headers
(e.g. on Arch: `pacman -S gtk3 webkit2gtk-4.1`), and `node`/`npm`
for the one-time pdf.js build.

```
cp config.def.h config.h   # edit to taste, esp. pdfjsdir/injectjs
make pdfjs                 # npm ci && npx gulp generic in pdfjs-src/, into ./pdfjs/
make
sudo make install          # installs the binary, ./pdfjs/, and res/inject.js
```

`make pdfjs` is separate from the main build on purpose — it's an
npm step you'll only rerun when you want to rebuild/update pdf.js,
not on every `make`.

### Desktop integration

`make install` installs `surfpdf.desktop` in `${PREFIX}/share/applications`.
Register it as your default PDF viewer with:

```
xdg-mime default surfpdf.desktop application/pdf
```

Your desktop environment may need to refresh its application database (for
example, `update-desktop-database /usr/local/share/applications`) before the
entry appears. `make uninstall` removes the desktop entry.

### pdfjs-src/: a trimmed fork, not an upstream checkout

`pdfjs-src/` is vendored here, not cloned at build time — and it's
our own fork of [upstream pdf.js](https://github.com/mozilla/pdf.js),
not a copy of it. The PDF engine (`src/`, `web/`) is untouched; what's
cut is everything in `gulpfile.mjs`/`package.json` that upstream's
*other* build targets, test suite, and contributor tooling need but
the GENERIC viewer `make pdfjs` builds doesn't: upstream's `npm ci`
pulls 893 packages (~370MB, includes a bundled Puppeteer/Chromium for
testing); this fork's pulls ~350 (~75MB), and produces a
byte-for-byte identical `viewer.html`/`pdf.mjs`/`pdf.worker.mjs`. See
`pdfjs-src/README.md` for exactly what was removed and why, and how
to pull in upstream changes later without re-forking from scratch.

If you'd rather use an unmodified upstream pdf.js instead of this
fork, build one yourself:

```
git clone https://github.com/mozilla/pdf.js.git /tmp/pdfjs
cd /tmp/pdfjs && npm ci && npx gulp generic
```

and point `pdfjsdir` in `config.h` at the resulting `build/generic`
directory (it must contain `web/viewer.html`) instead of running
`make pdfjs`.

### Why webkit2gtk-4.1

`surfpdf.c` uses `webkit_web_view_evaluate_javascript()` (the
`WebKitUserContentManager`/JSC-based API) and
`webkit_javascript_result_get_js_value()` returning a `JSCValue *`,
which is the 4.0/4.1 ABI shape. `webkit2gtk-4.0` should work with
the same code (just change `PKGS` in `config.mk`); `webkitgtk-6.0`
(the GTK4 successor) has moved to GTK4 and a slightly different
API, and isn't supported here without further porting.

## Caveats / known rough edges

- No verified build in this environment: webkit2gtk/gtk3
  development headers weren't installable in the sandbox this was
  written in, so the C has been written carefully against the real
  pdf.js GENERIC build's actual API (confirmed by building pdf.js
  from source and grepping its output), but hasn't been compiled.
  Expect to fix a small typo or two on first `make`.
- Local files need `file://` access, which is why
  `allow-file-access-from-file-urls` and
  `allow-universal-access-from-file-urls` are force-enabled in
  `WebKitSettings` — this relaxes WebKit's usual same-origin
  restrictions for `file://` pages in general, which is normal for
  this kind of local-viewer app but worth knowing if you ever point
  the same `WebKitWebView` at anything else.
- Progress/download handling, cookies, history, and surf's other
  general-browsing features are deliberately not ported — this
  only ever loads one `viewer.html` per window.

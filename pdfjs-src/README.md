# pdf.js (surfpdf fork)

This is a fork of [Mozilla's pdf.js](https://github.com/mozilla/pdf.js),
trimmed down to just what `make pdfjs` (which runs `npx gulp generic`
here) actually needs. surfpdf only ever uses pdf.js's **GENERIC**
build — a plain viewer.html/viewer.mjs/pdf.mjs/pdf.worker.mjs bundle
loaded straight off disk — so everything that only exists to serve
pdf.js's *other* build targets, its test suite, or its own
contributor tooling has been cut.

**The PDF engine itself is untouched.** `src/` (parsing, rendering,
fonts, the text layer) and `web/` (the GENERIC viewer UI, including
`app.js`, `pdf_viewer.js`, annotations, search, the scripting/forms
sandbox) are byte-for-byte upstream. This fork changes `gulpfile.mjs`,
`package.json`, and which support directories/locales ship — not a
single line of pdf.js's own PDF-handling code. The build output is
identical: `viewer.html`/`pdf.mjs` came out byte-for-byte the same as
an unmodified upstream `npx gulp generic` build when this fork was
cut (`pdf.mjs`'s checksum differs only by the embedded git build
number/commit hash, which depends on whether the tree has real git
history — same version string either way).

## What was removed, and why

Upstream's `npm ci` pulls **893 packages** (~370MB) because
`package.json` is one dependency list shared by everything pdf.js's
`gulpfile.mjs` can do: its full Jasmine/vitest test suite (including
a bundled Puppeteer, i.e. a Chromium download), ESLint with a dozen
plugins, Stylelint, svglint, JSDoc + TypeScript for API docs, Istanbul
coverage, and more — none of which the `generic` task touches. This
fork's `npm ci` installs **~350 packages** (~75MB) and takes
single-digit seconds on a warm cache.

Concretely, this fork:

- **`gulpfile.mjs`**: deleted every `gulp.task()` except `default`,
  `clean`, `locale`, and `generic` (and `generic`'s own dependency
  chain: `createBuildNumber`, the scripting bundle, `buildGeneric`).
  Gone: `generic-legacy`, `components*`, `minified*`, `mozcentral`,
  `firefox`, `chromium`, `lib*`, `publish`, every `test`/`*test`
  variant, `benchmark`, every `lint-*`, `dev-wasm`, `dev-sandbox`,
  `server`, `importl10n`, `check_l10n`, `internal-viewer`, `docs`,
  `lint-docs`, `web` (gh-pages), `dist*`, `externaltest`,
  `coverage_search`, `release-brotli`, `jsdoc`, `types`. Also deleted
  the now-dead-code `renderDocs()`/`createChromiumPrefsSchema()`
  helper functions and their now-unused imports (`marked`,
  `highlight.js`, `istanbul-lib-*`, the docs page layout, the
  Chromium-prefs and coverage-format builders).
- **`package.json`**: trimmed `devDependencies` from 52 down to the
  ~18 packages the kept tasks actually import (`gulp`, `webpack`,
  `@babel/*`, `@fluent/*` for locale, `autoprefixer`/`postcss*`,
  `terser-webpack-plugin`, etc). Gone: `eslint*`, `stylelint*`,
  `jsdoc`, `typescript`/`tsc-alias`, `jasmine`/`vitest`/`@codspeed/*`,
  `puppeteer`, `prettier`, `svglint`, `marked`, `highlight.js`,
  `istanbul-*`, `gulp-zip`, `@napi-rs/canvas`, `@types/node`,
  `globals`, `babel-plugin-istanbul` (only ever used when a
  `COVERAGE` define is set, which the `generic` task never sets).
- **`l10n/`**: kept only `en-US` (surfpdf has no locale switcher;
  pdf.js's UI strings are all English here regardless). The other
  ~113 locale directories are upstream's, if you want them back.
- **`test/`, `examples/`, `docs/`, `.github/`, `extensions/{chromium,firefox}/`,
  `jsdoc.json`, `.svglintrc.js`, `.stylelintrc`/`.stylelintignore`/
  `stylelint-mozcentral.json`, `.prettierrc`/`.prettierignore`,
  `eslint.config.mjs`, `tsconfig.json`, `.puppeteerrc.json`,
  `codecov.yml`, `.git-blame-ignore-revs`, `.mailmap`**: deleted
  outright — test/lint/docs/CI configuration and fixtures with no
  bearing on the `generic` build.
- **`external/{eslint_plugins,importL10n,check_l10n,stylelint,ccov,
  chromium,dist}/`**: deleted — support code for the removed lint,
  l10n-import, coverage, Chromium-extension, and dist/publish tasks.
  `external/{builder,brotli,bidi,qcms,jbig2,openjpeg,quickjs,hellbox,
  bcmaps,iccs,cmapscompress}/` are untouched — the `generic` build
  actually bundles these (fonts, cmaps, wasm codecs).

## Updating from upstream

To pull in pdf.js changes later, don't re-fork from scratch:

```
git clone --depth 1 https://github.com/mozilla/pdf.js.git /tmp/pdfjs-upstream
# diff src/ and web/ against /tmp/pdfjs-upstream's - those are
# untouched here, so this should be a clean merge/copy
# then re-apply this fork's gulpfile.mjs/package.json/l10n trims
# (or just redo them against the new gulpfile.mjs, since upstream's
# task list does shift between releases)
```

## Building

```
npm ci
npx gulp generic
```

produces `build/generic/` exactly as upstream's `generic` task would
(`web/viewer.html`, `web/viewer.mjs`, `build/pdf.mjs`,
`build/pdf.worker.mjs`, cmaps, standard fonts, wasm codecs, ...).
surfpdf's own top-level `Makefile`'s `pdfjs` target runs exactly this
and copies the result into `../pdfjs/`.

## License

Apache-2.0, same as upstream pdf.js — see `LICENSE`/`AUTHORS`
(unchanged).

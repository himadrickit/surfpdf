# surfpdf - suckless surf-style wrapper around pdf.js
# See LICENSE file for copyright and license details.

include config.mk

SRC = surfpdf.c css.c
OBJ = ${SRC:.c=.o}

all: options surfpdf

options:
	@echo surfpdf build options:
	@echo "CFLAGS   = ${CFLAGS}"
	@echo "LDFLAGS  = ${LDFLAGS}"
	@echo "CC       = ${CC}"

config.h:
	cp config.def.h $@

.c.o:
	${CC} -c ${CFLAGS} $<

${OBJ}: config.mk css.h
surfpdf.o: config.h

surfpdf: ${OBJ}
	${CC} -o $@ ${OBJ} ${LDFLAGS}

clean:
	rm -f surfpdf ${OBJ}

# Remove generated pdf.js output and npm dependencies as well as the binary.
# Keep config.h and user.css: they may contain the user's customizations.
distclean: clean
	rm -rf pdfjs pdfjs-src/build pdfjs-src/node_modules

# Builds pdf.js's GENERIC viewer (the only pdf.js build flavour
# surfpdf uses) from the vendored, trimmed fork in ./pdfjs-src/ into
# ./pdfjs/, ready for `make install`.
#
# pdfjs-src/ is our own fork of upstream pdf.js (see pdfjs-src/README.md
# for what was cut and why): same src/ and web/ - same PDF engine,
# renderer, text layer, search, GENERIC viewer - just with every
# gulp task/devDependency the "generic" build doesn't touch removed
# (tests, eslint/stylelint, jsdoc, puppeteer, the full 49-locale
# l10n tree, etc). That's an ~850-package, ~300MB `npm ci` down to
# ~350 packages and well under a minute on a cold cache, with a
# byte-for-byte identical viewer.html/pdf.mjs/pdf.worker.mjs as
# output (verified against an unmodified upstream build when this
# fork was cut). Re-run `make pdfjs` any time pdfjs-src/ changes;
# to pull in a newer upstream pdf.js, see pdfjs-src/README.md's
# "Updating from upstream" section instead of re-forking from
# scratch.
pdfjs:
	rm -rf pdfjs
	cd pdfjs-src && npm ci && npx gulp generic
	cp -r pdfjs-src/build/generic pdfjs
	rm -rf pdfjs-src/build

install: surfpdf
	mkdir -p ${DESTDIR}${PREFIX}/bin
	cp -f surfpdf ${DESTDIR}${PREFIX}/bin
	chmod 755 ${DESTDIR}${PREFIX}/bin/surfpdf
	mkdir -p ${DESTDIR}${PREFIX}/share/surfpdf
	cp -f res/inject.js ${DESTDIR}${PREFIX}/share/surfpdf/inject.js
	if [ -d pdfjs ]; then \
		rm -rf ${DESTDIR}${PREFIX}/share/surfpdf/pdfjs; \
		cp -r pdfjs ${DESTDIR}${PREFIX}/share/surfpdf/pdfjs; \
	else \
		echo "warning: ./pdfjs not found - run 'make pdfjs' first, or point"; \
		echo "         pdfjsdir in config.h at your own pdf.js GENERIC build"; \
	fi
	mkdir -p ${DESTDIR}${PREFIX}/share/applications
	cp -f surfpdf.desktop ${DESTDIR}${PREFIX}/share/applications/surfpdf.desktop
	chmod 644 ${DESTDIR}${PREFIX}/share/applications/surfpdf.desktop
	mkdir -p ${DESTDIR}${MANPREFIX}/man1
	sed "s/VERSION/${VERSION}/g" < surfpdf.1 > ${DESTDIR}${MANPREFIX}/man1/surfpdf.1
	chmod 644 ${DESTDIR}${MANPREFIX}/man1/surfpdf.1

uninstall:
	rm -f ${DESTDIR}${PREFIX}/bin/surfpdf
	rm -rf ${DESTDIR}${PREFIX}/share/surfpdf
	rm -f ${DESTDIR}${MANPREFIX}/man1/surfpdf.1
	rm -f ${DESTDIR}${PREFIX}/share/applications/surfpdf.desktop

.PHONY: all options clean distclean pdfjs install uninstall

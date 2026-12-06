/* surfpdf JS bridge — injected into pdf.js's viewer.html as a WebKitUserScript.
 *
 * Exposes window.__surfpdf, the only surface the native side calls into
 * (via webkit_web_view_evaluate_javascript), and forwards page/zoom/focus
 * state back to native via window.webkit.messageHandlers.surfpdf.
 *
 * See README.md for the native <-> page contract.
 */
(function () {
	"use strict";

	/* Native side has no JSON parser (suckless: no extra dependency for
	 * a handful of flat key=value pairs), so encode messages as a
	 * simple ';'-joined, '='-separated string instead. */
	function post(obj) {
		try {
			var parts = [];
			for (var k in obj) parts.push(k + "=" + String(obj[k]));
			window.webkit.messageHandlers.surfpdf.postMessage(parts.join(";"));
		} catch (e) { /* message handler not ready yet */ }
	}

	function app() {
		return window.PDFViewerApplication;
	}

	function ready(fn) {
		var a = app();
		if (a && a.initializedPromise) {
			a.initializedPromise.then(fn);
		} else {
			document.addEventListener("webviewerloaded", function () {
				app().initializedPromise.then(fn);
			});
		}
	}

	/* ---- commands called from native (surfpdf.c) ---- */
	window.__surfpdf = {
		scrollBy: function (dy) {
			var el = document.getElementById("viewerContainer");
			if (el) el.scrollTop += dy;
		},
		scrollPageFraction: function (frac) {
			var el = document.getElementById("viewerContainer");
			if (el) el.scrollTop += el.clientHeight * frac;
		},
		gotoPage: function (n) {
			var a = app();
			if (!a) return;
			n = Math.max(1, Math.min(n, a.pagesCount));
			a.page = n;
		},
		firstPage: function () { this.gotoPage(1); },
		lastPage: function () { var a = app(); if (a) this.gotoPage(a.pagesCount); },
		nextPage: function () { var a = app(); if (a) a.pdfViewer.nextPage(); },
		prevPage: function () { var a = app(); if (a) a.pdfViewer.previousPage(); },
		zoomIn: function () { var a = app(); if (a) a.zoomIn(); },
		zoomOut: function () { var a = app(); if (a) a.zoomOut(); },
		zoomReset: function () { var a = app(); if (a) a.zoomReset(); },
		rotateCW: function () { var a = app(); if (a) a.rotatePages(90); },
		rotateCCW: function () { var a = app(); if (a) a.rotatePages(-90); },
		toggleSidebar: function () { var a = app(); if (a && a.pdfSidebar) a.pdfSidebar.toggle(); },
		presentationMode: function () { var a = app(); if (a) a.requestPresentationMode(); },
		openFind: function () { var a = app(); if (a && a.findBar) a.findBar.open(); },
		closeFind: function () { var a = app(); if (a && a.findBar) a.findBar.close(); },
		findAgain: function (backwards) {
			var a = app();
			if (!a || !a.findController || !a.findController.state) return;
			var state = a.findController.state;
			a.eventBus.dispatch("find", Object.assign({}, state, {
				source: window,
				type: "again",
				findPrevious: !!backwards,
			}));
		},
		copyCurrentUri: function () {
			var a = app();
			return a ? (a.url || "") : "";
		},
		isInputFocused: function () {
			var el = document.activeElement;
			if (!el) return false;
			var tag = el.tagName;
			return tag === "INPUT" || tag === "TEXTAREA" || el.isContentEditable;
		},
	};

	/* ---- state forwarded to native (numbers/bools only: the
	 * native parser is a plain key=value;key=value splitter with
	 * no escaping, so nothing free-text like a title or URL goes
	 * through here — the window title comes from document.title
	 * via WebKitWebView's own "notify::title" instead). */
	ready(function () {
		var a = app();
		post({ type: "page", page: a.page, pages: a.pagesCount });
		a.eventBus.on("pagechanging", function (evt) {
			post({ type: "page", page: evt.pageNumber, pages: a.pagesCount });
		});
		a.eventBus.on("scalechanging", function (evt) {
			post({ type: "scale", scale: Math.round(evt.scale * 100) });
		});
	});

	document.addEventListener("focusin", function (e) {
		post({ type: "focus", focused: window.__surfpdf.isInputFocused() });
	}, true);
	document.addEventListener("focusout", function (e) {
		post({ type: "focus", focused: false });
	}, true);
})();

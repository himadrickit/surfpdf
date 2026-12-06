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

	/* Reveal the floating toolbar near the configured top/bottom edge.
	 * With JS disabled or before initialization the CSS leaves it visible. */
	function setupToolbar() {
		var root = document.documentElement;
		var toolbar = document.getElementById("toolbarContainer");
		if (!root || !toolbar) return;
        /* Reparent so sliding the toolbar cannot move or hide the sidebar. */
        var sidebar = document.getElementById("viewsManager");
        var outer = document.getElementById("outerContainer");
        if (sidebar && outer && sidebar.parentElement !== outer) outer.appendChild(sidebar);
		var settings = getComputedStyle(root);
		var edge = settings.getPropertyValue("--config-toolbar-edge").trim() === "top" ? "top" : "bottom";
		var enabled = settings.getPropertyValue("--config-toolbar-autohide").trim() !== "0";
		var distance = parseFloat(settings.getPropertyValue("--config-toolbar-reveal"));
		if (!Number.isFinite(distance) || distance < 0) distance = 90;
		var nearEdge = false, overToolbar = false;
		root.setAttribute("data-surfpdf-edge", edge);

		function hasOpenPanel() {
			var panels = toolbar.querySelectorAll(".doorHanger, .doorHangerRight, .editorParamsToolbar, #viewsManager");
			for (var i = 0; i < panels.length; i++) {
				if (panels[i].getClientRects().length && getComputedStyle(panels[i]).visibility !== "hidden") return true;
			}
			return false;
		}
		function update() {
			var active = document.activeElement;
			var editing = active && toolbar.contains(active) && /^(INPUT|TEXTAREA|SELECT)$/.test(active.tagName);
			root.setAttribute("data-surfpdf-toolbar", !enabled || nearEdge || overToolbar || editing || hasOpenPanel() ? "visible" : "hidden");
		}
		document.addEventListener("pointermove", function (event) {
			nearEdge = edge === "top" ? event.clientY <= distance : event.clientY >= window.innerHeight - distance;
			overToolbar = toolbar.contains(event.target);
			update();
		}, { passive: true });
		document.addEventListener("focusin", update, true);
		document.addEventListener("focusout", function () { setTimeout(update, 0); }, true);
		window.addEventListener("resize", update);
		new MutationObserver(update).observe(toolbar, { subtree: true, attributes: true, attributeFilter: ["class", "hidden", "style"] });
		update();
	}
	if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", setupToolbar, { once: true });
	else setupToolbar();

	/* ---- commands called from native (surfpdf.c) ---- */
	window.__surfpdf = {
		scrollBy: function (amount) {
			var el = document.getElementById("viewerContainer"), a = app();
			if (!el) return;
			if (a && a.pdfViewer && a.pdfViewer.scrollMode === 1) el.scrollLeft += amount;
			else el.scrollTop += amount;
		},
		scrollPageFraction: function (frac) {
			var el = document.getElementById("viewerContainer"), a = app();
			if (!el) return;
			if (a && a.pdfViewer && a.pdfViewer.scrollMode === 1) el.scrollLeft += el.clientWidth * frac;
			else el.scrollTop += el.clientHeight * frac;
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
		toggleSidebar: function () {
			var a = app(), manager = a && (a.viewsManager || a.pdfSidebar);
			if (!manager) return;
			if (manager.isOpen) manager.close(); else manager.open();
		},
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

	/* Right-edge sidebar: use pdf.js's own open/close methods so thumbnails,
	 * outline and events continue to work. Hover can be disabled in css.h. */
	ready(function () {
		var a = app(), manager = a && (a.viewsManager || a.pdfSidebar);
		var sidebar = document.getElementById("viewsManager"), root = document.documentElement;
		if (!manager || !sidebar || !root) return;
		var style = getComputedStyle(root);
		if (style.getPropertyValue("--config-sidebar-autohide").trim() === "0") return;
		var distance = parseFloat(style.getPropertyValue("--config-sidebar-reveal"));
		if (!Number.isFinite(distance) || distance < 0) distance = 24;
		var timer = null, closeTimer = null, pointerInZone = false;
		function cancelClose() {
			clearTimeout(timer); clearTimeout(closeTimer);
			timer = closeTimer = null;
			root.setAttribute("data-surfpdf-sidebar", "open");
		}
		function open() {
			if (manager.isOpen) { cancelClose(); return; }
			clearTimeout(timer); clearTimeout(closeTimer);
			timer = closeTimer = null;
			root.setAttribute("data-surfpdf-sidebar", "closing");
			manager.open();
			requestAnimationFrame(function () { requestAnimationFrame(function () {
				if (manager.isOpen && pointerInZone) root.setAttribute("data-surfpdf-sidebar", "open");
			}); });
		}
		function scheduleClose() {
			if (!manager.isOpen || timer || closeTimer || pointerInZone) return;
			var active = document.activeElement;
			if (active && sidebar.contains(active) && /^(INPUT|TEXTAREA|SELECT)$/.test(active.tagName)) return;
			timer = setTimeout(function () {
				timer = null;
				root.setAttribute("data-surfpdf-sidebar", "closing");
				closeTimer = setTimeout(function () {
					closeTimer = null;
					if (manager.isOpen) manager.close();
					root.removeAttribute("data-surfpdf-sidebar");
				}, 230);
			}, 350);
		}
		document.addEventListener("pointermove", function (event) {
			pointerInZone = event.clientX >= window.innerWidth - distance || sidebar.contains(event.target);
			if (pointerInZone) open(); else scheduleClose();
		}, { passive: true });
		document.addEventListener("pointerleave", function () { pointerInZone = false; scheduleClose(); });
		sidebar.addEventListener("focusout", function () { setTimeout(scheduleClose, 0); }, true);
	});

	/* ---- state forwarded to native (numbers/bools only: the
	 * native parser is a plain key=value;key=value splitter with
	 * no escaping, so nothing free-text like a title or URL goes
	 * through here — the window title comes from document.title
	 * via WebKitWebView's own "notify::title" instead). */
	ready(function () {
		var a = app();
		function syncStatus() {
			var viewer = a.pdfViewer;
			var scale = viewer && viewer.currentScale;
			post({ type: "status", page: a.page || 0, pages: a.pagesCount || 0,
				scale: Number.isFinite(scale) && scale > 0 ? Math.round(scale * 100) : 0 });
		}
		/* A moved cached canvas can remain blank in WebKit even when pdf.js
		 * considers it rendered. On mode change invalidate only cached page
		 * canvases, preserving text/annotation/editor layers. pdf.js then
		 * renders visible pages in its normal priority order at the same zoom. */
		var modeRefreshFrame = 0;
		function scheduleModeRefresh() {
			var doc = a.pdfDocument, viewer = a.pdfViewer;
			if (!doc || !viewer) return;
			if (modeRefreshFrame) cancelAnimationFrame(modeRefreshFrame);
			modeRefreshFrame = requestAnimationFrame(function () {
				modeRefreshFrame = 0;
				if (a.pdfDocument !== doc || a.pdfViewer !== viewer) return;
				for (var page of viewer.getCachedPageViews()) {
					page.reset({ keepAnnotationLayer: true, keepAnnotationEditorLayer: true,
						keepXfaLayer: true, keepTextLayer: true });
				}
				viewer.update();
			});
		}
		a.eventBus.on("scrollmodechanged", scheduleModeRefresh);
		a.eventBus.on("spreadmodechanged", scheduleModeRefresh);
		a.eventBus.on("pagesinit", syncStatus);
		a.eventBus.on("pagesloaded", syncStatus);
		a.eventBus.on("documentloaded", syncStatus);
		a.eventBus.on("pagechanging", function (evt) {
			post({ type: "page", page: evt.pageNumber, pages: a.pagesCount });
		});
		a.eventBus.on("scalechanging", function (evt) {
			post({ type: "scale", scale: Math.round(evt.scale * 100) });
		});
		syncStatus();
	});

	document.addEventListener("focusin", function (e) {
		post({ type: "focus", focused: window.__surfpdf.isInputFocused() });
	}, true);
	document.addEventListener("focusout", function (e) {
		post({ type: "focus", focused: false });
	}, true);
})();

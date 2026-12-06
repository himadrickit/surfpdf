/* surfpdf - a surf-style, suckless wrapper around pdf.js
 * See LICENSE file for copyright and license details.
 *
 * surfpdf is to pdf.js roughly what surf is to WebKit: the thinnest
 * possible GTK/WebKit2GTK chrome around it. pdf.js does the actual
 * PDF parsing/rendering/text-layer/search work (loaded from a local
 * GENERIC build, see README.md); this file just gives it a window,
 * a title bar, a progress/page indicator, and a keyboard layer
 * (res/inject.js is the other half: the JS glue that lives inside
 * the page and talks back to us over a WebKitUserContentManager
 * script message handler).
 *
 * To understand surfpdf, start reading main().
 */
#include <gtk/gtk.h>
#include <webkit2/webkit2.h>
#include <jsc/jsc.h>
#include <signal.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <glib/gstdio.h>

#define LENGTH(x) (sizeof(x) / sizeof(x[0]))
#define CLEANMASK(mask) ((mask) & (GDK_CONTROL_MASK|GDK_SHIFT_MASK|GDK_MOD1_MASK))

typedef union Arg Arg;
union Arg {
	gboolean b;
	gint i;
	float f;
	const void *v;
};

typedef struct Client Client;

/* unmodified, single-key bindings. config.h defines one such table
 * per keyflavour (firefoxkeys[], vimkeys[], ...); only the table
 * matching the active keyflavour is consulted, and only while no
 * text field on the page has focus (see c->inputfocused) */
typedef struct {
	guint keyval;
	void (*func)(Client *c, const Arg *arg);
	const Arg arg;
} Key;

/* modifier-guarded bindings; always active regardless of keyflavour
 * or input focus, exactly like surf's keys[] table */
typedef struct {
	guint mod;
	guint keyval;
	void (*func)(Client *c, const Arg *arg);
	const Arg arg;
} MKey;

struct Client {
	GtkWidget *win, *vbox, *indicator, *gotoentry, *statusbar, *filename;
	WebKitWebView *view;
	char *title;
	char *target;      /* the pdf path/URI currently open, for reload/new-window/clipboard */
	gint page, pages;
	gint scale;        /* percent */
	gboolean inputfocused;
	gboolean gpending;  /* first 'g' of a "gg" chord seen, waiting for the second */
	gint64 gpendingsince; /* g_get_monotonic_time() when gpending was armed */
	Client *next;
};

static void clipboard(Client *c, const Arg *arg);
static void closefind(Client *c, const Arg *arg);
static Client *createclient(const char *target);
static void destroyclient(Client *c);
static void destroywin(GtkWidget *w, Client *c);
static void die(const char *fmt, ...);
static void eval(Client *c, const char *fmt, ...);
static void findagain(Client *c, const Arg *arg);
static void gotobar(Client *c);
static void gotoactivate(GtkEntry *entry, Client *c);
static void firstpage(Client *c, const Arg *arg);
static char *geturi(const char *target);
static gboolean keypress(GtkWidget *w, GdkEventKey *ev, Client *c);
static void lastpage(Client *c, const Arg *arg);
static void loadfile(Client *c, const char *target);
static void messagerecv(WebKitUserContentManager *m, WebKitJavascriptResult *r, Client *c);
static void newwindow(Client *c, const Arg *arg);
static void nextpage(Client *c, const Arg *arg);
static void openfile(Client *c, const Arg *arg);
static void openfind(Client *c, const Arg *arg);
static void presentation(Client *c, const Arg *arg);
static void prevpage(Client *c, const Arg *arg);
static void quit(Client *c, const Arg *arg);
static void rotate(Client *c, const Arg *arg);
static void scrollby(Client *c, const Arg *arg);
static void scrollpage(Client *c, const Arg *arg);
static void sigchld(int unused);
static void spawn(const char *const argv[]);
static void titlechanged(WebKitWebView *v, GParamSpec *ps, Client *c);
static void togglesidebar(Client *c, const Arg *arg);
static void update(Client *c);
static void updateindicator(Client *c);
static void userscript(WebKitUserContentManager *m);
static void userstyles(WebKitUserContentManager *m);
static void zoom(Client *c, const Arg *arg);

static Client *clients = NULL;
static char *progname;

#include "config.h"
#include "css.h"

void
die(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	exit(EXIT_FAILURE);
}

void
sigchld(int unused) {
	if (signal(SIGCHLD, sigchld) == SIG_ERR)
		die("surfpdf: can't install SIGCHLD handler\n");
	while (waitpid(-1, NULL, WNOHANG) > 0);
}

void
spawn(const char *const argv[]) {
	if (fork() == 0) {
		setsid();
		execvp(argv[0], (char *const *)argv);
		fprintf(stderr, "surfpdf: execvp %s", argv[0]);
		perror(" failed");
		exit(0);
	}
}

/* evaluate printf-style JS in the page; used for all __surfpdf.*()
 * calls so each binding in config.h is one line */
void
eval(Client *c, const char *fmt, ...) {
	va_list ap;
	char *script;

	va_start(ap, fmt);
	script = g_strdup_vprintf(fmt, ap);
	va_end(ap);
	webkit_web_view_evaluate_javascript(c->view, script, -1, NULL, NULL, NULL, NULL, NULL);
	g_free(script);
}

/* ---- vim-flavour actions (config.h's vimkeys[]) ---- */

void
scrollby(Client *c, const Arg *arg) {
	eval(c, "window.__surfpdf.scrollBy(%d)", arg->i * scrollstep);
}

void
scrollpage(Client *c, const Arg *arg) {
	eval(c, "window.__surfpdf.scrollPageFraction(%f)", (double)arg->f);
}

/* The command bar is native so it is available independently of pdf.js UI. */
void
gotobar(Client *c) {
    c->gpending = FALSE;
    gtk_entry_set_text(GTK_ENTRY(c->gotoentry), ":goto ");
    gtk_widget_show(c->gotoentry);
    gtk_widget_grab_focus(c->gotoentry);
    gtk_editable_set_position(GTK_EDITABLE(c->gotoentry), -1);
}

void
gotoactivate(GtkEntry *entry, Client *c) {
    const char *text = gtk_entry_get_text(entry), *digits;
    char *end;
    guint64 page;
    if (!g_str_has_prefix(text, ":goto ")) goto invalid;
    digits = text + 6;
    while (g_ascii_isspace(*digits)) digits++;
    if (!g_ascii_isdigit(*digits)) goto invalid;
    page = g_ascii_strtoull(digits, &end, 10);
    while (g_ascii_isspace(*end)) end++;
    if (*end || page < 1 || c->pages < 1 || page > (guint64)c->pages) goto invalid;
    eval(c, "window.__surfpdf.gotoPage(%u)", (unsigned int)page);
    gtk_widget_hide(c->gotoentry);
    gtk_widget_grab_focus(GTK_WIDGET(c->view));
    return;
invalid:
    gtk_widget_error_bell(GTK_WIDGET(entry));
    gtk_widget_set_tooltip_text(GTK_WIDGET(entry), "Enter :goto followed by a valid page number");
}

void
firstpage(Client *c, const Arg *arg) {
	(void)arg;
	eval(c, "window.__surfpdf.firstPage()");
}

void
lastpage(Client *c, const Arg *arg) {
	(void)arg;
	eval(c, "window.__surfpdf.lastPage()");
}

void
nextpage(Client *c, const Arg *arg) {
	(void)arg;
	eval(c, "window.__surfpdf.nextPage()");
}

void
prevpage(Client *c, const Arg *arg) {
	(void)arg;
	eval(c, "window.__surfpdf.prevPage()");
}

void
zoom(Client *c, const Arg *arg) {
	if (arg->i > 0)
		eval(c, "window.__surfpdf.zoomIn()");
	else if (arg->i < 0)
		eval(c, "window.__surfpdf.zoomOut()");
	else
		eval(c, "window.__surfpdf.zoomReset()");
}

void
rotate(Client *c, const Arg *arg) {
	eval(c, arg->i > 0 ? "window.__surfpdf.rotateCW()" : "window.__surfpdf.rotateCCW()");
}

void
togglesidebar(Client *c, const Arg *arg) {
	(void)arg;
	eval(c, "window.__surfpdf.toggleSidebar()");
}

void
presentation(Client *c, const Arg *arg) {
	(void)arg;
	eval(c, "window.__surfpdf.presentationMode()");
}

void
openfind(Client *c, const Arg *arg) {
	(void)arg;
	eval(c, "window.__surfpdf.openFind()");
}

void
closefind(Client *c, const Arg *arg) {
	(void)arg;
	eval(c, "window.__surfpdf.closeFind()");
}

void
findagain(Client *c, const Arg *arg) {
	eval(c, "window.__surfpdf.findAgain(%s)", arg->b ? "true" : "false");
}

void
clipboard(Client *c, const Arg *arg) {
	(void)arg;
	gtk_clipboard_set_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD),
			c->target ? c->target : "", -1);
}

void
quit(Client *c, const Arg *arg) {
	(void)arg;
	gtk_widget_destroy(c->win);
}

void
openfile(Client *c, const Arg *arg) {
	GtkWidget *dlg;
	GtkFileFilter *filter;
	(void)arg;

	dlg = gtk_file_chooser_dialog_new("Open PDF", GTK_WINDOW(c->win),
			GTK_FILE_CHOOSER_ACTION_OPEN,
			"_Cancel", GTK_RESPONSE_CANCEL, "_Open", GTK_RESPONSE_ACCEPT, NULL);
	filter = gtk_file_filter_new();
	gtk_file_filter_add_pattern(filter, "*.pdf");
	gtk_file_filter_set_name(filter, "PDF files");
	gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dlg), filter);
	if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
		char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
		loadfile(c, path);
		g_free(path);
	}
	gtk_widget_destroy(dlg);
}

void
newwindow(Client *c, const Arg *arg) {
	const char *argvec[4];
	(void)arg;

	argvec[0] = progname;
	argvec[1] = c && c->target ? c->target : NULL;
	argvec[argvec[1] ? 2 : 1] = NULL;
	spawn(argvec);
}

/* ---- page <-> native glue ---- */

/* turn a user-supplied target (bare path, relative path, file://
 * URI, or http(s):// URI) into an absolute URI pdf.js can fetch */
char *
geturi(const char *target) {
	char *cwd, *abspath, *uri;

	if (g_str_has_prefix(target, "http://") || g_str_has_prefix(target, "https://")
			|| g_str_has_prefix(target, "file://"))
		return g_strdup(target);
	if (g_path_is_absolute(target))
		return g_filename_to_uri(target, NULL, NULL);
	cwd = g_get_current_dir();
	abspath = g_build_filename(cwd, target, NULL);
	uri = g_filename_to_uri(abspath, NULL, NULL);
	g_free(cwd);
	g_free(abspath);
	return uri;
}

void
loadfile(Client *c, const char *target) {
	char *touri, *escaped, *viewer, *basename, *displayname;
	GFile *file;

	touri = geturi(target);
	escaped = g_uri_escape_string(touri, NULL, FALSE);
	viewer = g_strconcat("file://", pdfjsdir, "/web/viewer.html?file=", escaped, NULL);

	g_free(c->target);
	c->target = touri; /* keep the resolved URI, not the raw arg, for reload/new-window */
	file = g_file_new_for_uri(touri);
	basename = g_file_get_basename(file);
	displayname = basename ? g_filename_display_name(basename) : g_strdup(target);
	gtk_label_set_text(GTK_LABEL(c->filename), displayname);
	gtk_widget_set_tooltip_text(c->filename, displayname);
	g_free(displayname);
	g_free(basename);
	g_object_unref(file);
	c->page = c->pages = c->scale = 0;
	updateindicator(c);
	webkit_web_view_load_uri(c->view, viewer);

	g_free(escaped);
	g_free(viewer);
}

/* key=value;key=value messages posted by res/inject.js */
void
messagerecv(WebKitUserContentManager *m, WebKitJavascriptResult *r, Client *c) {
	JSCValue *jsval;
	char *str, **pairs, **kv;
	int i;
	(void)m;

	jsval = webkit_javascript_result_get_js_value(r);
	str = jsc_value_to_string(jsval);
	pairs = g_strsplit(str, ";", -1);
	for (i = 0; pairs[i]; i++) {
		kv = g_strsplit(pairs[i], "=", 2);
		if (kv[0] && kv[1]) {
			if (!strcmp(kv[0], "page"))
				c->page = atoi(kv[1]);
			else if (!strcmp(kv[0], "pages"))
				c->pages = atoi(kv[1]);
			else if (!strcmp(kv[0], "scale"))
				c->scale = atoi(kv[1]);
			else if (!strcmp(kv[0], "focused"))
				c->inputfocused = !strcmp(kv[1], "true");
		}
		g_strfreev(kv);
	}
	g_strfreev(pairs);
	g_free(str);
	updateindicator(c);
}

void
titlechanged(WebKitWebView *v, GParamSpec *ps, Client *c) {
	const char *t;
	(void)ps;

	t = webkit_web_view_get_title(v);
	g_free(c->title);
	c->title = g_strdup(t ? t : "surfpdf");
	update(c);
}

void
update(Client *c) {
	char *wintitle = g_strconcat(c->title ? c->title : "surfpdf", titlesuffix, NULL);
	gtk_window_set_title(GTK_WINDOW(c->win), wintitle);
	g_free(wintitle);
}

void
updateindicator(Client *c) {
	char *text;

	if (c->pages > 0 && c->scale > 0)
		text = g_strdup_printf(" [%d/%d]  %d%% ", c->page, c->pages, c->scale);
	else if (c->pages > 0)
		text = g_strdup_printf(" [%d/%d]  —%% ", c->page, c->pages);
	else
		text = g_strdup(" [—/—]  —% ");
	gtk_label_set_text(GTK_LABEL(c->indicator), text);
	g_free(text);
}

/* ---- keyboard ----
 *
 * Each keyflavour in config.h is a fully independent Key[] table;
 * matchflavourkey() below is the only place that knows how to walk
 * one. Whatever the active table doesn't claim is left unhandled
 * (FALSE), so GTK's normal propagation carries the keypress on down
 * to the webview and pdf.js handles it with its own bindings — that
 * happens for every flavour, not just firefox.keyflavour. */

static gboolean
matchflavourkey(Client *c, GdkEventKey *ev, const Key *tbl, guint n) {
	guint i;

	if (c->gpending) {
		c->gpending = FALSE;
		if ((g_get_monotonic_time() - c->gpendingsince) < (gint64)chordtimeout * 1000) {
			if (ev->keyval == GDK_KEY_g) {
				firstpage(c, NULL);
				return TRUE;
			}
			if (keyflavour == FLAVOUR_VIM && ev->keyval == GDK_KEY_p) {
				gotobar(c);
				return TRUE;
			}
		}
		/* chord broken: fall through and handle this key normally */
	}

	for (i = 0; i < n; i++) {
		if (ev->keyval != tbl[i].keyval)
			continue;
		if (ev->keyval == GDK_KEY_g && tbl[i].func == firstpage) {
			c->gpending = TRUE;
			c->gpendingsince = g_get_monotonic_time();
			return TRUE;
		}
		tbl[i].func(c, &tbl[i].arg);
		return TRUE;
	}
	return FALSE;
}

gboolean
keypress(GtkWidget *w, GdkEventKey *ev, Client *c) {
	guint i, mods;
	(void)w;

	mods = CLEANMASK(ev->state);

	/* Do not let viewer shortcuts steal text from the command entry. */
	if (gtk_widget_has_focus(c->gotoentry)) {
		if (ev->keyval == GDK_KEY_Escape) {
			gtk_widget_hide(c->gotoentry);
			gtk_widget_grab_focus(GTK_WIDGET(c->view));
			return TRUE;
		}
		return FALSE;
	}
	if (mods == GDK_CONTROL_MASK && ev->keyval == GDK_KEY_g) {
		gotobar(c);
		return TRUE;
	}

	/* MKey table: always active regardless of keyflavour, exactly surf-style */
	for (i = 0; i < LENGTH(keys); i++) {
		if (ev->keyval == keys[i].keyval && mods == keys[i].mod) {
			keys[i].func(c, &keys[i].arg);
			return TRUE;
		}
	}

	/* Shift is part of keyval (for example G and R), not a shortcut modifier. */
	if (c->inputfocused || (mods & ~GDK_SHIFT_MASK) != 0)
		return FALSE;

	switch (keyflavour) {
	case FLAVOUR_FIREFOX:
		return matchflavourkey(c, ev, firefoxkeys, LENGTH(firefoxkeys));
	case FLAVOUR_VIM:
		return matchflavourkey(c, ev, vimkeys, LENGTH(vimkeys));
	default:
		return FALSE;
	}
}

/* ---- setup ---- */

void
userscript(WebKitUserContentManager *m) {
	gchar *js;
	gsize len;
	GError *err = NULL;

	if (!g_file_get_contents(injectjs, &js, &len, &err))
		die("surfpdf: cannot read inject.js at %s (%s)\n", injectjs, err->message);
	webkit_user_content_manager_add_script(m, webkit_user_script_new(js,
			WEBKIT_USER_CONTENT_INJECT_TOP_FRAME,
			WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START, NULL, NULL));
	g_free(js);
}

void
userstyles(WebKitUserContentManager *m) {
    WebKitUserStyleSheet *sheet;
    gchar *css = NULL;
    gsize len;
    GError *err = NULL;
    const char *theme_css = !strcmp(theme, "dark") ? ":root { color-scheme: only dark !important; }"
                                  : ":root { color-scheme: only light !important; }";

    sheet = webkit_user_style_sheet_new(theme_css, WEBKIT_USER_CONTENT_INJECT_TOP_FRAME,
                                         WEBKIT_USER_STYLE_LEVEL_USER, NULL, NULL);
    webkit_user_content_manager_add_style_sheet(m, sheet);
    webkit_user_style_sheet_unref(sheet);

    /* Load the selected built-in theme; optional user.css follows it. */
    {
        gchar *builtin = surfpdf_build_css(!strcmp(theme, "dark") ? CSS_THEME_DARK : CSS_THEME_LIGHT);
        sheet = webkit_user_style_sheet_new(builtin, WEBKIT_USER_CONTENT_INJECT_TOP_FRAME,
                                            WEBKIT_USER_STYLE_LEVEL_USER, NULL, NULL);
        webkit_user_content_manager_add_style_sheet(m, sheet);
        webkit_user_style_sheet_unref(sheet);
        g_free(builtin);
    }

    if (!g_file_get_contents("./user.css", &css, &len, &err)) {
        if (!g_error_matches(err, G_FILE_ERROR, G_FILE_ERROR_NOENT))
            g_printerr("surfpdf: cannot read ./user.css: %s\n", err->message);
        g_clear_error(&err);
        return;
    }
    if (!g_utf8_validate(css, len, NULL) || memchr(css, '\0', len)) {
        g_printerr("surfpdf: ./user.css must be UTF-8 without NUL bytes\n");
        g_free(css);
        return;
    }
    sheet = webkit_user_style_sheet_new(css, WEBKIT_USER_CONTENT_INJECT_TOP_FRAME,
                                         WEBKIT_USER_STYLE_LEVEL_USER, NULL, NULL);
    webkit_user_content_manager_add_style_sheet(m, sheet);
    webkit_user_style_sheet_unref(sheet);
    g_free(css);
}

void
destroyclient(Client *c) {
	Client **pp;

	for (pp = &clients; *pp && *pp != c; pp = &(*pp)->next);
	if (*pp)
		*pp = c->next;
	g_free(c->title);
	g_free(c->target);
	g_free(c);
	if (!clients)
		gtk_main_quit();
}

/* GtkWidget "destroy" signal handlers are called as
 * handler(widget, user_data): the GtkWidget comes first and the
 * Client * given to g_signal_connect() second. destroyclient()
 * must therefore never be connected to "destroy" directly -- it
 * would receive the GtkWidget * as its Client * argument and
 * free() garbage fields at Client offsets inside the widget
 * ("free(): invalid size" abort on quit). Go through this
 * wrapper instead, like surf's destroywin(). */
void
destroywin(GtkWidget *w, Client *c) {
	(void)w;
	destroyclient(c);
}

Client *
createclient(const char *target) {
	Client *c;
	WebKitSettings *settings;
	WebKitUserContentManager *ucm;
	GdkGeometry hints;

	hints.min_width = 1;
	hints.min_height = 1;

	if (!(c = calloc(1, sizeof(Client))))
		die("surfpdf: cannot malloc\n");

	c->win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
	gtk_window_set_default_size(GTK_WINDOW(c->win), 900, 1100);
	gtk_window_set_wmclass(GTK_WINDOW(c->win), "surfpdf", "surfpdf");
	g_signal_connect(c->win, "destroy", G_CALLBACK(destroywin), c);
	g_signal_connect(c->win, "key-press-event", G_CALLBACK(keypress), c);

	ucm = webkit_user_content_manager_new();
	webkit_user_content_manager_register_script_message_handler(ucm, "surfpdf");
	g_signal_connect(ucm, "script-message-received::surfpdf", G_CALLBACK(messagerecv), c);
	userscript(ucm);
	userstyles(ucm);

	c->view = WEBKIT_WEB_VIEW(webkit_web_view_new_with_user_content_manager(ucm));
	g_signal_connect(c->view, "notify::title", G_CALLBACK(titlechanged), c);

	settings = webkit_web_view_get_settings(c->view);
	webkit_settings_set_allow_file_access_from_file_urls(settings, TRUE);
	webkit_settings_set_allow_universal_access_from_file_urls(settings, TRUE);
	webkit_settings_set_enable_developer_extras(settings, TRUE);

	c->vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
	gtk_container_add(GTK_CONTAINER(c->vbox), GTK_WIDGET(c->view));
	gtk_box_set_child_packing(GTK_BOX(c->vbox), GTK_WIDGET(c->view), TRUE, TRUE, 0, GTK_PACK_START);

	c->gotoentry = gtk_entry_new();
	gtk_widget_set_no_show_all(c->gotoentry, TRUE);
	gtk_entry_set_placeholder_text(GTK_ENTRY(c->gotoentry), ":goto page-number");
	g_signal_connect(c->gotoentry, "activate", G_CALLBACK(gotoactivate), c);
	gtk_box_pack_start(GTK_BOX(c->vbox), c->gotoentry, FALSE, FALSE, 0);

	/* Filename at the left, page/zoom at the right. Long names ellipsize. */
	c->statusbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
	c->filename = gtk_label_new("");
	gtk_label_set_xalign(GTK_LABEL(c->filename), 0.0f);
	gtk_label_set_ellipsize(GTK_LABEL(c->filename), PANGO_ELLIPSIZE_END);
	gtk_widget_set_margin_start(c->filename, 6);
	gtk_box_pack_start(GTK_BOX(c->statusbar), c->filename, TRUE, TRUE, 0);
	c->indicator = gtk_label_new(" ");
	gtk_label_set_xalign(GTK_LABEL(c->indicator), 1.0f);
	gtk_box_pack_end(GTK_BOX(c->statusbar), c->indicator, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(c->vbox), c->statusbar, FALSE, FALSE, 0);

	gtk_container_add(GTK_CONTAINER(c->win), c->vbox);
	gtk_window_set_geometry_hints(GTK_WINDOW(c->win), NULL, &hints, GDK_HINT_MIN_SIZE);

	updateindicator(c);
	gtk_widget_show_all(c->win);
	gtk_widget_grab_focus(GTK_WIDGET(c->view));

	c->title = g_strdup("surfpdf");
	c->next = clients;
	clients = c;

	if (target)
		loadfile(c, target);
	update(c);
	return c;
}

static void
usage(void) {
	die("usage: %s [-k vim|firefox] [file.pdf | url]\n", progname);
}

int
main(int argc, char *argv[]) {
	int i;
	const char *target = NULL;

	progname = argv[0];
	sigchld(0);
	gtk_init(&argc, &argv);
	if (strcmp(theme, "light") && strcmp(theme, "dark"))
		die("surfpdf: theme in config.h must be light or dark\n");
	g_object_set(gtk_settings_get_default(), "gtk-application-prefer-dark-theme",
	             !strcmp(theme, "dark"), NULL);

	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-k") && i + 1 < argc) {
			i++;
			if (!strcmp(argv[i], "vim"))
				keyflavour = FLAVOUR_VIM;
			else if (!strcmp(argv[i], "firefox"))
				keyflavour = FLAVOUR_FIREFOX;
			else
				usage();
		} else if (!strcmp(argv[i], "-v")) {
			die("surfpdf-" VERSION "\n");
		} else if (argv[i][0] == '-') {
			usage();
		} else {
			target = argv[i];
		}
	}

	createclient(target);
	gtk_main();
	return EXIT_SUCCESS;
}

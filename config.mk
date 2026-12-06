# surfpdf version
VERSION = 0.1

# Customize below to fit your system
PREFIX = /usr/local
MANPREFIX = ${PREFIX}/share/man

# surfpdf targets webkit2gtk-4.1 (the current WebKitGTK ABI, e.g. on
# Arch) for its WebKitUserContentManager + JSC APIs. If your distro
# only ships webkit2gtk-4.0 or webkit2gtk-5.0, change the pkg-config
# name below; webkit_web_view_evaluate_javascript()'s signature is
# the same across 4.0/4.1, but 5.0 drops the X11 GTK3 stack entirely
# so you'd also need gtk4 and webkitgtk-6.0's slightly different API.
PKGS = gtk+-3.0 webkit2gtk-4.1

INCS = $(shell pkg-config --cflags ${PKGS})
LIBS = $(shell pkg-config --libs ${PKGS})

CPPFLAGS = -DVERSION=\"${VERSION}\"
CFLAGS   = -std=c99 -pedantic -Wall -Wextra -Os ${INCS} ${CPPFLAGS}
LDFLAGS  = ${LIBS}

CC = cc

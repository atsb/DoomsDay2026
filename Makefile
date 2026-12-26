# This file is part of DoomsDay 2026.
# Licensed under the GNU General Public License v3.0 or later (GPL-3.0-or-later).
# See LICENSE or <https://www.gnu.org/licenses/> for details.

# DoomsDay 2000 (DOOM v1.0c) - Universal POSIX Makefile
# Compatible with GNU make and BSD make (bmake) on Linux, macOS/Darwin,
# FreeBSD, OpenBSD, NetBSD, DragonFly BSD, Solaris, and other Unix systems.
# Strict ANSI C89 build.
#
# Usage:
#   make [CC=cc] [CFLAGS="-O2"] [CURSES_LIBS="-lncurses"] [all|clean]
#   make DATADIR=/usr/local/share/dd26 install   (system-dir install)

CC       = cc
CFLAGS   = -O2
STRICT   = -std=c89 -pedantic-errors -Wall -Wextra -Werror \
           -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition \
           -Wshadow -Wpointer-arith -Wcast-qual -Wwrite-strings -Wundef \
           -Wredundant-decls -Wnested-externs -Wformat=2 -Wbad-function-cast
PREFIX   = /usr/local
BINDIR   = $(PREFIX)/bin
DATADIR  =
CPPFLAGS = -Isrc
LDFLAGS  =
TARGET   = dd26

SRCS = \
	src/main.c \
	src/data.c \
	src/help_data.c \
	src/plans.c \
	src/math_util.c \
	src/curses_ui.c \
	src/help.c \
	src/score.c \
	src/move.c \
	src/maze.c \
	src/bem.c \
	src/things.c \
	src/actions.c \
	src/places.c \
	src/misc.c \
	src/check.c

OBJS = \
	src/main.o \
	src/data.o \
	src/help_data.o \
	src/plans.o \
	src/math_util.o \
	src/curses_ui.o \
	src/help.o \
	src/score.o \
	src/move.o \
	src/maze.o \
	src/bem.o \
	src/things.o \
	src/actions.o \
	src/places.o \
	src/misc.o \
	src/check.o

.POSIX:
.SUFFIXES: .c .o

all: $(TARGET)

.c.o:
	@EXTRA=""; \
	if [ -n "$(DATADIR)" ]; then EXTRA="-DDOOM_DATADIR=\"$(DATADIR)\""; fi; \
	echo "$(CC) $(CPPFLAGS) $$EXTRA $(CFLAGS) $(STRICT) -c $< -o $@"; \
	eval $(CC) $(CPPFLAGS) $$EXTRA $(CFLAGS) $(STRICT) -c $< -o $@

$(TARGET): $(OBJS)
	@LIBS="$(CURSES_LIBS)"; \
	if [ -z "$$LIBS" ]; then \
		OS=`uname -s 2>/dev/null || echo POSIX`; \
		case "$$OS" in \
			OpenBSD|NetBSD|SunOS|AIX) LIBS="-lcurses" ;; \
			*) LIBS="-lncurses" ;; \
		esac; \
	fi; \
	echo "$(CC) $(CFLAGS) $(STRICT) $(LDFLAGS) -o $(TARGET) $(OBJS) $$LIBS"; \
	$(CC) $(CFLAGS) $(STRICT) $(LDFLAGS) -o $(TARGET) $(OBJS) $$LIBS

install: $(TARGET)
	@DDIR="$(DATADIR)"; \
	if [ -z "$$DDIR" ]; then DDIR="$(PREFIX)/share/dd26"; fi; \
	install -d "$(DESTDIR)$(BINDIR)"; \
	install -m 755 $(TARGET) "$(DESTDIR)$(BINDIR)/$(TARGET)"; \
	install -d "$(DESTDIR)$$DDIR"; \
	install -m 644 DOOM.HLP "$(DESTDIR)$$DDIR/DOOM.HLP"; \
	install -m 644 DOOM.OPT "$(DESTDIR)$$DDIR/DOOM.OPT"

uninstall:
	@DDIR="$(DATADIR)"; \
	if [ -z "$$DDIR" ]; then DDIR="$(PREFIX)/share/dd26"; fi; \
	rm -f "$(DESTDIR)$(BINDIR)/$(TARGET)"; \
	rm -f "$(DESTDIR)$$DDIR/DOOM.HLP"; \
	rm -f "$(DESTDIR)$$DDIR/DOOM.OPT"; \
	rmdir "$(DESTDIR)$$DDIR" 2>/dev/null || true

clean:
	rm -f $(TARGET) $(OBJS)

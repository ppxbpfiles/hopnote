CC64 := x86_64-w64-mingw32-gcc
WINDRES64 := x86_64-w64-mingw32-windres
SQLITE_DIR := third_party/sqlite3
VERSION ?= v0.1.1
BUILD_DATE := $(shell date '+%Y-%m-%d %H:%M')
VER_CSV := $(shell echo '$(VERSION)' | sed -E 's/^[^0-9]*([0-9]+)\.([0-9]+)\.([0-9]+).*/\1,\2,\3,0/')
VER_HDR := build/version_info.h
RES_OBJ := build/hopnote_res.o
CFLAGS := -O2 -Wall -Wextra -Wno-cast-function-type -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601 -municode -Ibuild -I$(SQLITE_DIR)
SQLITE_CFLAGS := -O2 -w -DSQLITE_THREADSAFE=1 -DSQLITE_ENABLE_FTS5 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_OMIT_DEPRECATED -DSQLITE_DEFAULT_MEMSTATUS=0
LDFLAGS := -mwindows -static-libgcc
LIBS := -lgdi32 -luser32 -lcomdlg32 -lcomctl32 -lshell32 -lole32 -loleaut32 -luuid -lwindowscodecs -lmsimg32 -lbcrypt

SRCS := src/main.c src/store.c src/render.c src/math_render.c src/db_cache.c src/susie_img.c src/ext_search.c src/vault.c src/textpack.c src/settings_dlg.c src/export_pdf.c
SQLITE_OBJ := build/sqlite3.o
TARGET := build/hopnote.exe

.PHONY: all clean dist FORCE

all: $(TARGET)

FORCE:

build:
	mkdir -p build

$(VER_HDR): FORCE | build
	@printf '#define HOPNOTE_VERSION "%s"\n#define HOPNOTE_BUILD_DATE "%s"\n#define HOPNOTE_VER_NUM %s\n' \
		'$(VERSION)' '$(BUILD_DATE)' '$(VER_CSV)' > $@

$(RES_OBJ): src/hopnote.rc src/hopnote.ico $(VER_HDR) | build
	$(WINDRES64) -Ibuild $< -O coff -o $@

$(SQLITE_OBJ): $(SQLITE_DIR)/sqlite3.c $(SQLITE_DIR)/sqlite3.h | build
	$(CC64) $(SQLITE_CFLAGS) -c $< -o $@

$(TARGET): $(SRCS) $(VER_HDR) $(RES_OBJ) $(SQLITE_OBJ) src/store.h src/render.h src/math_render.h src/db_cache.h src/susie_img.h src/ext_search.h src/vault.h src/textpack.h src/settings_dlg.h src/export_pdf.h | build
	$(CC64) $(CFLAGS) $(LDFLAGS) -o $@ $(SRCS) $(RES_OBJ) $(SQLITE_OBJ) $(LIBS)
	x86_64-w64-mingw32-strip --strip-unneeded $@

dist: all
	@mkdir -p dist
	@stage=$$(mktemp -d); \
	trap 'rm -rf "$$stage"' EXIT; \
	cp $(TARGET) help_ja.html help_en.html README.md README_en.md mcp_server.py "$$stage/"; \
	if [ -d projects/showcase ]; then mkdir -p "$$stage/projects"; cp -r projects/showcase "$$stage/projects/"; rm -f "$$stage/projects/showcase/"_hopnote.db*; fi; \
	rm -f "dist/hopnote-$(VERSION).zip"; \
	(cd "$$stage" && 7z a -tzip -mx=9 "$(CURDIR)/dist/hopnote-$(VERSION).zip" . >/dev/null); \
	echo "Created dist/hopnote-$(VERSION).zip"

clean:
	rm -rf build dist

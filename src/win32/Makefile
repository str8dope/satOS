WIN32_CC ?= i686-w64-mingw32-gcc
WINDRES  ?= i686-w64-mingw32-windres
ICON_DIR ?=

CFLAGS := -O2 -Wall -Wextra -D_WIN32_IE=0x0501 -DWINVER=0x0501 -D_WIN32_WINNT=0x0501 -Icommon
LDFLAGS_GUI := -mwindows -luser32 -lgdi32 -lws2_32 -lshell32 -ladvapi32 -lcomdlg32 -lcomctl32
LDFLAGS_CON := -mconsole -lws2_32 -ladvapi32

BIN := bin
COMMON := common/bridge_client.c
HDRS := common/bridge_client.h common/satos_brand.h common/satos_theme.h

TARGETS := \
	$(BIN)/satos-shell.exe \
	$(BIN)/satos-run.exe \
	$(BIN)/satos-about.exe \
	$(BIN)/satos-control.exe \
	$(BIN)/satos-setup.exe \
	$(BIN)/satos-store.exe \
	$(BIN)/linux.exe

.PHONY: all clean

all: $(TARGETS)

$(BIN):
	mkdir -p $(BIN)

# Build per-app Win32 resource (.res): embeds COMCTL32 v6 visual-styles manifest
# plus genuine extracted ReactOS .ico icon when ICON_DIR/<name>.ico is available.
$(BIN)/%.res: common/app.manifest | $(BIN)
	@echo '1 24 "common/app.manifest"' > $(BIN)/$*.rc
	@if [ -n "$(ICON_DIR)" ] && [ -f "$(ICON_DIR)/$*.ico" ]; then \
		echo '1 ICON "$(ICON_DIR)/$*.ico"' >> $(BIN)/$*.rc; \
	fi
	$(WINDRES) -O coff $(BIN)/$*.rc -o $@

$(BIN)/satos-shell.exe: shell/satos_shell.c $(COMMON) $(HDRS) $(BIN)/shell.res | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ shell/satos_shell.c $(COMMON) $(BIN)/shell.res $(LDFLAGS_GUI)

$(BIN)/satos-run.exe: run/satos_run.c $(COMMON) $(HDRS) $(BIN)/run.res | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ run/satos_run.c $(COMMON) $(BIN)/run.res $(LDFLAGS_GUI)

$(BIN)/satos-about.exe: about/satos_about.c $(COMMON) $(HDRS) $(BIN)/about.res | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ about/satos_about.c $(COMMON) $(BIN)/about.res $(LDFLAGS_GUI)

$(BIN)/satos-control.exe: control/satos_control.c $(COMMON) $(HDRS) $(BIN)/control.res | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ control/satos_control.c $(COMMON) $(BIN)/control.res $(LDFLAGS_GUI)

$(BIN)/satos-setup.exe: setup/satos_setup.c $(COMMON) $(HDRS) $(BIN)/setup.res | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ setup/satos_setup.c $(COMMON) $(BIN)/setup.res $(LDFLAGS_GUI)

$(BIN)/satos-store.exe: store/satos_store.c $(COMMON) $(HDRS) $(BIN)/store.res | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ store/satos_store.c $(COMMON) $(BIN)/store.res $(LDFLAGS_GUI)

$(BIN)/linux.exe: linux_exec/linux_exec.c $(COMMON) common/bridge_client.h | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ linux_exec/linux_exec.c $(COMMON) $(LDFLAGS_CON)

clean:
	rm -rf $(BIN)

WIN32_CC ?= i686-w64-mingw32-gcc
CFLAGS := -O2 -Wall -Wextra -D_WIN32_IE=0x0500 -DWINVER=0x0501 -D_WIN32_WINNT=0x0501 -Icommon
LDFLAGS_GUI := -mwindows -luser32 -lgdi32 -lws2_32 -lshell32 -ladvapi32 -lcomdlg32
LDFLAGS_CON := -mconsole -lws2_32 -ladvapi32

BIN := bin
COMMON := common/bridge_client.c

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

$(BIN)/satos-shell.exe: shell/satos_shell.c $(COMMON) common/bridge_client.h common/satos_brand.h common/satos_theme.h | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ shell/satos_shell.c $(COMMON) $(LDFLAGS_GUI)

$(BIN)/satos-run.exe: run/satos_run.c $(COMMON) common/bridge_client.h common/satos_brand.h common/satos_theme.h | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ run/satos_run.c $(COMMON) $(LDFLAGS_GUI)

$(BIN)/satos-about.exe: about/satos_about.c $(COMMON) common/bridge_client.h common/satos_brand.h common/satos_theme.h | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ about/satos_about.c $(COMMON) $(LDFLAGS_GUI)

$(BIN)/satos-control.exe: control/satos_control.c $(COMMON) common/bridge_client.h common/satos_brand.h common/satos_theme.h | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ control/satos_control.c $(COMMON) $(LDFLAGS_GUI)

$(BIN)/satos-setup.exe: setup/satos_setup.c $(COMMON) common/bridge_client.h common/satos_brand.h common/satos_theme.h | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ setup/satos_setup.c $(COMMON) $(LDFLAGS_GUI)

$(BIN)/satos-store.exe: store/satos_store.c $(COMMON) common/bridge_client.h common/satos_brand.h common/satos_theme.h | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ store/satos_store.c $(COMMON) $(LDFLAGS_GUI)

$(BIN)/linux.exe: linux_exec/linux_exec.c $(COMMON) common/bridge_client.h | $(BIN)
	$(WIN32_CC) $(CFLAGS) -o $@ linux_exec/linux_exec.c $(COMMON) $(LDFLAGS_CON)

clean:
	rm -rf $(BIN)

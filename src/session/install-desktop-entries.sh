#!/bin/bash
# install-desktop-entries.sh: Install clean Windows/ReactOS/satOS .desktop launchers
# into <rootfs>/usr/share/applications for XFCE Whisker Menu and Control Panel.
set -euo pipefail

APP_DIR="$1"
mkdir -p "$APP_DIR"

cat > "$APP_DIR/satos-themes.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Windows Themes (Personalization)
Comment=Switch between Windows 7 Aero, Vista, XP Luna/Royale/Zune, and Windows 98/2000 Classic
Exec=/usr/local/bin/satos-theme-gui
Icon=preferences-desktop-theme
Categories=Settings;DesktopSettings;X-XFCE-SettingsDialog;X-XFCE-PersonalSettings;
Terminal=false
EOF

cat > "$APP_DIR/satos-zone.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=MSN Gaming Zone
Comment=Play classic games on MSN Gaming Zone (zone.com.do)
Exec=/usr/local/bin/satos-zone-launcher %u
Icon=/usr/share/pixmaps/satos-zone.png
Categories=Game;Network;
MimeType=x-scheme-handler/zone;
Terminal=false
EOF

cat > "$APP_DIR/satos-store.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Software Center
Comment=Install classic Win32 runtimes, retro gaming, and Linux applications
Exec=/usr/local/bin/satos-run C:\satOS\satos-store.exe
Icon=system-software-install
Categories=System;Settings;
Terminal=false
EOF

cat > "$APP_DIR/satos-install.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Install satOS
Comment=Install satOS to your hard drive
Exec=/usr/local/bin/satos-run C:\satOS\satos-setup.exe
Icon=drive-harddisk
Categories=System;
Terminal=false
EOF

cat > "$APP_DIR/satos-paint.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Paint
Comment=Classic Windows Paint (ReactOS)
Exec=/usr/local/bin/satos-run C:\satOS\reactos\mspaint.exe
Icon=applications-graphics
Categories=Graphics;Utility;
Terminal=false
EOF

cat > "$APP_DIR/satos-calc.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Calculator
Comment=Classic Windows Calculator (ReactOS)
Exec=/usr/local/bin/satos-run C:\satOS\reactos\calc.exe
Icon=accessories-calculator
Categories=Utility;
Terminal=false
EOF

cat > "$APP_DIR/satos-notepad.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Notepad
Comment=Classic Windows Notepad (ReactOS)
Exec=/usr/local/bin/satos-run C:\satOS\reactos\notepad.exe
Icon=accessories-text-editor
Categories=Utility;TextEditor;
Terminal=false
EOF

cat > "$APP_DIR/satos-wordpad.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=WordPad
Comment=Classic Windows WordPad (ReactOS)
Exec=/usr/local/bin/satos-run C:\satOS\reactos\wordpad.exe
Icon=x-office-document
Categories=Office;Utility;
Terminal=false
EOF

cat > "$APP_DIR/satos-solitaire.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Solitaire
Comment=Classic Windows Solitaire (ReactOS)
Exec=/usr/local/bin/satos-run C:\satOS\reactos\sol.exe
Icon=applications-games
Categories=Game;CardGame;
Terminal=false
EOF

cat > "$APP_DIR/satos-spider.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Spider Solitaire
Comment=Classic Spider Solitaire (ReactOS)
Exec=/usr/local/bin/satos-run C:\satOS\reactos\spider.exe
Icon=applications-games
Categories=Game;CardGame;
Terminal=false
EOF

cat > "$APP_DIR/satos-winmine.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Minesweeper
Comment=Classic Minesweeper (ReactOS)
Exec=/usr/local/bin/satos-run C:\satOS\reactos\winmine.exe
Icon=applications-games
Categories=Game;LogicGame;
Terminal=false
EOF

cat > "$APP_DIR/satos-cmd.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Command Prompt (Win32)
Comment=Windows Command Prompt (ReactOS cmd.exe)
Exec=/usr/local/bin/satos-run C:\satOS\reactos\ros-cmd.exe
Icon=utilities-terminal
Categories=System;Utility;
Terminal=false
EOF

cat > "$APP_DIR/satos-taskmgr.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Task Manager
Comment=Classic Windows Task Manager (ReactOS)
Exec=/usr/local/bin/satos-run C:\satOS\reactos\taskmgr.exe
Icon=utilities-system-monitor
Categories=System;
Terminal=false
EOF

cat > "$APP_DIR/satos-winecfg.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Wine Configuration
Comment=Configure Wine compatibility, drives, and Windows version
Exec=winecfg
Icon=preferences-system
Categories=Settings;System;
Terminal=false
EOF

cat > "$APP_DIR/satos-str8dope.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=str8do.pe Radio & TV
Comment=Open str8do.pe Radio and TV
Exec=firefox-esr https://str8do.pe/radio
Icon=/usr/share/pixmaps/satos-str8dope.png
Categories=AudioVideo;Network;
Terminal=false
EOF

echo "Installed satOS .desktop launchers in $APP_DIR"

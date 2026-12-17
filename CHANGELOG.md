Virtual Laptop Charger - changelog
==================================

v6.8  (2026-12-17)  - current
  - Updated app icon to Dr Ahmad Adel's new artwork (white background removed, transparent
    rounded square, scaled up). Applied to the program, window, tray, installer and shortcuts.

v6.7  (2026-12-17)
  - New app icon (Dr Ahmad Adel's design): the glossy "AC Power - plugged in" badge, with the
    black background removed (transparent rounded square) and scaled up. Used for the program
    icon, window, tray (a dimmed version shows when the fake is OFF), installer and shortcuts.

v6.6  (2026-12-16)
  - Updates now check in the background at every launch and download silently (SHA-256
    verified). A ready update installs by itself the next time you open the app; a small tray
    note says "Update downloaded". No prompts, and it fails quietly when you're offline.
    The "Check for updates" button still works instantly on demand.
  - Removed the "Power reads handled" counter from the window.
  - Bigger, clearer text: larger status and "Real power" lines, with higher-contrast grey
    text on every theme. Layout stays DPI-safe and fits the longer translations, Arabic included.

v6.5  (2026-12-16)
  - "Best performance" is now an optional checkbox in the window (ON by default, saved). When
    ticked, Windows switches to High Performance while the fake is ON and restores your previous
    plan when you untick it, turn the fake off, or quit. Untick to leave your power plan alone.
  - The installer and uninstaller are now fully translated into all 15 app languages (Arabic
    shown right-to-left), selected automatically from your Windows display language.

v6.4  (2026-12-16)
  - Full disassociation from the scanner: the app now installs into its OWN folder
    (C:\Program Files\Virtual Laptop Charger), not the scanner's 3dscanner folder. Upgrading
    from v6.2/v6.3 migrates it out of 3dscanner, keeps your settings, and leaves the scanner's
    own files untouched.
  - Renamed every file to Virtual Laptop Charger: VirtualLaptopCharger.exe, the hook DLLs and
    the helper. Shortcuts, the startup task, the updater and the uninstaller all match.
  - Best performance: while the fake is ON, Windows switches to the High Performance plan (and
    the "Best performance" power mode where available); your previous setting is restored when
    you turn it off or quit.
  - Fakes only the plugged-in (AC) state - never the battery percentage.
  - Uninstaller now also removes your saved settings and the startup task.
  - Hardened docs for public use: honest limits, a safety/legitimate-use note, a no-telemetry
    statement, SmartScreen/antivirus guidance, and code-signing options.

v6.3  (2026-12-16)
  - Renamed the app to "Virtual Laptop Charger".
  - Languages: a "Language" button. English (default), Arabic in two forms (Egyptian + Modern
    Standard, both RTL), plus Spanish, French, German, Portuguese, Russian, Turkish, Chinese,
    Japanese, Hindi, Italian, Indonesian, Korean. Every visible string translated; choice saved.

v6.2  (2026-12-16)
  - Themes trimmed to four: Flat (default), Neubrutalism, Brutalist, Material.

v6.1  (2026-12-16)
  - Over-the-air updates now live: the app checks this GitHub repo and updates itself.
  - Published the open-source project on GitHub.

v6.0  (2026-12-16)
  - Renamed to "Fake Charger" (dropped "Hi" / "Hi Scanner") everywhere.
  - GLOBAL again: fakes the charger in every app, not just the scanner. Done the safe way -
    the hook pins itself (never unloads mid-run) and skips Explorer and system/shell
    processes, so turning it off or quitting no longer closes other apps (the v2.0 bug).
  - Themes: multiple switchable looks, saved between sessions (trimmed to four in v6.2).
  - Support: "Request feature or assistance" opens a WhatsApp chat (wa.me) with a prefilled
    message.
  - Over-the-air updates: checks a version manifest, downloads the new installer, verifies it
    with SHA-256, and runs it.

v5.0  Dark Glassmorphism UI.
v4.2  Installer-only; safe replace of the in-use hook DLL on (re)install.
v4.1  Removed window Quit button; always starts ON.
v4.0  Real installer + logon task so it starts with Windows; Desktop/Start-menu shortcuts.
v3.1  DPI-safe layout (fixed overlapping text).
v3.0  Renamed; system-tray icon; auto-start; clickable credit; fixed the exit crash.
v2.0  One-click system-wide (later found to close Explorer on exit - fixed in v3.0/v6.0).
v1.0  First build (app picker).

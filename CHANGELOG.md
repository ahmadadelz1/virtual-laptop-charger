Virtual Laptop Charger - changelog
==================================

v6.3  (2026-12-16)  - current
  - Renamed the app to "Virtual Laptop Charger" (window, tray, installer, shortcuts, docs).
    Internal file names and the startup task are unchanged, so it upgrades v6.2 in place and
    updates keep working.
  - Languages: a new "Language" button. English (default), then Arabic in two forms -
    Egyptian (عربي مصري) and Modern Standard (عربي فصحى), both right-to-left - plus Spanish,
    French, German, Portuguese, Russian, Turkish, Chinese, Japanese, Hindi, Italian,
    Indonesian and Korean. Every visible string is translated (window, tray, dialogs, support).
    The choice is saved and the WhatsApp message follows the language. Non-Latin scripts use a
    matching system font and the layout stays DPI-safe.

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
    with SHA-256, and runs it. Needs a public download location configured once.

v5.0  Dark Glassmorphism UI.
v4.2  Installer-only; safe replace of the in-use hook DLL on (re)install.
v4.1  Removed window Quit button; always starts ON.
v4.0  Real installer + logon task so it starts with Windows; Desktop/Start-menu shortcuts.
v3.1  DPI-safe layout (fixed overlapping text).
v3.0  Renamed; system-tray icon; auto-start; clickable credit; fixed the exit crash.
v2.0  One-click system-wide (later found to close Explorer on exit - fixed in v3.0/v6.0).
v1.0  First build (app picker).

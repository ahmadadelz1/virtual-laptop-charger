<p align="center"><img src="assets/icon.png" width="140" alt="Virtual Laptop Charger icon"></p>

# ⚡ Virtual Laptop Charger

**Make Windows apps believe the laptop charger is plugged in — so the app that refuses to run on battery finally shuts up and works.**

Portable one-click installer · system-wide but safe · switchable themes · 15 languages · WhatsApp support · over-the-air auto-updates.

*Developed by **Dr Ahmad Adel*** · [Facebook](https://www.facebook.com/AhmadAdelZ1/)

![Virtual Laptop Charger themes](assets/themes.png)

---

## 😤 Why does this exist?

Picture a dentist. A very nice 3D dental scanner. A laptop. And one tiny, maddening rule baked into the scanner software:

> "I will **not** start scanning unless the laptop charger is plugged in."

Not "low battery." Not "please save power." Just a flat refusal, even at 90% battery, charger sitting right there in the bag. So we did the only reasonable thing: we taught Windows to **lie to that one app** about the charger. Politely. On demand. With a glowing green button.

What followed was a beautiful, bug-filled adventure. Here's the whole saga. 🍿

## 🎢 The making-of (a comedy in several crashes)

**v1.0 — "Pick an app from the list."**
The first version let you choose the scanner's `.exe` and injected a little lie into it. It immediately greeted us with `Could not attach to l (error 126)` and a status line that proudly read `Real power: o`. Yes — a single letter `o`. Turns out the compiler's `%s` was reading our wide text one byte at a time and giving up at the first zero. The app wasn't broken, it was just *extremely concise.*

**v2.0 — "Fine, do the whole system."**
We made it global: every app sees the charger. Glorious — until you turned it off, at which point **Windows Explorer and half the taskbar committed sudden unemployment.** We'd yanked our hook out of every program *while they were still using it.* Oops.

**v3.x — "Please stop crashing."**
We pinned the hook so it can never be ripped out mid-run, gave it a tray icon, a clickable credit, and auto-start. Then the window text all jammed into one another like rush-hour traffic — because the layout ignored Windows display scaling. Fixed that too. The app could finally sit still and look presentable.

**v4.x — "It won't start with Windows!"**
It was in the startup list… but never launched. Because it runs as administrator, and Windows quietly refuses to auto-run admin apps from the normal startup list. The fix: a proper **logon scheduled task with highest privileges** (no UAC nag). We also shipped a real installer — and promptly hit `Error opening file for writing: …Hook64.dll`, because the scanner still had our file open. So the installer learned to replace in-use files gracefully. Oh, and Chrome wouldn't even let Ahmad download the `.exe` ("This file type can't be downloaded"), so now it ships in a `.zip`, with a friendly note that **SmartScreen's "Windows protected your PC" is normal for unsigned apps → More info → Run anyway.**

**v5.0 — "Make it pretty."**
Dark **glassmorphism**: a frosted translucent window, rounded corners, soft shadow, a glowing green ON button, crisp light text.

**v6.0 — "Make it mine."**
Renamed to just **Fake Charger**, global-but-safe (it now skips Explorer and system processes entirely, so nothing crashes on exit), added switchable **themes**, a **WhatsApp support** button, and an **auto-updater**.

**v6.1 — "Ship it to the world."**
This repository. Updates now fly straight from here to the app, over the air. 🛰️

**v6.2 — "Four is plenty."**
Trimmed the theme buffet down to four sharp looks: **Flat** (default), **Neubrutalism**, **Brutalist**, **Material**.

**v6.3 — "Now say it in my language."**
Added a **Language** button with 15 languages. English is the default, and — because the good doctor asked — **Arabic comes second, twice**: عربي مصري (Egyptian) and عربي فصحى (Modern Standard), both properly right-to-left, with a font that actually draws the letters. Then a world tour: Spanish, French, German, Portuguese, Russian, Turkish, Chinese, Japanese, Hindi, Italian, Indonesian, Korean. Every word in the app is translated — buttons, tray, dialogs, even the WhatsApp greeting. (Along the way we discovered that a `\x` escape quietly eats the next letter if it happens to be a hex digit, which is how "gerçek" briefly became gibberish. We switched every escape to the fixed-length kind that stops after four digits. The app no longer speaks in tongues unless you ask it to.) And the whole thing was renamed to **Virtual Laptop Charger** — same internals, so your v6.2 install just upgrades in place.

**v6.4 — "Out of the scanner's house, and faster."**
Turns out "renamed" wasn't enough: the app was still living in `C:\Program Files\3dscanner` and its files were still called `FakeCharger.*`. So v6.4 **moves out** — it installs into its own `C:\Program Files\Virtual Laptop Charger`, renames every file to `VirtualLaptopCharger.*`, and when it upgrades an old install it carries your settings across, cleans up its old files, and leaves the scanner's own files exactly where they were. It also learned a new trick: while the fake is ON it flips Windows to **Best performance** (and puts it back when you turn it off or quit), so a long scan on battery doesn't get throttled. And it fakes **only** the plugged-in state now — never your real battery percentage.

**v6.5 — "Your call, and in your words."**
Best performance became an **optional checkbox** (on by default, and it puts your old power plan back the moment you untick it). And since the app spoke fifteen languages but the *installer* still only spoke English, v6.5 taught the setup and uninstall screens all fifteen too — Arabic right-to-left — picking the language straight from your Windows settings.

**v6.6 — "Quietly keeping itself fresh."**
Updates now happen without you lifting a finger: at every launch the app checks the repo in the background, downloads a newer installer silently, checks its SHA-256, and tucks it away. The next time you open the app it installs itself and reopens — a little tray note is the only hint. Offline? It just shrugs and carries on. We also threw out the "power reads handled" counter nobody needed, and made the text **bigger and easier to read**, with proper contrast on every theme.

## 🧰 What it does

- Flips one switch and **every normal app** reads AC power as *connected*.
- It intercepts the standard Windows power calls (`GetSystemPowerStatus`, `NtPowerInformation`) inside apps, and answers "charger's on." That's it. No drivers, no kernel voodoo.
- Lives in the system tray, starts with Windows, remembers your theme.

## 🎨 Themes

Click **Themes** to switch the entire look, saved between sessions:

**Flat** (default) · **Neubrutalism** · **Brutalist** · **Material**

## 🌍 Languages

Click **Language** to switch the whole interface, saved between sessions. English is the default; Arabic is second, in two forms:

**English** · **عربي مصري** (Egyptian Arabic) · **عربي فصحى** (Modern Standard Arabic) · Español · Français · Deutsch · Português · Русский · Türkçe · 中文 · 日本語 · हिन्दी · Italiano · Bahasa Indonesia · 한국어

Arabic is laid out right-to-left, and the WhatsApp support message is sent in your chosen language.

## 📦 Install

1. Download the latest **[installer](../../releases/latest)** from the **[Releases](../../releases)** page (grab the `.zip`).
2. Unzip it, run the installer, accept the admin prompt, click **Install → Finish**.
3. If SmartScreen appears: **More info → Run anyway** (it's unsigned, not malware). If antivirus warns, allow it — it flags us only because we load a small helper into other apps, which is literally how the trick works.

It installs into its own folder (`C:\Program Files\Virtual Laptop Charger`), adds a Desktop shortcut and a Start-menu entry, starts with Windows, and sits in the tray. Installing over an older *Fake Charger* build migrates it out of the scanner's folder and keeps your settings.

### Install from the terminal

One line in **PowerShell** downloads the latest installer, verifies its SHA-256, and runs it:

```powershell
irm https://tinyurl.com/vlcharger | iex
```

Full link, if you prefer it or the short one is ever down:

```powershell
irm https://raw.githubusercontent.com/ahmadadelz1/virtual-laptop-charger/main/install.ps1 | iex
```

The script is short and has no hidden behavior — it only reads `version.json`, downloads the installer, checks its SHA-256, and runs it. You can read it before running: [`install.ps1`](install.ps1).

Options (download the script first, then run with a flag): `-Silent` installs without clicking through, `-NoRun` only downloads and verifies.

```powershell
irm https://tinyurl.com/vlcharger -OutFile install.ps1; .\install.ps1 -Silent
```

From **cmd** you can do the same via PowerShell:

```bat
powershell -NoProfile -ExecutionPolicy Bypass -Command "irm https://tinyurl.com/vlcharger | iex"
```

> **SmartScreen / antivirus:** the app isn't code-signed, so Windows may show *"Windows protected your PC"* → **More info → Run anyway**, and antivirus may warn (it loads a small helper into other apps — that's how the system-wide trick works). To clear these for good, the installer can be **code-signed** with an OV/EV certificate (DigiCert, Sectigo, SSL.com); an **EV** cert clears SmartScreen reputation immediately.

## 🔄 Auto-updates

Silent and automatic. The app checks [`version.json`](version.json) in this repo at startup and from the **Check for updates** button. When a newer version is published here, it downloads the installer, **verifies it with SHA-256**, and runs it — safely replacing files even if one is in use.

## 💬 Support

The **Request feature or assistance** button opens a WhatsApp chat with Dr Ahmad Adel.

## 🔐 Privacy

**No telemetry.** The app collects and sends nothing about you or your machine. Its only network use is the update check above (a public GitHub URL) and opening a WhatsApp link when *you* press the support button. It makes no permanent change to Windows beyond its install files, a logon task, and your saved settings — all removed on uninstall.

## 🛡️ Safety & legitimate use

This is for **your own computer**, to run software you're licensed to use that needlessly insists on mains power. It doesn't bypass licensing, security, or copy protection, and it makes no permanent change to Windows. Don't use it to defeat a safety interlock that protects people or hardware. Use it at your own risk.

## ⚡ Best performance

While the fake is ON, Windows is switched to the **High Performance** plan (and the *Best performance* power mode on laptops that have the slider); your previous setting is restored when you turn it off or quit. If the app is force-killed, Windows may stay on High Performance — harmless, just switch it back in **Settings → Power**.

## ⚠️ Honest limits

- The **taskbar battery icon won't change** — that's drawn by the kernel battery driver, and we *deliberately* leave the Windows shell alone. Apps read the normal power APIs, which we handle. It fakes only the plugged-in state, **not** your battery percentage.
- It can't affect Windows **services**, **protected processes** (some AV / anti-cheat), or an **elevated** app unless Virtual Laptop Charger is elevated too.
- The laptop is **genuinely on battery** — that's why we flip Windows to Best performance while active, to avoid CPU/USB throttling during long jobs.
- Turning it off makes open apps see the real state immediately; a tiny helper stays loaded (doing nothing) until those apps restart. **Explorer is never touched**, so quitting is clean.

## 🏗️ Build from source

See [`src/BUILD.md`](src/BUILD.md). MinGW-w64 + [MinHook](https://github.com/TsudaKageyu/minhook) + [NSIS](https://nsis.sourceforge.io/).

## 📄 License

[MIT](LICENSE) © 2026 Dr Ahmad Adel. Use responsibly — on your own machine, for your own stubborn software.

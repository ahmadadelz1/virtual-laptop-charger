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
Added a **Language** button with 15 languages. English is the default, and — because the good doctor asked — **Arabic comes second, twice**: عربي مصري (Egyptian) and عربي فصحى (Modern Standard), both properly right-to-left, with a font that actually draws the letters. Then a world tour: Spanish, French, German, Portuguese, Russian, Turkish, Chinese, Japanese, Hindi, Italian, Indonesian, Korean. Every word in the app is translated — buttons, tray, dialogs, even the WhatsApp greeting. (Along the way we discovered that `\x00E7` quietly eats the next letter if it happens to be a hex digit, which is how "gerçek" briefly became gibberish. We switched every escape to the well-behaved `ç` kind. The app no longer speaks in tongues unless you ask it to.) And the whole thing was renamed to **Virtual Laptop Charger** — same internals, so your v6.2 install just upgrades in place.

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

It adds a Desktop shortcut and a Start-menu entry, starts with Windows, and sits in the tray.

## 🔄 Auto-updates

The app checks [`version.json`](version.json) in this repo at startup and from the **Check for updates** button. When a newer version is published here, it downloads the installer, **verifies it with SHA-256**, and runs it — safely replacing files even if one is in use.

## 💬 Support

The **Request feature or assistance** button opens a WhatsApp chat with Dr Ahmad Adel.

## ⚠️ Honest limits

- The **taskbar battery icon won't change** — that's drawn by the kernel battery driver, and we *deliberately* leave the Windows shell alone. Apps read the normal power APIs, which we handle.
- It can't affect Windows **services**, **protected processes** (some AV / anti-cheat), or an **elevated** app unless Virtual Laptop Charger is elevated too.
- The laptop is **genuinely on battery**, so Windows may throttle the CPU/USB — often the real reason a scanner wants the charger. Set Windows power mode to **Best performance** for long jobs.
- Turning it off makes open apps see the real state immediately; a tiny helper stays loaded (doing nothing) until those apps restart. **Explorer is never touched**, so quitting is clean.

## 🏗️ Build from source

See [`src/BUILD.md`](src/BUILD.md). MinGW-w64 + [MinHook](https://github.com/TsudaKageyu/minhook) + [NSIS](https://nsis.sourceforge.io/).

## 📄 License

[MIT](LICENSE) © 2026 Dr Ahmad Adel. Use responsibly — on your own machine, for your own stubborn software.

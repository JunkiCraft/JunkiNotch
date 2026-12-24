# JunkiNotch

A Windows 11 notch for music, synced lyrics, system controls, and everyday tools. JunkiNotch is a Windhawk mod by JunkiCraft. It runs at the top of your display.

**Development preview** · Windows 11 x64 · [Tiếng Việt](docs/README.vi.md)

![JunkiNotch music player with lyrics, rendered with sample data](docs/music-preview.png)

## Install the development build

1. Install [Windhawk](https://windhawk.net/).
2. Open the Windhawk mod editor and create a new mod. Replace the sample source with [junkinotch.wh.cpp](junkinotch.wh.cpp).
3. Compile and enable the mod. If you already have a local JunkiNotch mod, back up its source and settings before updating. Do not run two notch mods at the same time.
4. Press **Ctrl + Alt + S** or select the gear in the notch dock to open Settings.

The development source runs in Explorer. [Windhawk catalog submission #9020](https://github.com/ramensoftware/windhawk-mods/pull/9020) is separate from this repository. Installing a local development build does not require the catalog submission to be published.

## Use the notch

Hover over the notch to open it, or change the interaction to **Click** in **Appearance**. Hover over the page dots at the bottom to show the dock. Select a page, use its arrows, or scroll to navigate where the page permits it.

| Page | What you can do |
| --- | --- |
| Music | Play, pause, skip, seek, adjust system volume, and show synchronized or plain lyrics. |
| Pomodoro | Set focus and break durations, track sessions, and receive reminders. |
| Water | Record water intake, set a daily goal, and schedule reminders. |
| Shelf | Drop file references, drag them back out, access clipboard history, and capture text with Smart OCR. |
| To-do | Create local tasks, set reminders, and view an optional read-only Google Calendar feed. |
| Today | View recent JunkiNotch notifications, this week's calendar, and unfinished tasks. |
| Widgets | Select two widgets, including weather, battery, world clock, and countdown. |

## Settings

The sidebar groups related settings. Changes use the existing JunkiNotch configuration.

![Music and lyrics settings](docs/settings-preview.png)

| Section | Options |
| --- | --- |
| General | Language, keyboard shortcuts, size, idle behavior, mascot, clock, sounds, and full-screen behavior. |
| Display | Target monitor, status ring, 12/24-hour clock, and mascot behavior. |
| Appearance | Classic or floating style, glass tint, **Extra themes** (Matte Solid, Frosted Acrylic, and Clear Liquid Glass), opening behavior, page icons, animation speed, motion blur, and reduced motion. |
| Pages | Drag pages to reorder them or hide pages you do not use. At least one page stays visible. |
| Music and lyrics | Music controls, album art, visualizer, compact lyrics, timing offset, karaoke, and Lyrics Source. |
| Notifications and HUD & popups | Notification previews, Today, history, and indicators for system events. |
| Tools | Widgets, Ask JunkiNotch, To-do, Pomodoro, Water, and Shelf. |

## Music and lyrics

Play a song in a player that exposes the Windows media session (SMTC). Controls and seeking depend on what the player supports. Click album art to cycle between available media sources. The **Next** button skips a track in the selected source, not to another source.

Select the lyrics icon to open the lyrics panel. For online lookup, open **Settings > Music and lyrics > Lyrics Source**. Enable **Automatic** and select the sources you want to use. Local lyrics take priority. JunkiNotch tries enabled sources and checks track metadata before displaying lyrics. A source can be unavailable or have no match. Right-click the lyrics panel for source credit, retry, or a manual candidate when available.

Hover over the seek bar or speaker to reveal the controls. Press a transport button and release over the same button to activate it. Drag away before releasing to cancel.

See [lyrics providers and privacy](docs/lyrics-providers.md) for formats and provider details.

## Optional integrations

- **Ask JunkiNotch:** set a Gemini API key in **Settings > Ask JunkiNotch**. Your requests go to Google Gemini. The key is stored in Windows Credential Manager.
- **Google Calendar:** add a private iCal address in **Settings > To-do > Manage link**. JunkiNotch reads the feed; it does not edit Google Calendar.
- **Weather:** select a location in **Widgets > Weather > Weather location**. Weather data comes from Open-Meteo and place search uses its geocoding service.
- **App notifications:** the optional [Bridge](Bridge) is required for new Windows app notifications. In-app reminders do not require the Bridge.

### Build the notification Bridge

The repository contains Bridge source, not a signed installer. Use an x64 Native Tools Command Prompt with the Windows SDK and C++/WinRT in the `Bridge` directory.

For the local Explorer development build:

```bat
cl /std:c++20 /EHsc /utf-8 /DUNICODE /D_UNICODE bridge.cpp /Fe:JunkiNotchBridge.exe /link /SUBSYSTEM:WINDOWS user32.lib windowsapp.lib
```

For the separate catalog build that runs in a dedicated Windhawk process, add `/DJUNKINOTCH_CATALOG` to the compiler command. Do not register both variants at once.

On a development PC that permits loose package registration, open Windows PowerShell in the same directory and run:

```powershell
Add-AppxPackage -Register .\AppxManifest.xml
```

Keep the directory in place after registration. Open **JunkiNotch Notifications**, select **Connect**, and grant access if you want notification previews. Select **Disconnect** to stop.

## Privacy

**Clear Liquid Glass:** capture-visible transparent tint and geometry-only directional rims by default. Native Windows magnification is disabled because consistent protected-content exclusion could not be established. Clear Pill opening and closing still use WacIsland spring parameters. The mod can appear in desktop capture; sharing a single application may omit independent overlays. Advanced real refraction is an explicit opt-in and is excluded from capture while active. In **Advanced renderer**, Auto selects the GPU that owns the monitor and processes the captured region directly on that device. Choose dGPU to use the dedicated renderer, or CPU to use the software material path. Auto is recommended for hybrid laptops. Windows-protected areas remain masked. Transient sampled frames stay local in memory and are never written to disk or uploaded. If capture is denied or fails, Clear retains its capture-free tint and rim instead of changing to native blur. The advanced capture stops when locked, hidden by fullscreen, or during the screenshot workflow.

- Online lyrics lookup sends track title, artist, album, duration, and related matching metadata as required by the enabled provider. Automatic lookup is off by default on a new configuration.
- Weather sends the configured city or coordinates to Open-Meteo. Ask sends your prompts to Gemini. Calendar requests use the private feed address.
- Clipboard history and notifications may contain sensitive content. Review the history and preview options in Settings. Local persistence is configurable. Do not share API keys, calendar links, or personal data in bug reports.

## Troubleshooting

- **No music controls:** start playback in an SMTC-compatible app. If the player does not expose a timeline, seeking is unavailable.
- **No lyrics:** check whether a matching local file exists or enable an online provider. Availability varies by recording. Adjust the offset if the timing is slightly late.
- **No Windows notifications:** verify the Bridge is connected and Windows has granted notification access. Local reminders work without the Bridge.
- **Shortcut unavailable:** review **General > Keyboard shortcuts**. Smart OCR defaults to **Ctrl + Alt + T** when available; check the actual binding in Shelf.

The mod declares the MIT license in its source metadata. Clear Liquid Glass includes the original [WacIsland Liquid Glass shader](docs/wac-shader-port.md) for Floating Pill and an adapted Classic contour on supported GPUs. Its WacIsland and liquid-rust MIT notices are in [docs/licenses](docs/licenses) and the standalone mod source. Provider content and external services have their own terms. Weather data: [Open-Meteo](https://open-meteo.com/) (CC BY 4.0) and GeoNames.

### Resources (System Stats)

Open the Island and hover its bottom navigation dock, then choose **Resources** (the three-bar icon after Widgets), or use the next/previous page controls. Resources is a dedicated dock page, enabled by default; Settings → Pages lets you hide or reorder it. Collapsing the selected Resources page retains compact stats unless a priority activity such as live lyrics, a running timer, a download, or an upcoming event needs the compact view. Settings → Resources lets you choose Rings, Stacked, Bars, Compact, Core Matrix or CPU Pulse, and one of three expanded views (Tri Rings, Core Wave or Metric Bars). The expanded page always shows CPU, GPU and RAM when available. Legacy retains the previous power, disk and network view.

CPU and RAM are live Windows counters. The core matrix groups logical processors into up to ten bars; it is not a separate graph for every physical core. GPU usage is the busiest engine of the automatically selected hardware adapter (highest dedicated capacity), with concurrent process utilization on that engine summed and bounded at 100%. VRAM shows dedicated usage and dedicated adapter capacity, where Windows exposes both. Unknown values use a dash instead of zero. Metrics are sampled locally; no monitoring data is transmitted. The renderer preference remains separate from the monitored GPU.

Resource layout and visual styling adapted from WacIsland (MIT, Ryenryen), pinned reference commit 1cd5c82.

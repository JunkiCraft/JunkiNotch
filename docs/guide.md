# Setup and privacy

[Home](../README.md) · [Tiếng Việt](README.vi.md) · [Gallery](media/README.md)

## Music and lyrics

Start playback in a player that supports Windows System Media Transport Controls (SMTC). Click the cover to cycle through media sessions. Use **Next** to change tracks. Hover over the timeline or speaker, then drag to seek or adjust system volume. Release a playback button over the same button to activate it. Drag away before releasing to cancel.

Open the lyrics icon. For online lookup, open **Music and lyrics > Lyrics Source**, enable **Automatic** and choose providers. Right-click the lyrics panel for credits, retry and candidate selection when available. Local files take priority. Timing and coverage vary by recording.

Automatic online lookup starts off. Enabled providers receive matching information such as title, artist, album and duration. [Lyrics sources and terms](lyrics-providers.md) include the personal, non-commercial restriction on Megalobiz.

**Continue Playing (Beta)** uses a separate queue panel beside Music when enabled. A Windows media session may only expose the current track. The optional [BitChord bridge](../BitChord/README.md) uses a local named pipe and can fetch player-supplied cover URLs. Player updates can affect compatibility.

## Liquid Glass and capture

Choose **Appearance > Liquid Glass**. Adjust **Background tint** and **Top and bottom highlights**. For a look close to the gallery, try 30% tint, 70% highlights, 80% edge refraction and 112% magnification on a dark blue background.

The default material uses tint and directional highlights. Desktop capture can include it. Single-window capture can omit independent overlays. **Advanced real refraction** opts into local monitor sampling and excludes the overlay from capture. Windows masks protected areas. The mod processes sampled pixels in memory without uploading them or writing them to disk. Sampling stops on lock, when full-screen behavior hides the notch and during screenshot workflows. If sampling fails, the material can fall back to tint and highlights.

Start with **Advanced renderer > Auto** on hybrid laptops. Auto selects the GPU driving the display. The dGPU option selects the dedicated renderer. CPU uses the software path. The GPU you monitor in Resources is independent of this choice.

## Optional connections

- **Notifications** needs the Windows Bridge below for other apps. In-app reminders work independently. Review message previews, history and Shelf clipboard retention before sharing your screen.
- **Calendar** supports local event editing. For a read-only feed, use **To-do > Calendar link > Manage link** and enable **Show iCal events** in **Calendar**. The feed request uses your private address.
- **Weather** sends your selected city or coordinates to the configured service. **Auto (IP)** uses ipwho.is and exposes your public IP to that service.
- **Ask JunkiNotch** sends prompts to Google Gemini. Windows Credential Manager stores the Gemini key and private calendar address.
- **AI Agents** checks local app status. Quota reading is optional and depends on supported official apps.

## Build the notification Bridge

Build the Bridge from source. Use an x64 Native Tools Command Prompt with the Windows SDK and C++/WinRT in the `Bridge` directory.

For the local Explorer development build, run the following command.

```bat
cl /std:c++20 /EHsc /utf-8 /DUNICODE /D_UNICODE bridge.cpp /Fe:JunkiNotchBridge.exe /link /SUBSYSTEM:WINDOWS user32.lib windowsapp.lib
```

For the separate catalog build that runs in a dedicated Windhawk process, add `/DJUNKINOTCH_CATALOG` to the compiler command. Do not register both variants at once.

On a development PC that permits loose package registration, open Windows PowerShell in the same directory and run the registration command.

```powershell
Add-AppxPackage -Register .\AppxManifest.xml
```

Keep the directory in place after registration. Open **JunkiNotch Notifications**, select **Connect**, and grant access if you want notification previews. Select **Disconnect** to stop.

## Resources

Choose Rings, Stacked, Bars, Compact, Core matrix or CPU pulse for the compact view. Expanded options include Tri rings, Core wave, Metric bars and Legacy. A higher-priority activity such as a timer or live lyrics can take over the compact view.

CPU and RAM are live Windows counters. The core matrix groups logical processors into up to ten bars; it is not a separate graph for every physical core. GPU usage is the busiest engine of the automatically selected hardware adapter (highest dedicated capacity), with concurrent process utilization on that engine summed and bounded at 100%. VRAM shows dedicated usage and dedicated adapter capacity, where Windows exposes both. Unknown values use a dash instead of zero. Metrics are sampled locally; no monitoring data is transmitted. The renderer preference remains separate from the monitored GPU.

Resource layout and visual styling adapted from WacIsland (MIT, Ryenryen), pinned reference commit 1cd5c82.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| The notch is missing | Check the target monitor in **Display**, full-screen behavior and whether the mod is enabled in Windhawk. |
| Seeking is unavailable | Your player must publish a timeline through SMTC. |
| Missing or late lyrics | Check the recording, local file and enabled providers. Use the timing offset for a small delay. |
| App alerts never appear | Check Bridge connection and Windows notification access. |
| A shortcut fails | Review **General > Keyboard shortcuts** and check the binding in Shelf for Smart OCR. The default is **Ctrl + Alt + T** when available. |

When reporting a problem, include the build, Windows version, material, display scaling and steps to reproduce. Remove private messages, file paths, feed URLs and keys from screenshots and logs.

## Credits

The mod declares the MIT license. The [Liquid Glass port](wac-shader-port.md) uses the WacIsland shader for Floating and an adapted Classic contour. See [third-party notices](licenses) and the standalone source. Weather credits include [Open-Meteo](https://open-meteo.com/) (CC BY 4.0) and GeoNames.

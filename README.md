# JunkiNotch

Control music, follow lyrics and check your day from the top edge of Windows 11. JunkiNotch is a [Windhawk](https://windhawk.net/) mod by JunkiCraft.

**Windows 11 x64** · **Pro.314 development preview** · [Tiếng Việt](docs/README.vi.md) · [Setup and privacy](docs/guide.md)

[![JunkiNotch in Liquid Glass with the player and synced lyrics side by side](docs/media/cover.jpg)](https://raw.githubusercontent.com/JunkiCraft/JunkiNotch/main/docs/media/JunkiNotch.mp4)

[Watch the 36-second tour](https://raw.githubusercontent.com/JunkiCraft/JunkiNotch/main/docs/media/JunkiNotch.mp4) · [Browse all ten pages](docs/media/README.md) · [Download Vietnamese subtitles](docs/media/JunkiNotch.vi.srt)

The tour uses the Pro.314 renderer with sample data and the optional Liquid Glass GPU shader. [How we recorded it](docs/media/README.md#recording-notes)

## Install the development build

1. Install [Windhawk](https://windhawk.net/) on Windows 11 x64.
2. Back up your source and settings if you already use a local build. Disable any duplicate notch mod.
3. Create a mod in the Windhawk editor. Replace the sample with the entire [JunkiNotch source](https://raw.githubusercontent.com/JunkiCraft/JunkiNotch/main/junkinotch.wh.cpp).
4. Compile and enable it. This build runs in Windows Explorer.
5. Press **Ctrl + Alt + S** or select the dock gear to open Settings.

The [Windhawk catalog submission](https://github.com/ramensoftware/windhawk-mods/pull/9020) has a separate build. The steps above use this repository.

## Try it in a minute

Hover over the notch to open it. Move to the dots along the bottom to reveal the dock. Choose a page or use the side arrows. Prefer a click? Change **Open the notch** in **Appearance**.

| Music | Calendar |
| --- | --- |
| ![Player with seek bar and playback buttons](docs/media/music.jpg) | ![Month grid and agenda](docs/media/calendar.jpg) |
| Click the cover to change players. Select **Next** to skip a track. | Select a date and press **+** to create a local event. |

| Pomodoro | Resources |
| --- | --- |
| ![Focus timer and break selector](docs/media/pomodoro.jpg) | ![CPU, GPU and memory samples](docs/media/resources.jpg) |
| Choose a focus round or a break and press **Start**. | Watch CPU, GPU and RAM. Choose a compact layout in **Resources**. |

**Water** tracks your daily goal. **Shelf** holds file references for drag and drop. **To-do** stores tasks and reminders. **Today** brings together notifications, the week and unfinished tasks. **AI Agents** shows supported local apps. **Weather** shows conditions for your location.

## Make it yours

- **Pages** lets you drag pages into order and hide the ones you rarely use.
- **Display** selects your monitor. **Appearance** controls Classic or Floating placement, motion and the Solid, Acrylic, Glass and Liquid Glass materials.
- **Music and lyrics** controls compact lyrics, timing and online lookup. Local lyrics take priority. [Provider details](docs/lyrics-providers.md)
- **Continue Playing (Beta)** starts off. Queue access depends on the player. BitChord needs its [local queue bridge](BitChord/README.md).

## Before sharing your screen

Liquid Glass uses a tint and edge highlights by default. **Advanced real refraction** samples the local monitor and excludes the overlay from capture. Windows keeps protected content masked. Check **Notifications** and **Shelf** before sharing private previews.

See the [setup guide](docs/guide.md) for app notifications, calendar feeds, optional network access, troubleshooting and credits.

## License and credits

The mod declares the MIT license. See the [shader port notes](docs/wac-shader-port.md) and [WacIsland and liquid-rust notices](docs/licenses). Weather data includes [Open-Meteo](https://open-meteo.com/) (CC BY 4.0) and GeoNames. External services have their own terms.

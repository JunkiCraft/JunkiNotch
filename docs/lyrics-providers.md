# Lyrics providers

JunkiNotch supports local lyrics and optional online lookup for the current Windows media session. Open **Settings > Music and lyrics > Lyrics Source** to choose providers.

## Lookup behavior

Local lyrics take priority. Automatic online lookup is off on a new configuration. When enabled, JunkiNotch checks the selected providers for the currently playing track. Independent sources run in parallel; endpoints that share a server are queried in sequence. Verified results can appear before the remaining sources finish. A result with higher verified timing quality can replace a lower-quality result.

JunkiNotch checks the title, artist, recording metadata, and duration where available. Requests for an old track cannot replace lyrics for the new track. No next-track playlist prefetch is used. Right-click the lyrics panel for credits, retry, or an unverified QQ candidate when one is available. QQ candidates require an explicit choice. Unmatched lyrics are not applied automatically.

## Available sources

| Source | Supported lyric timing |
| --- | --- |
| Better Lyrics | TTML syllable or line timing |
| Unison | TTML, LRC, or plain text |
| BiniLyrics (lrc.red) | TTML syllable or line timing |
| Better Lyrics Portato (QQ) | Word timing |
| LRCLIB | Line timing or plain text |
| Better Lyrics Legato (KuGou) | Line timing |
| Megalobiz | Line timing; personal, non-commercial use only |

These sources may not have a match for every track. Musixmatch and YouTube Music lyrics APIs are not integrated.

Local lyrics can use LRC, enhanced LRC, TTML, QRC where supported, or WebVTT. Place a matching artist and title file in your Music/Lyrics folder or configured lyrics directory. Karaoke uses verified word timing where present and estimates a sweep for line-only data; it does not invent word-level timestamps.

## Privacy and credits

Online requests send track metadata required by the enabled provider, such as title, artist, album, and duration. Disable Automatic to stop automatic requests. Disable individual providers to exclude them. Source links and contributor credits are available from the lyrics context menu rather than over the music controls.

Provider documentation: [Better Lyrics](https://docs.betterlyrics.org/), [lrc.red](https://lrc.red/api), [LRCLIB](https://lrclib.net/docs), [Megalobiz](https://megalobiz.com/developers). Provider content and API terms are independent of the mod source license.

## Development tests

Run `tests/Test-LyricsProviders.ps1` for offline fixtures. Add `-Settings` to test the Settings layout, `-MusicRail` to test offscreen rail and icon rendering, or `-Motion` to test lyric motion. `-Live` contacts enabled public test providers using specified public tracks. It is not required for offline tests.

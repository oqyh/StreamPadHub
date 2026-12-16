<hr>

<h2 align="center">.:[ Community | Support ]:.</h2>

<p align="center">
  <a href="https://discord.com/invite/U7AuQhu"><img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Discord"></a>
  <a href="https://steamcommunity.com/id/oQYh"><img src="https://img.shields.io/badge/Steam-1B2838?style=for-the-badge&amp;logo=steam&amp;logoColor=white" alt="Steam"></a>
  <a href="https://ko-fi.com/goldkingz"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&amp;logo=kofi&amp;logoColor=white" alt="Support GoldKingZ on Ko-fi"></a>
</p>

---

# [Stream Pad] YouTube Live (1.0.5)

Check viewers, send chat, request ad cues, open Studio and manage an existing live broadcast.

## 📥 Installation

Install **YouTube Live** in **Plugins → Plugin Hub**. For a local build, keep the sibling **Shared** directory, run **build.bat** inside **YouTube** and import **release\YouTube\plugin.json**. Use the same account and privilege level as your desktop apps.

## ⚙️ Setup

Use Connect YouTube on the PC to save a YouTube Data API user access token. Keep credentials out of pad fields.

1. Enable the [YouTube Data API v3](https://developers.google.com/youtube/v3/getting-started) in your own Google Cloud project. Use a desktop OAuth client and [authorize your channel](https://developers.google.com/youtube/v3/guides/auth/installed-apps) for the **https://www.googleapis.com/auth/youtube.force-ssl** scope.
2. Run **Connect YouTube** in Stream Pad. Paste the access token only. Use the same pad to replace expired tokens or forget the saved token. This version has no embedded OAuth client or automatic refresh.
3. Enter the video ID from the watch URL. With a blank ID, chat, ad and count pads look for a single active broadcast. Multiple broadcasts need an explicit ID. Counts use API quota, even on background pages.
4. Go Live and End Broadcast require a specific broadcast ID. They [transition an existing broadcast](https://developers.google.com/youtube/v3/live/docs/liveBroadcasts/transition). Start your encoder separately. Ending a broadcast is final. Ad delivery depends on channel eligibility.

## 🎛️ Touch panels

Drag a panel to a pad in the matching Stream Pad 1.0.0 build. Set it up in **Edit pad**, then choose **Controls** or tap the pad on your phone or Virtual pad. Tap outside to dismiss. Status checks for panels run while the panel is open.

| Panel | Controls |
| --- | --- |
| **Broadcast Controls** | Set the broadcast ID. Read the viewer count when available, open Studio, start or end the broadcast, or select a duration and request an ad. Keep the encoder running when starting. Confirm broadcast changes and ad requests with a second tap. |
| **Quick Replies** | Save up to three messages labelled Welcome, Links and Thanks. Each enabled reply sends immediately. The phone sees only the labels. |

## Hotkeys

In **Edit pad → Hotkeys**, choose **+ Add** beside a control. For a slider or timing preset, pick the value to send. The panel’s own shortcut opens the panel. Standalone actions use the same hotkey recorder.

## Single actions

Expand **Single actions** for standalone pads. Setup actions stay visible beside the panels.

| Pad | Settings |
| --- | --- |
| Connect YouTube | Tap to run |
| Live Viewers | Video ID (blank for active) |
| Send Live Chat | Video ID (blank for active), Message |
| Insert Ad Cue | Video ID (blank for active), Seconds |
| Open YouTube Studio | Video ID (optional) |
| Go Live | Broadcast ID |
| End Broadcast | Broadcast ID |

## Troubleshooting

Open **Help** on the pad for setup instructions. A queued command is pending. Check its badge for the result. Use only profiles you trust and check imported actions before enabling them. A connected service acts as your current account. A desktop shortcut reports the key delivery only.

## 🛠️ For developers

Start with an action ID in [plugin.json](plugin.json) and follow it into [src/plugin.c](src/plugin.c). The [SDK header](../Shared/SDK/StreamPadKit.h) provides `SP_PLUGIN_ALL(serviceEvent)`. The [shared runtime](../Shared/Runtime.h) calls `check()` to validate each job and `run()` for background work.

## 📜 Changelog

### [1.0.5]

- Clarified which SDK files you can reuse and how the software license covers official GoldKingZ plugins. Plugin controls and saved settings are unchanged.

### [1.0.4]

- Added Arabic, Russian and Simplified Chinese Help for all nine actions. Shorter instructions explain what each tap does and warn when ending a broadcast is permanent.

### [1.0.3]

- YouTube broadcast and chat controls now use the StreamPadKit SDK. Existing pads keep their action IDs and settings.

### [1.0.2]

- Added per-control hotkeys, video ID validation for live panels and clearer feedback for unavailable broadcasts.

### [1.0.1]

- Added Broadcast Controls and Quick Replies as touch panels. Existing pads and shortcuts keep working.

### [1.0.0]

- First GoldKingZ release for Stream Pad with dedicated action artwork and setup guides.

---

Copyright © 2026 **[GoldKingZ](https://github.com/oqyh)**. [Software license](LICENSE.md) · [Plugin developer license](PLUGIN-LICENSE.md) · [Third-party notices](Third-party.txt)

Independent integration. Product names belong to their respective owners.

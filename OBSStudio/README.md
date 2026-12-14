<hr>

<h2 align="center">.:[ Community | Support ]:.</h2>

<p align="center">
  <a href="https://discord.com/invite/U7AuQhu"><img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Discord"></a>
  <a href="https://steamcommunity.com/id/oQYh"><img src="https://img.shields.io/badge/Steam-1B2838?style=for-the-badge&amp;logo=steam&amp;logoColor=white" alt="Steam"></a>
  <a href="https://ko-fi.com/goldkingz"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&amp;logo=kofi&amp;logoColor=white" alt="Support GoldKingZ on Ko-fi"></a>
</p>

---

# [Stream Pad] OBS Studio (1.0.0)

Run scenes, recording, streaming, replay, source, media and studio controls with OBS WebSocket v5.

## 📥 Installation

Install **OBS Studio** in **Plugins → Plugin Hub**. For a local build, keep the sibling **Shared** directory, run **build.bat** inside **OBSStudio** and import **release\OBSStudio\plugin.json**. Use the same account and privilege level as your desktop apps.

## ⚙️ Setup

Enable the OBS WebSocket server on port 4455. Run the Connect pad on your PC to save its password.

1. Open OBS → Tools → WebSocket Server Settings. Keep authentication enabled and use **Show Connect Info** to find your password.
2. Place **Connect OBS** on an empty pad. Select it and click **Run action** on this PC. Use **Forget** to remove an old password. The plugin connects only to 127.0.0.1.
3. Start with **OBS Status**. Enter names exactly as displayed in OBS. Stream and recording pads send real toggle commands immediately.

**OBS** followed by a number is a [request status code](https://github.com/obsproject/obs-websocket/blob/master/docs/generated/protocol.md). Chapter markers need a compatible OBS build and recording format. Screenshots are saved to Pictures.

## 🎛️ Actions

| Pad | Settings |
| --- | --- |
| Connect OBS | Tap to run |
| OBS Status | Monitor |
| Start / Stop Stream | Tap to run |
| Record | Tap to run |
| Pause / Resume Recording | Tap to run |
| Replay Buffer | Tap to run |
| Save Replay | Tap to run |
| Studio Mode | Tap to run |
| Transition Preview | Tap to run |
| Scene Collection | Collection |
| Program Scene | Scene |
| Preview Scene | Scene |
| Active Transition | Transition |
| Mute Input | Input |
| Show / Hide Source | Scene, Source |
| Toggle Filter | Source, Filter |
| Media Control | Media input, Playback |
| Input Volume | Input, Volume (%) |
| Recording Chapter | Chapter name |
| Save Screenshot | Source or scene (optional) |

## Troubleshooting

Open **Help** on the pad for setup instructions. A queued command is pending. Check its badge for the result. Use only profiles you trust and check imported actions before enabling them. A connected service acts as your current account. A desktop shortcut reports the key delivery only.

## 📜 Changelog

### [1.0.0]

- First GoldKingZ release for Stream Pad with dedicated action artwork and setup guides.

---

Copyright © 2026 **[GoldKingZ](https://github.com/oqyh)**. [Software license](LICENSE.md) · [Plugin developer license](PLUGIN-LICENSE.md) · [Third-party notices](Third-party.txt)

Independent integration. Product names belong to their respective owners.

<hr>

<h2 align="center">.:[ Community | Support ]:.</h2>

<p align="center">
  <a href="https://discord.com/invite/U7AuQhu"><img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Discord"></a>
  <a href="https://steamcommunity.com/id/oQYh"><img src="https://img.shields.io/badge/Steam-1B2838?style=for-the-badge&amp;logo=steam&amp;logoColor=white" alt="Steam"></a>
  <a href="https://ko-fi.com/goldkingz"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&amp;logo=kofi&amp;logoColor=white" alt="Support GoldKingZ on Ko-fi"></a>
</p>

---

# [Stream Pad] Discord (1.0.1)

Control desktop shortcuts, hold to talk or mute, and open text or voice channels using Discord links.

## 📥 Installation

Install **Discord** in **Plugins → Plugin Hub**. For a local build, keep the sibling **Shared** directory, run **build.bat** inside **Discord** and import **release\Discord\plugin.json**. Use the same account and privilege level as your desktop apps.

## ⚙️ Setup

Match each pad’s function key in Discord → User Settings → Keybinds. No account token is needed.

1. Install and open the Discord desktop client. In [Keybinds](https://support.discord.com/hc/en-us/articles/217083547-How-do-I-add-different-Keybinds) choose an available action and begin recording its shortcut.
2. Press the corresponding phone or virtual pad to enter F13–F24. Pick a different unused key for each action. Use the Stream Pad editor’s Run button to test. These are global keystrokes. Avoid conflicts with other apps.
3. For push actions, keep the pad pressed. A release or lost connection ends the key hold. A normal Stream Pad hotkey produces a brief pulse.
4. For channels, enable Discord Developer Mode. Right-click the server and the channel separately to copy their IDs.

This plugin uses desktop shortcuts and links. Speaker mute reflects Windows playback. The plugin cannot report Discord microphone state, force a voice join or bypass permission prompts. Camera, streaming and disconnect require a matching client shortcut or a separately configured key mapping. Leave unavailable shortcuts unassigned.

## 🎛️ Touch panels

Drag a panel to a pad in the matching Stream Pad 1.0.0 build. Set it up in **Edit pad**, then choose **Controls** or tap the pad on your phone or Virtual pad. Tap outside to dismiss. Status checks for panels run while the panel is open.

| Panel | Controls |
| --- | --- |
| **Voice Controls** | Drag the Windows playback slider or toggle speaker mute for Discord.exe. Start playing audio in Discord if those controls are unavailable. Expand **Shortcut keys** in Edit pad to match your Discord bindings. Hold to talk or mute and release to end the hold. |
| **Channel Switcher** | Save the server and channel IDs to open Discord or switch to your text or voice channel. |

## Single actions

Expand **Single actions** for standalone pads. Setup actions stay visible beside the panels.

| Pad | Settings |
| --- | --- |
| Open Discord | Tap to run |
| Toggle Mute | Discord keybind |
| Toggle Deafen | Discord keybind |
| Push to Talk | Discord keybind |
| Push to Mute | Discord keybind |
| Camera Shortcut | Discord keybind |
| Stream Shortcut | Discord keybind |
| Disconnect Shortcut | Discord keybind |
| Overlay Shortcut | Discord keybind |
| Open Text Channel | Server ID, Channel ID |
| Open Voice Channel | Server ID, Channel ID |

## Troubleshooting

Open **Help** on the pad for setup instructions. A queued command is pending. Check its badge for the result. Use only profiles you trust and check imported actions before enabling them. A connected service acts as your current account. A desktop shortcut reports the key delivery only.

## 📜 Changelog

### [1.0.1]

- Added Voice Controls and Channel Switcher as touch panels. Existing pads and shortcuts keep working.

### [1.0.0]

- First GoldKingZ release for Stream Pad with dedicated action artwork and setup guides.

---

Copyright © 2026 **[GoldKingZ](https://github.com/oqyh)**. [Software license](LICENSE.md) · [Plugin developer license](PLUGIN-LICENSE.md) · [Third-party notices](Third-party.txt)

Independent integration. Product names belong to their respective owners.

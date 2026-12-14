<hr>

<h2 align="center">.:[ Community | Support ]:.</h2>

<p align="center">
  <a href="https://discord.com/invite/U7AuQhu"><img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Discord"></a>
  <a href="https://steamcommunity.com/id/oQYh"><img src="https://img.shields.io/badge/Steam-1B2838?style=for-the-badge&amp;logo=steam&amp;logoColor=white" alt="Steam"></a>
  <a href="https://ko-fi.com/goldkingz"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&amp;logo=kofi&amp;logoColor=white" alt="Support GoldKingZ on Ko-fi"></a>
</p>

---

# [Stream Pad] Discord (1.0.2)

Control desktop shortcuts, hold to talk or mute, and open text or voice channels using Discord links.

## 📥 Installation

Install **Discord** in **Plugins → Plugin Hub**. For a local build, keep the sibling **Shared** directory, run **build.bat** inside **Discord** and import **release\Discord\plugin.json**. Use the same account and privilege level as your desktop apps.

## ⚙️ Voice setup

1. Open the Discord desktop app. In [User Settings → Keybinds](https://support.discord.com/hc/en-us/articles/217083547-How-do-I-add-different-Keybinds), assign an unused shortcut to the desired action. Leave that settings page before testing.
2. Add **Voice Controls** to the board. Scroll to **Hotkeys** at the bottom of **Edit pad**. Select **+ Add** beside **Mic mute**, choose **Send to Discord**, record the same shortcut and save. Repeat for **Deafen** and other controls. Use the same recorder on single-action pads.
3. To activate that control from your keyboard, use **+ Add** again, choose **Trigger control** and record a different combination. For push-to-talk or push-to-mute, use a separate unmodified function key as your trigger. Release it to end the hold.
4. Try the pad with **Controls**. Older profiles keep F13–F20 assignments. Click the saved key to change it if it does not match Discord. A sent key confirms Windows accepted the shortcut. Check Discord itself for the result.

Unassigned mic mute and deafen use the connected RPC account when configured. Otherwise, with Discord in focus, they use Ctrl+Shift+M and Ctrl+Shift+D. Custom bindings require the desktop client to support the chosen action. Run both apps at the same Windows privilege level.

## 🎛️ Touch panels

| Panel | Controls |
| --- | --- |
| **Voice Controls** | Playback volume and speaker mute control the Windows audio session for Discord.exe. Start audio in Discord first. The other controls use the bindings above. |
| **Room Control** | Select another member. Drag to 0–200% or tap **100%** to reset. **Mute for me** affects your playback. A second tap confirms a voice disconnect. |
| **Channel Switcher** | Enable Developer Mode in Discord and copy the server and channel IDs. Discord handles opening the selected channel. |

## 🔊 Room access

- Room Control requires an [authorized Discord RPC application](https://docs.discord.com/developers/topics/rpc) with access to the desktop client. For development use an authorized tester account. A normal Discord sign-in or bot token alone does not grant RPC access.
- Run **Connect Discord** on the PC. In the local prompt enter your application's numeric ID followed by a colon and its OAuth access token in the format APP_ID:OAUTH_ACCESS_TOKEN. Request identify and rpc access with permission for the voice operations you use. Never use a Discord login token. Renew expired authorization here or choose **Forget**.
- Join a voice channel and open **Room Control**. The panel displays up to 128 members. Member selection clears if the person leaves or the room changes. Discord may reset personal audio settings when RPC disconnects.
- **Optional moderation** is for a trusted server operator. Run **Connect moderation** on the PC with a dedicated Discord bot token. Both the operator and bot must have View Channel, Connect and Move Members in the room. The plugin checks permissions again and verifies both voice states before disconnecting the member from voice. The member remains in the server.
- Use sharing only with trusted devices. A paired controller can see names and operate enabled controls. Credentials are stored locally in Windows Credential Manager. Use **Forget** in each setup action to remove them.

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

### [1.0.2]

- Added Room Control with personal volume, mute and permission-checked voice disconnect. Record matching Discord shortcuts in Hotkeys and assign independent triggers.

### [1.0.1]

- Added Voice Controls and Channel Switcher as touch panels. Existing pads and shortcuts keep working.

### [1.0.0]

- First GoldKingZ release for Stream Pad with dedicated action artwork and setup guides.

---

Copyright © 2026 **[GoldKingZ](https://github.com/oqyh)**. [Software license](LICENSE.md) · [Plugin developer license](PLUGIN-LICENSE.md) · [Third-party notices](Third-party.txt)

Independent integration. Product names belong to their respective owners.

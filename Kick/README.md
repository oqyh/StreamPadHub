<hr>

<h2 align="center">.:[ Community | Support ]:.</h2>

<p align="center">
  <a href="https://discord.com/invite/U7AuQhu"><img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Discord"></a>
  <a href="https://steamcommunity.com/id/oQYh"><img src="https://img.shields.io/badge/Steam-1B2838?style=for-the-badge&amp;logo=steam&amp;logoColor=white" alt="Steam"></a>
  <a href="https://ko-fi.com/goldkingz"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&amp;logo=kofi&amp;logoColor=white" alt="Support GoldKingZ on Ko-fi"></a>
</p>

---

# [Stream Pad] Kick (1.0.6)

Send chat messages, request clips and control text-to-speech on Kick. Opt in to focused browser shortcuts for moderation.

## 📥 Installation

Install **Kick** in **Plugins → Plugin Hub**. For a local build, keep the sibling **Shared** directory, run **build.bat** inside **Kick** and import **release\Kick\plugin.json**. Use the same account and privilege level as your desktop apps.

## ⚙️ Setup

Use Connect Kick for chat and clips. Use Connect Speech for text-to-speech. Moderation shortcuts require the Kick chat input to have focus.

1. For speech controls create a [KickBot API key](https://kickbot.com/docs/api/start/api-keys) with read and write permission. Use **Connect Speech** on your PC and paste that key. TTS settings may require account verification. The queue and current speech are separate controls.
2. For chat and clips use a [Kick OAuth user token](https://docs.kick.com/getting-started/generating-tokens-oauth2-flow) with **chat:write**. Run **Connect Kick**, then enter the numeric broadcaster ID on chat and clip pads. Enable [!clip](https://kickbot.com/docs/chat-bot/clip-command) in KickBot and go live. KickBot controls the maximum clip length. Replace expired credentials from the corresponding Connect pad.
3. For chat modes, clear or reset, enable **Focused Kick chat shortcut** on each desired pad. Open Kick in Chrome, Edge or Firefox on the PC. Focus the empty chat box. Trigger the pad on your phone or virtual pad. The plugin sends fixed [moderation commands](https://help.kick.com/en/articles/7109164-how-to-moderate-your-kick-chat) using the keyboard. Reset sends four commands. The shortcuts are disabled by default and require moderation rights.

**Check focus before pressing.** A title check cannot verify the exact text field. Avoid typing or switching windows during reset. A shortcut badge confirms key delivery only. Check the result in chat.

## 🎛️ Touch panels

Drag a panel to a pad in the matching Stream Pad 1.0.0 build. Set it up in **Edit pad**, then choose **Controls** or tap the pad on your phone or Virtual pad. Tap outside to dismiss. Status checks for panels run while the panel is open.

| Panel | Controls |
| --- | --- |
| **Speech Mixer** | Connect Speech on the PC to see speech status, drag volume, switch speech on or off, skip a message or clear the queue. Choose a horizontal or vertical slider. |
| **Clip Controls** | Choose a length and send the clip command or open the bot dashboard. Requires the bot clip command in your chat. |
| **Chat Modes** | Use separate on and off controls for focused chat shortcuts. Enable the shortcut in Edit pad and focus an empty Kick chat box. Check chat for the actual state. |
| **Quick Replies** | Save up to three messages for the configured broadcaster. Each enabled reply posts immediately. |

## Hotkeys

In **Edit pad → Hotkeys**, choose **+ Add** beside a control. For a slider or timing preset, pick the value to send. The panel’s own shortcut opens the panel. Standalone actions use the same hotkey recorder.

## Single actions

Expand **Single actions** for standalone pads. Setup actions stay visible beside the panels.

| Pad | Settings |
| --- | --- |
| Connect Speech | Tap to run |
| Connect Kick | Tap to run |
| Bot Dashboard | Tap to run |
| Send Kick Chat | Kick broadcaster ID, Message |
| Request Clip | Kick broadcaster ID, Seconds |
| Text to Speech | Action |
| Skip Current Speech | Tap to run |
| Clear Speech Queue | Tap to run |
| Speech Volume | Volume (%) |
| Slow Mode | Focused Kick chat shortcut, Mode, Seconds |
| Subscribers Only | Focused Kick chat shortcut, Mode |
| Followers Only | Focused Kick chat shortcut, Mode |
| Emote Only | Focused Kick chat shortcut, Mode |
| Clear Chat | Focused Kick chat shortcut |
| Reset Chat Modes | Focused Kick chat shortcut |

## Troubleshooting

Open **Help** on the pad for setup instructions. A queued command is pending. Check its badge for the result. Use only profiles you trust and check imported actions before enabling them. A connected service acts as your current account. A desktop shortcut reports the key delivery only.

## 🛠️ For developers

Start with an action ID in [plugin.json](plugin.json) and follow it into [src/plugin.c](src/plugin.c). The [SDK header](../Shared/SDK/StreamPadKit.h) provides `SP_PLUGIN_ALL(serviceEvent)`. The [shared runtime](../Shared/Runtime.h) calls `check()` to validate each job and `run()` for background work.

## 📜 Changelog

### [1.0.6]

- Clarified which SDK files you can reuse and how the software license covers official GoldKingZ plugins. Plugin controls and saved settings are unchanged.

### [1.0.5]

- Updated all 19 Help guides with short instructions in English, Arabic, Russian and Simplified Chinese.
- Added specific steps for each speech and chat action, including reminders to check the active chat box before using moderation shortcuts.

### [1.0.4]

- Kick chat, speech and clip controls now use the StreamPadKit SDK. Existing pads keep their action IDs and settings.

### [1.0.3]

- Added per-control hotkeys, separate setup messages for speech and chat, and checks for conflicting speech state.

### [1.0.2]

- Added Speech Mixer, Clip Controls, Chat Modes and Quick Replies as touch panels. Existing pads and shortcuts keep working.

### [1.0.1]

- Renamed the plugin and build folder to Kick. The plugin ID, all 15 action IDs and saved credentials are unchanged.
- Use **Connect Speech** for your KickBot API key and **Connect Kick** for your Kick token.

### [1.0.0]

- First GoldKingZ release for Stream Pad with dedicated action artwork and setup guides.

---

Copyright © 2026 **[GoldKingZ](https://github.com/oqyh)**. [Software license](LICENSE.md) · [Plugin developer license](PLUGIN-LICENSE.md) · [Third-party notices](Third-party.txt)

Independent integration. Product names belong to their respective owners.

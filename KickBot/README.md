<hr>

<h2 align="center">.:[ Community | Support ]:.</h2>

<p align="center">
  <a href="https://discord.com/invite/U7AuQhu"><img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Discord"></a>
  <a href="https://steamcommunity.com/id/oQYh"><img src="https://img.shields.io/badge/Steam-1B2838?style=for-the-badge&amp;logo=steam&amp;logoColor=white" alt="Steam"></a>
  <a href="https://ko-fi.com/goldkingz"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&amp;logo=kofi&amp;logoColor=white" alt="Support GoldKingZ on Ko-fi"></a>
</p>

---

# [Stream Pad] KickBot (1.0.0)

Send Kick chat, request clips and control KickBot speech. Opt in to focused browser shortcuts for moderation.

## 📥 Installation

Install **KickBot** in **Plugins → Plugin Hub**. For a local build, keep the sibling **Shared** directory, run **build.bat** inside **KickBot** and import **release\KickBot\plugin.json**. Use the same account and privilege level as your desktop apps.

## ⚙️ Setup

Connect Kick for chat and clips. Connect KickBot separately for TTS. Moderation shortcuts require the Kick chat input to have focus.

1. For speech controls create a [KickBot API key](https://kickbot.com/docs/api/start/api-keys) with read and write permission. Use **Connect KickBot** on your PC and paste that key. TTS settings may require account verification. The queue and current speech are separate controls.
2. For chat and clips use a [Kick OAuth user token](https://docs.kick.com/getting-started/generating-tokens-oauth2-flow) with **chat:write**. Run **Connect Kick**, then enter the numeric broadcaster ID on chat and clip pads. Enable [!clip](https://kickbot.com/docs/chat-bot/clip-command) in KickBot and go live. KickBot controls the maximum clip length. Replace expired credentials from the corresponding Connect pad.
3. For chat modes, clear or reset, enable **Focused Kick chat shortcut** on each desired pad. Open Kick in Chrome, Edge or Firefox on the PC. Focus the empty chat box. Trigger the pad on your phone or virtual pad. The plugin sends fixed [moderation commands](https://help.kick.com/en/articles/7109164-how-to-moderate-your-kick-chat) using the keyboard. Reset sends four commands. The shortcuts are disabled by default and require moderation rights.

**Check focus before pressing.** A title check cannot verify the exact text field. Avoid typing or switching windows during reset. A shortcut badge confirms key delivery only. Check the result in chat.

## 🎛️ Actions

| Pad | Settings |
| --- | --- |
| Connect KickBot | Tap to run |
| Connect Kick | Tap to run |
| KickBot Dashboard | Tap to run |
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

## 📜 Changelog

### [1.0.0]

- First GoldKingZ release for Stream Pad with dedicated action artwork and setup guides.

---

Copyright © 2026 **[GoldKingZ](https://github.com/oqyh)**. [Software license](LICENSE.md) · [Plugin developer license](PLUGIN-LICENSE.md) · [Third-party notices](Third-party.txt)

Independent integration. Product names belong to their respective owners.

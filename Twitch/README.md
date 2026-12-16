<hr>

<h2 align="center">.:[ Community | Support ]:.</h2>

<p align="center">
  <a href="https://discord.com/invite/U7AuQhu"><img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Discord"></a>
  <a href="https://steamcommunity.com/id/oQYh"><img src="https://img.shields.io/badge/Steam-1B2838?style=for-the-badge&amp;logo=steam&amp;logoColor=white" alt="Steam"></a>
  <a href="https://ko-fi.com/goldkingz"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&amp;logo=kofi&amp;logoColor=white" alt="Support GoldKingZ on Ko-fi"></a>
</p>

---

# [Stream Pad] Twitch (1.0.5)

One plugin for stream management, chat, clips, alerts, giveaways and live channel monitoring.

## 📥 Installation

Install **Twitch** in **Plugins → Plugin Hub**. For a local build, keep the sibling **Shared** directory, run **build.bat** inside **Twitch** and import **release\Twitch\plugin.json**. Use the same account and privilege level as your desktop apps.

## ⚙️ Setup

Use Connect Twitch on this PC with a broadcaster user token. See the plugin README for action permissions.

1. Register your app and [authorize a Twitch user token](https://dev.twitch.tv/docs/authentication/getting-tokens-oauth/) for your own broadcaster account. Select just the permissions you use.
2. Run **Connect Twitch** on this PC. Paste the access token without a Bearer prefix. The plugin checks it with Twitch to obtain the client ID and your user ID. Reconnect when it expires. **Forget** removes the local credential.
3. Test with **Live Viewers**. Tap **Stream Alerts** to start a live [EventSub](https://dev.twitch.tv/docs/eventsub/handling-websocket-events/) session. Chat only uses one subscription. All attempts five. Missing permissions can leave a partial count. Tap to stop, or tap to reconnect after a disconnect. One session is shared across your pads.
4. For giveaways, wait for chat access, open entries, check Entry Count, close and draw. The plugin accepts one **!join** per login, up to 4,096 people. Drawing removes the winner and attempts to announce the result. A new giveaway resets previous entries. Chat messages are never saved. Review local rules before running a giveaway.

| Action | Twitch user scopes |
| --- | --- |
| Chat and giveaway announcements | user:write:chat |
| Chat events, !page and !join | user:read:chat |
| Follows, subscriptions, cheers and point redemptions | moderator:read:followers, channel:read:subscriptions, bits:read, channel:read:redemptions |
| Chat settings and delay | moderator:manage:chat_settings |
| Clear chat | moderator:manage:chat_messages |
| Timeout, ban, unban | moderator:manage:banned_users |
| Stream title, category, tags and markers | channel:manage:broadcast |
| Commercials | channel:edit:commercial |
| Create clip | clips:edit |

Clip to Chat needs clip and chat permissions. The recent clip pad checks up to 100 results from the last day. Monitor and viewer pads poll every 30 seconds while the host requests live data. For eligibility and current limits see the [Twitch API](https://dev.twitch.tv/docs/api/reference/).

## 🎛️ Touch panels

Drag a panel to a pad in the matching Stream Pad 1.0.0 build. Set it up in **Edit pad**, then choose **Controls** or tap the pad on your phone or Virtual pad. Tap outside to dismiss. Status checks for panels run while the panel is open.

| Panel | Controls |
| --- | --- |
| **Stream Controls** | Check the audience, create or share a clip, open a recent clip, place a marker or open the dashboard. Pick an ad duration and confirm before sending. |
| **Chat Modes** | Toggle slow, subscribers, followers, emotes, unique messages and chat delay. Highlights reflect channel settings. Confirm before clearing chat. |
| **Giveaway & Alerts** | Start alerts, open entries, follow the entry count, close entries and confirm the winner draw. The result goes to chat. |
| **Moderation** | Enter a login in Edit pad. Choose a timeout length or use ban and unban. Confirm each change. |
| **Quick Replies** | Save Welcome, Links and Thanks messages. Each enabled reply posts immediately. |

## Hotkeys

In **Edit pad → Hotkeys**, choose **+ Add** beside a control. For a slider or timing preset, pick the value to send. The panel’s own shortcut opens the panel. Standalone actions use the same hotkey recorder.

## Single actions

Expand **Single actions** for standalone pads. Setup actions stay visible beside the panels.

| Pad | Settings |
| --- | --- |
| Connect Twitch | Tap to run |
| Creator Dashboard | Tap to run |
| Live Viewers | Tap to run |
| Channel Monitor | Channel login |
| Send Chat | Message |
| Clear Chat | Tap to run |
| Emote Only | Action |
| Followers Only | Action, Minimum follow (minutes) |
| Subscribers Only | Action |
| Slow Mode | Action, Wait (seconds) |
| Unique Messages | Action |
| Chat Delay | Action, Delay (seconds) |
| Run Commercial | Seconds |
| Stream Details | Title, Category name, Tags separated by commas |
| Stream Marker | Description |
| Create Clip | Tap to run |
| Clip to Chat | Tap to run |
| Open Recent Clip | Tap to run |
| Timeout / Ban | User login, Seconds (0 for permanent ban), Reason |
| Unban User | User login |
| Stream Alerts | Subscriptions |
| Giveaway | Action |
| Entry Count | Tap to run |

## Troubleshooting

Open **Help** in **Edit pad** for instructions in the selected Stream Pad language. A queued command is pending. Check its badge for the result. Use only profiles you trust and check imported actions before enabling them. A connected service acts as your current account. A desktop shortcut reports the key delivery only.

## 🛠️ For developers

Start with an action ID in [plugin.json](plugin.json) and follow it into [src/plugin.c](src/plugin.c). The [SDK header](../Shared/SDK/StreamPadKit.h) provides `SP_PLUGIN_ALL(serviceEvent)`. The [shared runtime](../Shared/Runtime.h) calls `check()` to validate each job and `run()` for background work.

## 📜 Changelog

### [1.0.5]

- Clarified which SDK files you can reuse and how the software license covers official GoldKingZ plugins. Plugin controls and saved settings are unchanged.

### [1.0.4]

- Added short Help instructions in English, Arabic, Russian and Simplified Chinese for all 28 actions.
- Clarified which actions send messages or clear chat immediately, how to grant permissions and when a timeout becomes a permanent ban.

### [1.0.3]

- Twitch chat, stream and giveaway controls now use the StreamPadKit SDK. Existing pads keep their action IDs and settings.

### [1.0.2]

- Added per-control hotkeys. Missing stream or chat data now shows an error. Invalid modes stop before a change is sent.

### [1.0.1]

- Added Stream Controls, Chat Modes, Giveaway & Alerts, Moderation and Quick Replies as touch panels. Existing pads and shortcuts keep working.

### [1.0.0]

- First GoldKingZ release for Stream Pad with dedicated action artwork and setup guides.

---

Copyright © 2026 **[GoldKingZ](https://github.com/oqyh)**. [Software license](LICENSE.md) · [Plugin developer license](PLUGIN-LICENSE.md) · [Third-party notices](Third-party.txt)

Independent integration. Product names belong to their respective owners.

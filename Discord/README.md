<hr>

<h2 align="center">.:[ Community | Support ]:.</h2>

<p align="center">
  <a href="https://discord.com/invite/U7AuQhu"><img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Discord"></a>
  <a href="https://steamcommunity.com/id/oQYh"><img src="https://img.shields.io/badge/Steam-1B2838?style=for-the-badge&amp;logo=steam&amp;logoColor=white" alt="Steam"></a>
  <a href="https://ko-fi.com/goldkingz"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&amp;logo=kofi&amp;logoColor=white" alt="Support GoldKingZ on Ko-fi"></a>
</p>

---

# [Stream Pad] Discord (1.0.17)

Connect once on your PC. Use a single pad for a favorite action, or open a panel to manage voice, members and channels.

## 📥 Installation

1. **Update Stream Pad.** Use the latest `StreamPad.exe` with Discord 1.0.17 for translated steps and separate copy controls. Existing pads keep their settings.
2. In **Plugins → Plugin Hub**, install or update **Discord**. For a local ZIP, select **Import local plugin**. To build from source, keep **Shared** beside **Discord**, run **Discord/build.bat** and import `release/Discord/plugin.json` from that folder.
3. Open Discord desktop on this PC. Run both apps under the same Windows user and privilege level.

## 🔗 Connect Discord

Add **Voice Control** or any Discord action that needs access. On your PC, choose **Edit pad → Connect Discord**. One connection covers all linked pads. If a pad needs access, follow the animated pointer on the PC.

1. Select or create an application in the [Discord Developer Portal](https://discord.com/developers/applications).
2. Under **OAuth2 → Redirects**, add `http://localhost` exactly and select **Save Changes**.
3. Under **General Information**, copy the numeric **Application ID**. Paste it in **Connect Discord** on the PC. Never paste a client secret or personal token.
4. Select **Connect** to save the ID and request access. Choose **Authorize** in Discord if prompted. To finish later, select **Save ID**. Choose **Connect** when you’re ready to authorize.
5. Join a call and test a pad. **Room Control**, **Voice Control**, **Channel Switcher** and the individual controls share this connection. **Open Discord** launches the desktop app without setup.

To check the saved ID after restarting, reopen **Connect Discord**. The field starts masked. Use **Show** to check the digits and **Hide** when done. The field also hides the digits automatically after 15 seconds. To switch applications, choose **Forget connection** and confirm. This clears the saved ID and access for all Discord pads on this PC. You can also revoke access in Discord.

Open **Help** in Connect Discord for the setup guide. The instructions below each animation follow the Stream Pad language. Use the arrows or dots to stay on a step. Select **Auto** to resume. Steps 4 and 5 show the redirect address on its own line with **Copy**.

![Discord setup guide](images/room-guide.gif)

The plugin uses [Discord’s local RPC connection](https://docs.discord.com/developers/topics/rpc) and [S256 PKCE](https://docs.discord.com/developers/topics/oauth2). Discord controls eligibility and granted permissions. If authorization fails, check the redirect, application access and tester permissions. Reopen **Connect Discord** to retry. Some camera and screen sharing controls may still need the Discord desktop window.

The Application ID and authorization stay in Windows Credential Manager for this user. They stay out of profiles and paired devices. Shared profiles can include your channel names and IDs.

## 🎛️ Single actions

Expand **Discord → Single actions** and drag an action onto the board. The voice, call and channel actions use the saved RPC connection. Use **Hotkeys → + Add** to trigger the pad from your keyboard.

### Pick your images

Select a pad, then choose **Image** under each state in **Edit pad**. Each action includes default pictures. The mic and deafen pads show the chosen picture directly. The separate indicators in **Voice Control** still have their own settings.

| Action | ON | OFF | Unavailable |
| --- | --- | --- | --- |
| Mute / unmute mic | Mic is unmuted | Mic is muted | Two images only |
| Deafen / undeafen | You are deafened | You can hear the call | Two images only |
| Toggle camera | Camera is on | Camera is off | No call, camera unavailable or state unknown |
| Share screen | Sharing is active | In a call without sharing | No call or state unknown |
| Leave call | You are in a call | No active call | Call status unknown |

**Leave call** defaults to **One press to leave**. For confirmation, choose **When pressing Disconnect → Ask before leaving** and **Apply settings**. The Voice Control panel has a separate choice.

**Camera** and **Share screen** need an active call. The plugin tries the authorized RPC command when available. It can use the visible desktop controls when Discord does not support that command. Choose a screen or window and confirm **Go Live** in Discord when prompted. Opening the picker alone does not mean that you are live.

### Open a channel

In Discord, enable **User Settings → Advanced → Developer Mode**. Right-click the destination and choose **Copy Channel ID**. Paste the ID into **Open channel** in Stream Pad. Check the detected name and type, select **One tap** or **Ask first**, then choose **Apply settings**. The same action opens a text channel or joins a voice channel.

When you upgrade, the editor carries valid IDs from **Open text channel** and **Join voice channel** into **Open channel**. Check the destination before using it. Replace any old **Hold to talk**, **Hold to mute** or **Toggle overlay** pads you still use. Those actions are retired.

## 🎙️ Voice Control

Tap the pad to open its panel. The slider controls Discord playback. Start audio in Discord first. **Camera**, **Share** and **Disconnect** control your own call. Share and Disconnect stay gray until a call is detected. A disabled camera can mean that Windows has no camera or Discord has disabled video.

The panel can also use Discord’s visible English desktop controls. Keep one Discord window open with the call controls visible and close popouts. If you previously configured a **Send to Discord** key, remove it from that control to try direct operation. **Trigger control** hotkeys can remain.

To confirm a disconnect, select **When pressing Disconnect → Ask before leaving** and apply. The first tap then highlights the confirmation. **One press to leave** is the default.

All three panel holds start **Off**. Select a pad, choose its hold action in **Edit pad** and click **Apply settings**. Hold the pad for just over half a second on Virtual Pad or your phone, or hold **Controls** in the editor.

### Choose your indicators

Open **Edit pad → Right-side indicators**. Drag the handles or use the arrows to set the top, middle and bottom positions. Each indicator keeps its position when another disappears. Choose **Always**, one of the two states, or **Hidden** for each. For example, **Only when muted** shows the mic when muted and **Only while sharing** shows a green screen while sharing. Choose **Apply settings** to save.

Under **Hold pad to**, select mic mute, deafen, camera or screen sharing. A tap still opens the controls. Camera and screen sharing need an available device or active call respectively. Discord may ask you to pick a screen.

## 💬 Channel Switcher

1. In Discord, enable **User Settings → Advanced → Developer Mode**. Right-click a text or voice channel and select **Copy Channel ID**.
2. Edit a **Channel Switcher** pad. Paste the ID and wait for the name. A headset identifies a voice channel and a chat bubble identifies a text channel. If access is missing, use **Connect Discord** on the PC. The circular arrow retries the lookup. Checking a name never joins a call.
3. Choose **+ Add** to mix up to 15 channels on one pad. Removing one row keeps the other channels and their shortcuts in place.
4. At the top of each row, choose **One tap** (default) or **Ask first**. Select **Apply settings**. One tap opens the text channel or joins the voice channel immediately, including when you are already in a call.
5. With **Ask first**, the first tap highlights the destination and shows **Yes, open** or **Yes, join**. Tap it again within six seconds to confirm. Waiting or closing the panel cancels the request. Each row keeps its own choice.
6. **Vertical** starts at the top by default. Choose **Horizontal** to start on the left. Both follow your saved order. **Open Discord** stays below the channels while you scroll.
7. Drag a name by its dotted handle. You can also focus the handle and use the up and down arrow keys. **Apply settings** saves the order and collapses the rows. Use the pencil to edit the ID or confirmation. Shortcuts stay with their original channel.

For a shortcut, select a channel under **Hold pad to open** and apply. A hold follows its saved destination through reordering. With **Ask first**, a hold opens the confirmation. Tap the highlighted channel to continue. Changing or removing its ID clears the shortcut.

If a name is missing, check your channel ID and access in Discord. Refresh the row and apply again.

## ⚙️ Optional Voice Control shortcuts

In [Discord → User Settings → Keybinds](https://support.discord.com/hc/en-us/articles/217083547-How-do-I-add-different-Keybinds), assign a shortcut to a supported action. Leave that settings page before testing. In **Voice Control → Edit pad → Hotkeys**, use **+ Add** beside the control, choose **Send to Discord** and record the same shortcut. Use a different key combination for **Trigger control**.

This outgoing key option belongs to the panel. The single-action pads use the shared connection. A sent key confirms delivery to Windows only. Check the result in Discord if the status is unclear.

## 🔊 Room access

Open the pad to see the members in your voice channel. Your row appears only while you’re alone. The header counts everyone, including you. For example, **2/5** means two people in a room with five places. If Discord reports no limit, you’ll see **2**. Tap another person to adjust their volume, then tap the same row to collapse the controls.

On new pads, **Hold a member to mute or unmute them** starts on. Hold a member’s row for just over half a second to toggle mute for yourself. Turn this option off if you prefer tapping a member and using **Mute for me**. Existing pads keep the saved choice.

Use **Hold pad to → Mute or unmute everyone for me** for a separate gesture on the closed pad. This needs the connected room list. If anyone else is audible, a hold mutes everyone else for you. If everyone else is muted, it unmutes them all, including people you previously muted individually. Your own mic and everyone’s volume levels stay unchanged.

Turn off **Show who’s speaking** to hide the speaker portraits on the pad and the talking rings in the member list. Choose **Apply settings** to save.

With Discord speaking events available, **Room Control** shows up to nine active speakers in a 3 × 3 grid on the pad. The newest speaker appears slightly larger at the top left. Other portraits move right and then down without changing size. When someone stops, any earlier person still speaking can return to the display. The green ring follows Discord’s speaking events. No audio is recorded. The panel shows member names and portraits. The app and paired devices request portraits from [Discord’s CDN](https://docs.discord.com/developers/reference#image-formatting). If a member has no custom image, their Discord default avatar appears. A silhouette appears while the image loads or when Discord’s CDN is unavailable.


- The full member list requires an [authorized Discord RPC application](https://docs.discord.com/developers/topics/rpc) with access to the desktop client. For development use an authorized tester account. A normal Discord sign-in or bot token alone does not grant RPC access.
- Use **Connect Discord** on the PC to renew expired access.
- Join a voice channel and open **Room Control**. The panel displays up to 128 members. Member selection clears if the person leaves or the room changes. Discord may reset personal audio settings when RPC disconnects.
- Earlier installations with a saved moderation credential retain their existing permission checks. To disable this integration, remove the `StreamPad/GoldKingZ/DiscordModerator` entry under Windows Credential Manager → Windows Credentials and restart Stream Pad. No moderation setup is needed for room audio or channel switching.
- Use sharing only with trusted devices. A paired controller can see names and operate enabled controls.

## Troubleshooting

- **No setup button or image options** — Use the EXE supplied with Discord 1.0.13 or a newer Stream Pad build.
- **Access failed or expired** — Open **Connect Discord** on the PC. Show the saved ID, check the redirect and try **Connect** again. Approve the request in Discord if asked.
- **Camera or sharing unavailable** — Join a call, check Discord’s device settings and restore the main Discord desktop window. Some actions depend on Discord permissions or visible controls.
- **Old pad unavailable** — Review its action in Edit pad. Choose a current action if the old one was retired.

## 🛠️ For developers

Start with an action ID in [plugin.json](plugin.json) and follow it into [src/plugin.c](src/plugin.c). The [SDK header](../Shared/SDK/StreamPadKit.h) provides `SP_PLUGIN_ALL(serviceEvent)`. The [shared runtime](../Shared/Runtime.h) calls `check()` to validate each job and `run()` for background work.

## 📜 Changelog

### [1.0.17]

- Clarified which SDK files you can reuse and how the software license covers official GoldKingZ plugins. Plugin controls and saved settings are unchanged.

### [1.0.16]

- Added short instructions in English, Arabic, Russian and Simplified Chinese for every Discord action and all eight setup steps.
- Moved the instructions below the animations. The redirect address has its own copy row in the updated app.

### [1.0.15]

- Updated Help and setup instructions for **Edit pad → Connect Discord**. The latest Stream Pad build hides the separate setup action and keeps existing pads and saved IDs.

### [1.0.14]

- Discord voice, room and channel controls now use the StreamPadKit SDK. Existing pads keep their action IDs and settings.

### [1.0.13]

- **Connect Discord** brings setup to the top of the plugin. Save a masked Application ID on this PC and authorize once for all Discord pads.
- **Single actions** use the shared Discord RPC connection. Pick separate images for mic, deafen, camera, sharing and call status. **Leave call** can ask before disconnecting.
- **Open channel** detects text and voice channels. It replaces **Open text channel** and **Join voice channel**. Removed **Hold to talk**, **Hold to mute** and **Toggle overlay** from Single actions.
- Update both Stream Pad and Discord for the new connection editor, channel migration and state images.

### [1.0.12]

- **Room Control** lets you hide speaker indicators. Holding a member toggles local mute by default on new pads. You can assign a separate hold to mute or unmute everyone else locally.
- **Voice Control** lets you reorder mic, deafen and sharing indicators and choose when each appears. Hold the pad for a chosen call action. Hold to talk and Hold to mute remain available as separate pads.
- **Channel Switcher** can open a saved destination on hold. It follows the channel when you reorder and respects **Ask first**. All three pad holds start off.

### [1.0.11]

- **Room Control** shows your row only when you’re alone. The header counts everyone, including you. A room with two members and a limit of five shows **2/5**. An unlimited room shows **2**.
- **Channel Switcher** detects voice and text channels from their IDs. The chat or headset icon appears beside the name. One tap and Ask first are still available for each channel.

### [1.0.10]

- **Channel Switcher** starts in Vertical mode. Existing layout choices stay saved.
- **Room Control** shows the member list without extra instructions. A solo room shows your own row. Turn on **Hold to mute or unmute for me** in Edit pad to toggle another member’s audio locally.
- The member list and speaker grid show Discord default avatars when a member has no custom image.
- Fixed the green screen sharing badge below the mic on Virtual Pad and phone. Update Stream Pad and the Discord plugin together.

### [1.0.9]

- Choose **Horizontal** to start on the left or **Vertical** to start at the top. Drag channel names into order and select **Apply settings**. Use the pencil to edit one channel. **Open Discord** stays below the list.
- **Voice Control** disables Share and Disconnect outside a call. A green screen appears below the mic on the pad during a confirmed share.
- **Room Control** shows up to nine speakers in a 3 × 3 grid. The newest speaker appears at the top left with a slightly larger portrait.

### [1.0.8]

- A green screen appears beside the microphone during a confirmed screen share. The Share button also shows **Sharing**.
- Channel Switcher defaults to **One tap**. Set any text or voice channel to **Ask first** to see the destination before you confirm. Switching during a call respects the same choice.

### [1.0.7]

- Added shared setup from Channel Switcher, Share and Room Control. Help includes step navigation and a copyable redirect address.
- Added call detection, optional leave confirmation and four live speaker portraits.
- Share opens the visible Discord picker when available. You choose the source in Discord.

- Room Control now includes the masked Application ID field and an animated setup guide. Existing authorized connections are reused.
- Channel Switcher supports 15 named text or voice destinations per pad and asks before moving an active call when Discord requires confirmation.
- Voice Control shows unavailable cameras in gray. Removed the standalone moderation setup action.
- Single actions are grouped by purpose. Text and voice shortcuts use one channel ID and can name the pad automatically.

### [1.0.6]

- Added Discord approval using your Application ID, automatic renewal for public clients and optional Camera and Share permissions.
- Separated pending controls, gave presses priority over status polls and added specific messages for duplicate requests and setup.
- Added reconnect backoff and desktop voice fallback after failed reads. Unconfirmed writes are never repeated automatically.

### [1.0.5]

- Added desktop call controls for Share, Camera and Disconnect, plus one-tap leave through authorized RPC. Saved outgoing keybinds still work.
- Removed Speaker mute and kept the playback slider. Mic and deafen can now operate buttons exposed through Windows Invoke as well as Toggle.
- Added call feedback to the panel. Unsupported or ambiguous controls produce a message.

### [1.0.4]

- Added local Room Control for the member menu opened on the same Windows PC. Only supported volume and mute controls appear. Changing the menu invalidates the old selection.
- Moved optional account and moderation setup to **Single actions**. Existing connected setups keep their room lists.

### [1.0.3]

- Voice Control, Toggle Mute and Toggle Deafen follow changes made in Discord. Check the state through authorized RPC or the Windows desktop controls. Unavailable readings show a question mark.
- All pads share a background status check. Saved keys still work in desktop mode. A failed or uncertain RPC write never sends a second toggle.

### [1.0.2]

- Added Room Control with personal volume, mute and permission-checked voice disconnect. Record matching Discord shortcuts in Hotkeys and assign independent triggers.

### [1.0.1]

- Added Voice Control and Channel Switcher as touch panels. Existing pads and shortcuts keep working.

### [1.0.0]

- First GoldKingZ release for Stream Pad with dedicated action artwork and setup guides.

---

Copyright © 2026 **[GoldKingZ](https://github.com/oqyh)**. [Software license](LICENSE.md) · [Plugin developer license](PLUGIN-LICENSE.md) · [Third-party notices](Third-party.txt)

Independent integration. Product names belong to their respective owners.

<hr>

<h2 align="center">.:[ Community | Support ]:.</h2>

<p align="center">
  <a href="https://discord.com/invite/U7AuQhu"><img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Discord"></a>
  <a href="https://steamcommunity.com/id/oQYh"><img src="https://img.shields.io/badge/Steam-1B2838?style=for-the-badge&amp;logo=steam&amp;logoColor=white" alt="Steam"></a>
  <a href="https://ko-fi.com/goldkingz"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&amp;logo=kofi&amp;logoColor=white" alt="Support GoldKingZ on Ko-fi"></a>
</p>

---

# [Stream Pad] VoiceMeeter (1.0.3)

### Switch VoiceMeeter Mixer Settings With A Pad Or Hotkey

<details>
<summary>🖼️ VoiceMeeter Previews (Click to expand 🔽)</summary>

#### VoiceMeeter Toggle

![VoiceMeeter Toggle settings in the Stream Pad editor](https://raw.githubusercontent.com/oqyh/StreamPadHub/main/VoiceMeeter/Previews/Toggle.png)

| Audio On-Off | 🟢 On | 🔴 Off |
| --- | :---: | :---: |
| **Microphone** | <img src="https://raw.githubusercontent.com/oqyh/StreamPadHub/main/VoiceMeeter/images/active.gif" width="100" alt="Microphone on"> | <img src="https://raw.githubusercontent.com/oqyh/StreamPadHub/main/VoiceMeeter/images/muted.gif" width="100" alt="Microphone off"> |
| **Music** | <img src="https://raw.githubusercontent.com/oqyh/StreamPadHub/main/VoiceMeeter/images/music-on.gif" width="100" alt="Music on"> | <img src="https://raw.githubusercontent.com/oqyh/StreamPadHub/main/VoiceMeeter/images/music-off.gif" width="100" alt="Music off"> |
| **Speaker** | <img src="https://raw.githubusercontent.com/oqyh/StreamPadHub/main/VoiceMeeter/images/speaker-on.gif" width="100" alt="Speaker on"> | <img src="https://raw.githubusercontent.com/oqyh/StreamPadHub/main/VoiceMeeter/images/speaker-off.gif" width="100" alt="Speaker off"> |

#### Image Library

![All six Audio On-Off animations under Animated and VoiceMeeter](https://raw.githubusercontent.com/oqyh/StreamPadHub/main/VoiceMeeter/Previews/Animated.png)

</details>

---

## 📦 Dependencies

- [Stream Pad](https://github.com/oqyh/StreamPad/releases/latest) for Windows x64 with plugin ABI 1
- [VoiceMeeter](https://vb-audio.com/Voicemeeter/) installed and running on the same PC

---

## 📥 Installation

### Plugin Installation

Use the Stream Pad build that supports plugin image folders. For manual installation, copy the whole `release\VoiceMeeter` folder. Keep `StreamPadPlugin.dll` and `plugin.json` at the top level and all artwork inside `images`.

1. Open **Stream Pad → Plugins → Plugin Hub**.
2. Select **VoiceMeeter → Details** and review the source. Choose **Install** or **Update**.
3. Start VoiceMeeter. Drag **Plugins → VoiceMeeter → VoiceMeeter Toggle** onto a pad.
4. Choose the strips and bus you use, select **Apply settings** and press the pad.

---

## ⚙️ Configuration

> [!IMPORTANT]
> **Plugin Folder**  
> `%LOCALAPPDATA%\StreamPad\Plugins\VoiceMeeter`  
> **Mixer Settings**  
> Select the pad and edit the three fields below. The defaults switch the A2 output on strips 3 and 4. Check that those routes exist in your mixer.

## 🛠️ `VoiceMeeter Toggle`

<details>
<summary>Audio On-Off Images (Click to expand 🔽)</summary>

1. Select a **VoiceMeeter Toggle** pad. Under **Mode 1 Image**, click **Choose Image**.
2. Open **Animated → VoiceMeeter** and double-click the green microphone, music or speaker animation.
3. Open **Mode 2 Image → Choose Image** and pick its red partner. Swap the colors if Mode 1 means muted in your mixer.
4. For a still image, open **Static → VoiceMeeter**. The artwork changes how the state looks. Your check and key press fields control the mixer.

Plugin authors can follow the [image category example](https://github.com/oqyh/StreamPadHub/blob/main/VoiceMeeter/CUSTOM-PLUGINS.md#image-categories-from-github) to package their own artwork.

</details>

<details>
<summary>Main Config (Click to expand 🔽)</summary>

| Property | Description | Values | Required |
| --- | --- | --- | --- |
| `Mode 1 Check` | Shows ON when both routes are enabled | `Strip[3].A2 = 1;Strip[4].A2 = 1` | Yes |
| `Mode 1 Key Press` | Enables both routes | `Strip[3].A2 = 1;Strip[4].A2 = 1` | Yes |
| `Mode 2 Key Press` | Disables both routes | `Strip[3].A2 = 0;Strip[4].A2 = 0` | Yes |

</details>

<details>
<summary>Example Config For A Single Mute Button (Click to expand 🔽)</summary>

| Property | Description | Values | Required |
| --- | --- | --- | --- |
| `Mode 1 Check` | Checks if the first strip is muted | `Strip[0].Mute = 1` | Yes |
| `Mode 1 Key Press` | Mutes the strip | `Strip[0].Mute = 1` | Yes |
| `Mode 2 Key Press` | Unmutes the strip | `Strip[0].Mute = 0` | Yes |

</details>

<details>
<summary>Hotkeys Config (Click to expand 🔽)</summary>

| Property | Description | Values | Required |
| --- | --- | --- | --- |
| `Toggle` | Changes to the other mode | Example `Ctrl+Shift+M` | Optional |
| `ON · Mode 1` | Applies Mode 1 only when needed | Example `Ctrl+Shift+1` | Optional |
| `OFF · Mode 2` | Applies Mode 2 only when needed | Example `Ctrl+Shift+2` | Optional |

</details>

Use **Edit pad → Hotkeys → + Add** for each shortcut. The examples above start unassigned. If the mixer state is unavailable, the plugin skips the change.

## 📁 Plugin Files

<details>
<summary>Build And Install Locally (Click to expand 🔽)</summary>

1. Open the [build guide](https://github.com/oqyh/StreamPadHub/blob/main/VoiceMeeter/BUILD.md). Run `build.bat` from the VoiceMeeter source folder.
2. Copy `release\VoiceMeeter` into **Plugins → Open Plugins folder**. Keep one folder for `gkz.voicemeeter`.
3. To create an independent plugin, follow the [starter guide](https://github.com/oqyh/StreamPadHub/blob/main/VoiceMeeter/CUSTOM-PLUGINS.md).

</details>

---

## 📄 License

Copyright © 2026 **[GoldKingZ](https://github.com/oqyh)** (oqyh). All rights reserved.

In this table, “your” refers to GoldKingZ (oqyh), the creator of Stream Pad.

| Permission | Allowed |
| --- | :---: |
| Download and use for free | ✅ |
| Use while streaming or gaming | ✅ |
| Use for monetized content | ✅ |
| Create independent plugins | ✅ |
| Study publicly shared source code | ✅ |
| Report bugs and suggest improvements | ✅ |
| Rebrand Stream Pad | ❌ |
| Sell your application | ❌ |
| Redistribute modified versions | ❌ |
| Reuse your code in another project without permission | ❌ |
| Remove GoldKingZ credits | ❌ |
| Redistribute your original icons and animations | ❌ |

[GoldKingZ Software License](LICENSE.md) · [Plugin Developer License](PLUGIN-LICENSE.md)

Independent plugin authors may reuse the SDK header, starter example, guide snippets and plugin build templates under the Plugin Developer License. The VoiceMeeter implementation and original artwork remain protected.

---

## 📜 Changelog

<details>
<summary>📋 View Version History (Click to expand 🔽)</summary>

### [1.0.3]

- Moved both icons and all six GIFs to `images/`. The DLL and manifest stay at the top level.
- Both local builds and the Hub now package the artwork declared in `plugin.json`.

### [1.0.2]

- Moved the Audio On-Off collection into VoiceMeeter. The two microphone GIFs now sit alongside matching music and speaker pairs.
- Added all six animation previews to the Hub and documented their installation.
- Preserved existing mixer settings, hotkeys and image assignments.

### [1.0.1]

- Added category and action images and the VoiceMeeter groups under Static and Animated.
- Kept existing pad values and action IDs.

### [1.0.0]

- Added VoiceMeeter Toggle with a mixer state check and two configurable modes.

</details>

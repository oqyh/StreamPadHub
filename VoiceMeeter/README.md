<hr>

<h2 align="center">.:[ Community | Support ]:.</h2>

<p align="center">
  <a href="https://discord.com/invite/U7AuQhu"><img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Discord"></a>
  <a href="https://steamcommunity.com/id/oQYh"><img src="https://img.shields.io/badge/Steam-1B2838?style=for-the-badge&amp;logo=steam&amp;logoColor=white" alt="Steam"></a>
  <a href="https://ko-fi.com/goldkingz"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&amp;logo=kofi&amp;logoColor=white" alt="Support GoldKingZ on Ko-fi"></a>
</p>

---

# [Stream Pad] VoiceMeeter (1.0.12)

### Adjust Gain And Switch VoiceMeeter Routes From Your Pads

<details>
<summary>🖼️ VoiceMeeter Previews (Click to expand 🔽)</summary>

#### VoiceMeeter Toggle

![VoiceMeeter Toggle settings in the Stream Pad editor](https://raw.githubusercontent.com/oqyh/StreamPadHub/main/VoiceMeeter/Previews/Toggle.png)

| VoiceMeeter | On | Off |
| --- | :---: | :---: |
| Microphone | <img src="images/studio-mic-on.gif" width="100" alt="Microphone on"> | <img src="images/studio-mic-off.gif" width="100" alt="Microphone muted"> |
| Music | <img src="images/studio-music-on.gif" width="100" alt="Music on"> | <img src="images/studio-music-off.gif" width="100" alt="Music off"> |
| Speaker | <img src="images/studio-speaker-on.gif" width="100" alt="Speaker on"> | <img src="images/studio-speaker-off.gif" width="100" alt="Speaker off"> |
| Audio | <img src="images/studio-audio-on.gif" width="100" alt="Audio on"> | <img src="images/studio-audio-off.gif" width="100" alt="Audio off"> |

#### Image Library

![VoiceMeeter studio state pairs](https://raw.githubusercontent.com/oqyh/StreamPadHub/main/VoiceMeeter/Previews/Animated.png)

</details>

---

## 📦 Dependencies

- [Stream Pad](https://github.com/oqyh/StreamPad/releases/latest) for Windows x64 with plugin ABI 1
- [VoiceMeeter](https://vb-audio.com/Voicemeeter/) installed and running on the same PC

---

## 📥 Installation

### Plugin Installation

Update Stream Pad and the plugin together to see the translated steps and separate copy rows. For manual installation, copy the whole `release\VoiceMeeter` folder. Keep `StreamPadPlugin.dll` and `plugin.json` at the top level and all artwork inside `images`.

1. Open **Stream Pad → Plugins → Plugin Hub**.
2. Select **VoiceMeeter → Details** and review the source. Choose **Install** or **Update**.
3. Start VoiceMeeter. Under **Plugins → VoiceMeeter**, drag **VoiceMeeter Gain** or **VoiceMeeter Toggle** onto a pad.
4. Choose the strips and bus you use, select **Apply settings** and press the pad.

---

## ⚙️ Configuration

1. Select a Toggle or Gain pad and open **Help**.
2. Use the arrows or dots to review a step. **Auto** resumes the loop.
3. Read the instructions below the animation. They follow the app language.
4. Enter your API line or use **Copy** on an example row and paste it into **API parameter**.
5. Check the preview and select **Fill fields**.
6. In the pad editor, select **Apply settings** to save.

> [!IMPORTANT]
> **Plugin Folder**  
> `%LOCALAPPDATA%\StreamPad\Plugins\VoiceMeeter`  
> **Mixer Settings**  
> Choose strips and buses that exist in your mixer. Gain defaults to `Strip[2].Gain`. Toggle defaults to A2 on `Strip[3]` and `Strip[4]`. The API counts from zero.

## 🛠️ `VoiceMeeter Gain`

<img src="images/gain.png" width="80" alt="Mint speaker and gain slider">

New Gain pads use this icon automatically in the updated app. To use it on an existing pad, choose **Image → Static → VoiceMeeter → Gain**. You can move, resize or replace it like any other pad image.

<details>
<summary>Find A Fader And Adjust Its Level (Click to expand 🔽)</summary>

![Hover over the third input fader and read its API line at the top of VoiceMeeter.](images/gain-guide.gif)

1. Select a **VoiceMeeter Gain** pad and open **Edit pad → Help**. In VoiceMeeter, hover over the fader you want to control.
2. Paste the whole line, such as `Strip[2].Gain = 0.00;`, or type `Strip[2].Gain`. The number after `=` is the current level. The pad saves only the parameter name.
3. Choose **Fill fields**. Under **Slider direction**, choose **Vertical** (up increases gain) or **Horizontal** (right increases gain). Select **Apply settings**.
4. Tap the pad on your Virtual pad or paired phone. Enable the pairing code when sharing with a phone. In the desktop editor, double-click the pad or choose **Gain**. Opening the slider reads the current level without changing it.
5. Drag to adjust the level or use **−** and **+** to change it by 1 dB at a time. The mark on the track is 0 dB. Tap the same pad again or tap outside the slider to close it. The last level stays in effect.

**Multiple parameters** let you control several strips. Separate the names with a semicolon, for example `Strip[2].Gain;Strip[3].Gain`. You can also include a bus such as `Bus[0].Gain`. The slider starts at the first target's level. Moving it sets all linked targets to the same dB value. If the plugin cannot read a target, it skips the change.

</details>

## 🛠️ `VoiceMeeter Toggle`

<details>
<summary>Find Your API Value (Click to expand 🔽)</summary>

Select a **VoiceMeeter Toggle** pad and click **Help** in the **Edit pad** header. The guide works offline in a Stream Pad build with plugin help support.

![Hover over A2 on Stereo Input 3. Read Strip[2].A2 at the top, then use 1 for Mode 1 and 0 for Mode 2.](images/api-guide.gif)

1. In VoiceMeeter, hover over the on/off button you want to control. Read the **API** line at the top of the mixer.
2. For `Strip[2].A2 = 0;`, the parameter is `Strip[2].A2` and its current value is `0`. Type the parameter in **API parameter** or paste the entire line. Keep the index exactly as shown. Stereo Input 3 uses `[2]` here.
3. Check the three values, then click **Fill fields**. This replaces the three fields in the editor. Review them and click **Apply settings** to save.
4. Press **Toggle** to try the button. For this example, the first press turns A2 on and the next turns it off if it started off.

| Field | Example | Purpose |
| --- | --- | --- |
| Mode 1 Check | `Strip[2].A2 = 1;` | Show ON when A2 is enabled |
| Mode 1 Key Press | `Strip[2].A2 = 1;` | Enable A2 |
| Mode 2 Key Press | `Strip[2].A2 = 0;` | Disable A2 |

**Multiple parameters** let you control two inputs with one pad. Paste the following Mode 1 example into **API parameter** to enable A2 on inputs 3 and 4.

```text
Strip[2].A2 = 1;Strip[3].A2 = 1;
```

The preview uses `1` for the Mode 1 condition and command, and `0` for the Mode 2 command.

</details>

<details>
<summary>Audio On-Off Images (Click to expand 🔽)</summary>

1. Select a **VoiceMeeter Toggle** pad. Under **Mode 1 Image**, click **Choose Image**.
2. Open **Animated → VoiceMeeter** and double-click the green microphone, music, speaker or headphone animation.
3. Open **Mode 2 Image → Choose Image** and pick its red partner. Swap the colors if Mode 1 means muted in your mixer.
4. For a still image, open **Static → VoiceMeeter**. The artwork changes how the state looks. Your check and key press fields control the mixer.

Plugin authors can follow the [image category example](https://github.com/oqyh/StreamPadHub/blob/main/VoiceMeeter/CUSTOM-PLUGINS.md#image-categories-from-github) to package their own artwork.

</details>

<details>
<summary>Main Config (Click to expand 🔽)</summary>

| Property | Description | Values | Required |
| --- | --- | --- | --- |
| `Mode 1 Check` | Shows ON when both routes are enabled | `Strip[3].A2 = 1;Strip[4].A2 = 1;` | Yes |
| `Mode 1 Key Press` | Enables both routes | `Strip[3].A2 = 1;Strip[4].A2 = 1;` | Yes |
| `Mode 2 Key Press` | Disables both routes | `Strip[3].A2 = 0;Strip[4].A2 = 0;` | Yes |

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

The Plugin Developer License lets you reuse the listed SDK files, starter code, sample manifests, guide snippets and build templates. The Software License covers official GoldKingZ plugin code and original artwork. Independent plugins keep their own licenses.

---

## 🛠️ For developers

Open [src/plugin.c](src/plugin.c) to see how `SP_PLUGIN_ALL(voiceMeeter)` handles pad presses, validation and mixer connection cleanup. Follow the `toggle` and `gain` IDs from [plugin.json](plugin.json) into the handler. The [SDK header](SDK/StreamPadKit.h) ships with this project.

---

## 📜 Changelog

<details>
<summary>📋 View Version History (Click to expand 🔽)</summary>

### [1.0.12]

- Matched the green and red of the four studio pairs to the built-in Audio category in both Static and Animated.

### [1.0.11]

- Added 14 static and 14 animated icons through the SDK image category. The studio microphone, music, speaker and headphone pairs sit alongside Mixer, Toggle, Gain, Level meter, Balance and Routing.
- The original microphone, music and speaker pairs are available in the built-in Audio category of the updated Stream Pad app. Existing pad assignments stay intact.

### [1.0.10]

- Clarified which SDK files you can reuse and how the software license covers official GoldKingZ plugins. Plugin controls and saved settings are unchanged.

### [1.0.9]

- Copy now gives you the command without the mixer label in Toggle and Gain.
- **Multiple parameters** shows a two-input example. Mode 1 enables A2 on both inputs.
- The updated Stream Pad editor ends each Toggle command with a semicolon. Older editors still accept these commands.

### [1.0.8]

- Moved instructions below the Toggle and Gain animations. Examples now have a separate copy row.
- Added step titles, instructions and field labels in English, Arabic, Russian and Simplified Chinese. Use the updated Stream Pad build to display them.

### [1.0.7]

- VoiceMeeter Toggle and Gain now use the StreamPadKit SDK. Existing pads keep their action IDs and settings.

### [1.0.6]

- Added a matching speaker and slider icon for VoiceMeeter Gain in Plugins and the Static image library.
- New Gain pads use the icon automatically on supported builds. Existing pad images stay unchanged.

### [1.0.5]

- Added VoiceMeeter Gain with a vertical or horizontal dB slider on desktop, Virtual pad and phone. Tap the same pad or tap outside to dismiss it. Use a Stream Pad build with slider support.
- Added an animated guide that shows where to read a fader's API line.
- Both Help guides now accept multiple strips separated by semicolons. Existing Toggle pads keep their settings.

### [1.0.4]

- Added an offline Help guide that points from the hovered button to the API line in VoiceMeeter.
- Enter a switch name or the full API line to preview and fill all three fields. Select Apply settings to save.
- Kept the same action, existing pad settings, defaults and eight library icons.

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

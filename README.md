<hr>

<h2 align="center">.:[ Community | Support ]:.</h2>

<p align="center">
  <a href="https://discord.com/invite/U7AuQhu"><img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&amp;logo=discord&amp;logoColor=white" alt="Discord"></a>
  <a href="https://steamcommunity.com/id/oQYh"><img src="https://img.shields.io/badge/Steam-1B2838?style=for-the-badge&amp;logo=steam&amp;logoColor=white" alt="Steam"></a>
  <a href="https://ko-fi.com/goldkingz"><img src="https://img.shields.io/badge/Ko--fi-FF5E5B?style=for-the-badge&amp;logo=kofi&amp;logoColor=white" alt="Support GoldKingZ on Ko-fi"></a>
</p>

---

# [Stream Pad] StreamPadHub

### Browse, Install And Update Plugins For Stream Pad

<details>
<summary>🖼️ Plugin Hub Previews (Click to expand 🔽)</summary>

#### Explore Plugins

![The Plugin Hub showing the VoiceMeeter listing](Previews/Explore.png)

#### Plugin Details

![VoiceMeeter actions, requirements and artwork](Previews/VoiceMeeter.png)

#### VoiceMeeter · Audio On-Off

| Audio On-Off | 🟢 On | 🔴 Off |
| --- | :---: | :---: |
| **Microphone** | <img src="VoiceMeeter/assets/active.gif" width="100" alt="Microphone on"> | <img src="VoiceMeeter/assets/muted.gif" width="100" alt="Microphone off"> |
| **Music** | <img src="VoiceMeeter/assets/music-on.gif" width="100" alt="Music on"> | <img src="VoiceMeeter/assets/music-off.gif" width="100" alt="Music off"> |
| **Speaker** | <img src="VoiceMeeter/assets/speaker-on.gif" width="100" alt="Speaker on"> | <img src="VoiceMeeter/assets/speaker-off.gif" width="100" alt="Speaker off"> |

</details>

---

## 📦 Dependencies

- [Stream Pad](https://github.com/oqyh/StreamPad/releases/latest) for Windows x64
- Internet access to browse and download plugins
- [VoiceMeeter](https://vb-audio.com/Voicemeeter/) for the [VoiceMeeter plugin](VoiceMeeter/) only

---

## 📥 Installation

### Plugin Installation

1. Open **Stream Pad → Plugins → Plugin Hub**.
2. Search by plugin, action, author or tag. Select **Details** to review the source, requirements and images.
3. Choose **Install**. Drag an action from the plugin's category onto your board.
4. Open **Updates** and choose **Refresh** to check for newer versions. Restart only if the plugin asks you to.

> [!WARNING]
> Native plugins run with your Windows account's permissions. Install only plugins you trust. Choose **Report an issue** on a listing to report a problem.

---

## ⚙️ Configuration

> [!IMPORTANT]
> **Installed Plugins**  
> `%LOCALAPPDATA%\StreamPad\Plugins`  
> **Plugin Backups**  
> `%LOCALAPPDATA%\StreamPad\PluginBackups`  
> **Catalog Source**  
> Each plugin has its own folder on `main`. GitHub Actions builds the `catalog` branch. The app reads the generated [index](https://raw.githubusercontent.com/oqyh/StreamPadHub/catalog/index.json).

## 🛠️ `plugin.json`

<details>
<summary>Main Config (Click to expand 🔽)</summary>

| Property | Description | Values | Required |
| --- | --- | --- | --- |
| `abi` | Stream Pad plugin interface version | `1` | Yes |
| `id` | Stable plugin identifier | Unique lowercase ID, e.g. `gkz.voicemeeter` | Yes |
| `name`, `author` | Plugin name and author shown to users | Text | Yes |
| `version` | Increases with each release | `1.0.2` | Yes |
| `actions` | Pad actions and editor fields | Array of actions with stable IDs | Yes |
| `restartOnInstall`, `restartOnUpdate` | Requests a restart after the selected change | `true` or `false` | Optional |
| `packageFiles` | Extra files installed beside the DLL | Flat filenames including artwork and license notices | If shipping files |

</details>

<details>
<summary>Images Config (Click to expand 🔽)</summary>

| Property | Description | Values | Required |
| --- | --- | --- | --- |
| `categoryImage` | Icon beside the plugin category | `mixer.png` | Optional |
| `actions[].image` | Icon beside an individual action | `toggle.png` | Optional |
| `imageCategories` | Adds reusable art to the user's image library | Named groups of images | Optional |

</details>

List installed images in `packageFiles`. GIFs appear under **Animated**. Still images appear under **Static**.

See [How VoiceMeeter ships an image category](VoiceMeeter/CUSTOM-PLUGINS.md#image-categories-from-github) for the GitHub folder, manifest, gallery and installation steps. Choose **Animated → VoiceMeeter** to find the six Audio On-Off GIFs.

## 🛠️ `hub.json`

<details>
<summary>Plugin Listing Config (Click to expand 🔽)</summary>

| Property | Description | Values | Required |
| --- | --- | --- | --- |
| `category` | Groups plugins in the Hub | `Audio` | Optional |
| `description` | Explains what the plugin does and needs | Text, defaults to the manifest description | Optional |
| `tags` | Helps people find the plugin | Array of search terms | Optional |
| `logo` | Image on the listing | Filename in `assets` | Optional |
| `images` | Gallery in the Details view | Up to 8 PNG, JPEG, GIF or WebP files | Optional |

</details>

## 📁 Plugin Folders

<details>
<summary>Available Plugins (Click to expand 🔽)</summary>

| Plugin | Version | Category | Actions | Requirements |
| --- | --- | --- | --- | --- |
| [VoiceMeeter](VoiceMeeter/) | `1.0.2` | Audio | VoiceMeeter Toggle | A running VoiceMeeter mixer |

Removing a plugin folder removes its category. Existing pads retain their values. Reinstall the matching plugin to use those pads again.

</details>

<details>
<summary>Create Your Own Plugin (Click to expand 🔽)</summary>

1. Read the [developer terms](PLUGIN-LICENSE.md) and [custom plugin guide](VoiceMeeter/CUSTOM-PLUGINS.md). Use the [starter](VoiceMeeter/Example/) and [SDK](VoiceMeeter/SDK/StreamPad.h) for your own plugin.
2. Choose a unique ID. Add your own source, artwork, license and instructions.
3. Run `build.bat` in your project. Test the result locally before [submitting it](CONTRIBUTING.md).

See the [catalog publishing guide](PUBLISHING.md) for the folder structure, build command and update process.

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

### [VoiceMeeter 1.0.2]

- Added the Audio On-Off collection to the VoiceMeeter package, with three green and red pairs and a working image category example.

### [Initial catalog]

- Added plugin search, installation, updates and links to the plugin source.
- Added category icons, action icons and image packs.
- Added VoiceMeeter 1.0.1 with animated and static artwork.

</details>

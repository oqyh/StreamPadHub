# Publishing StreamPadHub

Open the **Plugins** tab in Stream Pad, choose **Plugin Hub**, and choose a plugin tile to see the author, actions, preview images and source. Install only native plugins you trust. The [VoiceMeeter example](VoiceMeeter/) includes source, a standalone Windows build, its own palette icons, and static and animated artwork for use inside the app.

## Add the five service plugins

Upload the contents of the **StreamPadHub** source folder to the repository root on **main**. Include **Shared**, **OBSStudio**, **Discord**, **YouTube**, **Twitch**, **Kick**, **VoiceMeeter**, **tools**, **layout.json**, the licenses, documentation and the existing workflow. Keep Shared alongside the six plugin folders. The catalog builder compiles six independent Windows DLLs. Shared has no plugin manifest and creates no extra listing.

Publish the matching Stream Pad build for touch panels, live status and press-and-release controls. The five plugins depend on the updated Shared runtime. Upload the publisher script in tools as well to keep the catalog descriptions compact. Windows Volume ships with the app. Never include credentials or local build folders in a commit. Run the offline API checks with **python3 tools/test_services.py** on Linux with GCC and the sanitizer runtimes. Run **python3 tools/publish.py dist** to build a local test catalog without uploading it.

If your repository already contains the previous KickBot project, rename that source folder to **Kick** when uploading this update. Keep only one copy. Both versions use the same internal ID so clients can upgrade in place.

## Organize the Plugin Hub

**For a layout-only update**, copy `layout.json` to the repository root and replace `tools/publish.py` in the `tools` folder on `main`. Keep the existing workflow. Build Stream Pad once with the two-tab interface. Future category edits only need a change to [layout.json](layout.json).

```json
{
  "categories": [
    {
      "name": "Audio",
      "icon": "volume",
      "plugins": ["gkz.voicemeeter"]
    }
  ],
  "allPlugins": ["gkz.voicemeeter"],
  "hiddenPlugins": []
}
```

| Setting | Effect after publication |
| --- | --- |
| `categories` | The order of the categories in the public sidebar. Empty categories stay hidden. |
| `name` and `icon` | The public label and the sidebar symbol. Change `Audio` to `Mixers` to rename the example group. |
| `plugins` | An ordered list of plugin IDs from `plugin.json`. Move an ID between groups to move the tile. Each ID belongs to at most one group. |
| `allPlugins` | An independent order for the first tiles in **All plugins**. Remaining tiles follow the category order. |
| `hiddenPlugins` | Omit these IDs from the published catalog and its packages. Existing installations remain available in **Local**. |

The publisher uses the category in `hub.json` for any plugin you leave out of the groups. To hide VoiceMeeter temporarily, set `"hiddenPlugins": ["gkz.voicemeeter"]`. If you delete a plugin folder, remove all references to its ID. The publisher rejects unknown IDs, duplicate entries and unrecognized settings.

Available symbols are `volume`, `folder`, `system`, `application`, `hotkey`, `virtual`, `media`, `website`, `extension`, `timer`, `text`, `settings`, `phone`, `audioLink`, `brightness` and `sleep`. The default is `folder`.

Push to `main`, wait for **Publish Plugin Hub** to succeed, then select **Refresh** in Stream Pad. The workflow generates `catalog/index.json`. Edit `layout.json` on `main` for future changes. In the app, only the **Local** tab supports category editing. Each user's local organization stays on their PC.

## Show release notes in Stream Pad

Add a section like this to the plugin folder's `README.md` on `main`. Put the newest release first.

```markdown
## Changelog

### [1.0.3]
- Moved the plugin artwork into the images folder.
- Kept existing pad assignments.
```

The **Changelog** button reads the file on demand and displays bullet points as plain text. With an update available, it initially shows changes since the installed version. **All versions** opens the full published history. Use a three-part version and keep the README under 256 KiB. If you include the README in `packageFiles`, ship edits to it with the next plugin version.

## Publish the first catalog

VoiceMeeter 1.0.6 includes `images/gain.png` for the Gain action and the Static image library. Release the matching Stream Pad build with gain slider support before publishing the plugin. Include the entire VoiceMeeter project, including `src/vm_gain.h`, the updated SDK header and both GIF guides in `images/`. The app version remains 1.0.0.

1. Create the public repository **oqyh/StreamPadHub**. The Windows app uses this exact owner and repository name.
2. Extract the starter and commit its contents directly to the root of the main branch. Include the hidden .github/workflows/publish.yml file. The root should show Shared, the six plugin folders, `tools/`, `layout.json` and `README.md`.
3. Enable GitHub Actions and allow the publish job to write repository contents. Keep Issues enabled for reports. Review the **Publish Plugin Hub** run in Actions.
4. Once it succeeds, verify the [generated index](https://raw.githubusercontent.com/oqyh/StreamPadHub/catalog/index.json). Choose **Refresh** in Stream Pad. An empty site or a missing catalog shows an unpublished message. Allow time for GitHub's cache to refresh.
5. To test the first install on Windows, open VoiceMeeter in the Hub, review its source, then install it. Start the VoiceMeeter application. Open Image to see the three still images in Static → VoiceMeeter and six GIFs in Animated → VoiceMeeter. See the [image category walkthrough](VoiceMeeter/CUSTOM-PLUGINS.md#image-categories-from-github).

Only edit main. Each publication replaces the generated catalog branch, including its history. Keep that branch exclusively for generated files. Protect main and review all contributions before merging. Building a native module and checking its digest cannot establish whether the author's code is safe to run.

## Add a plugin

Create a new top-level folder for your own plugin. The [starter guide](VoiceMeeter/CUSTOM-PLUGINS.md) explains how to use the SDK and the Studio controls example under the [developer license](PLUGIN-LICENSE.md). Write your own implementation and provide authorized artwork. The developer license covers the listed SDK and starter materials. The software license covers official GoldKingZ plugin implementations and branding. See [Contributing](CONTRIBUTING.md) for publication permissions.

Use letters, digits, hyphens and underscores for the folder name. The catalog builder discovers every top-level folder containing `plugin.json`.

| File | Purpose |
| --- | --- |
| plugin.json | ABI 1 manifest with a unique lowercase ID, name, author, three-part version, actions and optional artwork |
| hub.json | Optional listing with category, description, tags, logo and images. Set `includeSingleActions` to `true` to include individual actions in Hub details and searches. |
| src/plugin.c | Windows x64 C entry point. Include any additional source from here |
| SDK/StreamPad.h | Native API for the plugin |
| `images/` | All plugin icons, animation files and Hub gallery images |
| `SDK/Package.c` | Local build helper. Copy the complete SDK folder when using the starter |
| README.md | Instructions and requirements shown when the user opens the source |

The builder uses the manifest description when hub.json omits it. The logo defaults to categoryImage. The gallery supports up to eight PNG, JPEG, GIF or WebP files directly in `images/`. Preview-only images need no packageFiles entry. The categoryImage, every action image and reusable imageCategories files must be listed in packageFiles. File names must be unique ignoring case. Use paths such as `images/mixer.png` in both JSON files. The DLL, manifest, notices and non-image dependencies stay at the plugin root. Loose artwork and subfolders inside `images/` are rejected. See the [worked example](VoiceMeeter/CUSTOM-PLUGINS.md#image-categories-from-github). A package can contain up to 62 additional files, 32 MiB compressed and 64 MiB unpacked. Images may be up to 12 MiB each. The runtime DLL and manifest are included automatically.

The supplied builder compiles src/plugin.c with MinGW-w64 and checks for a Windows x64 StreamPadPlugin export. It does not execute contributed scripts, DLLs or EXEs. Adapt the reviewed builder in tools if a new project needs additional link libraries. Keep LICENSE.md and PLUGIN-LICENSE.md in the repository root for the published catalog. For individual plugins the builder also accepts README.md, LICENSE.md and PLUGIN-LICENSE.md directly from the plugin folder when named in packageFiles. Include required license or attribution files with the distribution.

## Updates

Keep plugin, action and field identifiers stable. Increase the version in plugin.json, for example from 1.0.2 to 1.0.3, and push the reviewed changes to main. Existing users will see the new version under Updates after a refresh. The app blocks downgrades. Set restartOnInstall or restartOnUpdate only when the module needs it. Stream Pad keeps the previous folder under %LOCALAPPDATA%\StreamPad\PluginBackups when updating.

Catalog images and ZIPs are named by SHA-256. Stream Pad verifies the downloaded ZIP against the index before installing it. A failed build leaves the previous catalog published. After a broken release, correct the source and publish a higher version.

A green **Up to date** check means the installed version, total byte size and SHA-256 of all declared files match the latest catalog. The app compares `plugin.json`, the DLL and each `packageFiles` entry in manifest order. Matching files alone cannot identify the original download source. With a legacy catalog, use **Verify** to compare a downloaded package without replacing the installed files.

## Local build on Windows

Double-click the root [build.bat](build.bat) to build all Windows x64 plugin packages locally. The launcher collects the finished packages in `StreamPadHub\release\<Project>\`. It replaces each successful package as a whole so removed images disappear on rebuild. A failed compilation leaves the last successful package in place. Review the summary before distributing files. The launcher leaves Stream Pad and the online catalog unchanged.

For unattended builds, run `build.bat --no-pause` in Command Prompt. Optionally select a compiler with `--msvc`, `--mingw` or `--zig`. Each top-level folder containing a `plugin.json` needs its own `build.bat`. Follow the SDK convention and write the package to `<Project>\release\<Project>\` with `plugin.json` and `StreamPadPlugin.dll` at its top level. The root build moves that folder into the shared output after the script succeeds. Running an individual build directly keeps its output local. A failed or missing script is reported in the summary, and the remaining projects still run. Exit codes are 0 for success, 1 for failed or missing builds and 2 for invalid options.

## Local build on Linux

Install Python 3.10 or later, gcc-mingw-w64-x86-64-posix and binutils-mingw-w64-x86-64. From the repository root run the following command.

    python3 tools/test_layout.py
    python3 tools/publish.py dist

The generated dist folder contains index.json, images and packages. Use a clean output directory when checking a release.

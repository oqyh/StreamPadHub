# Making a custom Stream Pad plugin

Use the [Plugin Developer License](PLUGIN-LICENSE.md) for the SDK, build templates, snippets and Studio controls starter. Keep the license with your source and package. Write your own plugin implementation and supply your own artwork. The starter needs no mixer.

## 1. Try the example

Run `build.bat --example`. Copy `release\StudioControls` into `%LOCALAPPDATA%\StreamPad\Plugins`. Choose **Plugins → Studio controls → Studio shortcut** and drag it onto a pad. The **On press** dropdown chooses between toggling Virtual pad and stopping audio. Holding the pad runs the other choice.

Compare [Example/plugin.json](Example/plugin.json) with [Example/plugin.c](Example/plugin.c). The manifest defines the category, action and editor controls. The C function handles what happens when the user presses the pad.

## 2. Create a new project

From this project's root, run the following once in Command Prompt. Use a new directory for your project.

```bat
mkdir ..\MyFirstPlugin
mkdir ..\MyFirstPlugin\src
mkdir ..\MyFirstPlugin\SDK
copy build.bat ..\MyFirstPlugin\
copy PLUGIN-LICENSE.md ..\MyFirstPlugin\
copy SDK\StreamPad.h ..\MyFirstPlugin\SDK\
copy Example\plugin.c ..\MyFirstPlugin\src\
copy Example\plugin.json ..\MyFirstPlugin\
```

In your new `build.bat` change `set "folder=VoiceMeeter"` to `set "folder=MyFirstPlugin"`. The normal build uses `src\plugin.c` and `plugin.json`. Use `build.bat` without `--example` in this new directory. The example flag is only for repositories with the optional Example directory.

## 3. Make it yours

Replace the new project's `plugin.json` with this working manifest. It keeps the action and field names used by the copied C code.

```json
{
  "abi": 1,
  "packageFiles": ["PLUGIN-LICENSE.md"],
  "id": "myname.firstplugin",
  "name": "My controls",
  "author": "Your name",
  "version": "1.0.0",
  "description": "A shortcut for the virtual pad or audio.",
  "restartOnInstall": false,
  "restartOnUpdate": false,
  "actions": [
    {
      "id": "control",
      "name": "My shortcut",
      "icon": "virtual",
      "fields": [
        {
          "type": "select",
          "key": "tap",
          "label": "On press",
          "choices": ["Toggle virtual pad", "Stop audio"],
          "default": "Toggle virtual pad"
        }
      ]
    }
  ]
}
```

Run `build.bat` and install `release\MyFirstPlugin`. Both plugins can coexist because they use different IDs. Each plugin has one category and can list several actions. Keep the DLL name `StreamPadPlugin.dll` and export `StreamPadPlugin` exactly as declared in [the SDK](SDK/StreamPad.h).

Use a unique lowercase plugin ID, such as `myname.firstplugin`. Keep IDs and keys within 64 ASCII characters using letters, digits, hyphens, dots or underscores. Avoid leading dots and consecutive dots. Keep the plugin ID, action IDs and field keys stable after publication.

## 4. Handle events

Check `e->abi` and `e->size` before reading other fields. Check `e->action` for action events. Use `e->value(e->context, "tap")` to read the current setting. Values are UTF-8 strings. The editor also supports text, multiline, number and checkbox fields.

| Callback | Expected behavior |
| --- | --- |
| `SP_LOAD` | Initialize any lightweight state on first use. |
| `SP_VALIDATE` | Validate settings without performing the action. |
| `SP_PRESS` and `SP_HOLD` | Perform the chosen action. Use `e->remote` if a function must be restricted to the desktop. |
| `SP_STATE` | Report 1 for ON, 0 for OFF or -1 for unknown when your action declares `"toggle": true`. Keep this read-only. |
| `SP_IDLE` and `SP_UNLOAD` | Stop workers, close handles, unsubscribe callbacks and release memory. Unload may occur without a preceding idle event. |

Return zero on success. On error, write a short message into `e->message` and return a nonzero result. Never retain borrowed strings or callbacks after returning. Keep calls short, since other device actions share the same worker.

During press or hold, `e->post` can queue allowed host actions. The example sends `{"op":"toggleVirtual"}` and `{"op":"stop"}`. A successful post means the request entered the queue. The host still validates the operation. Other useful requests include `{"op":"play","slot":0}` and `{"op":"volume","slot":0,"level":65}`.

For a two-state control, see [VoiceMeeter's entry point](src/plugin.c). The host manages hotkeys, ON/OFF artwork and profile storage. Set `"holdHotkey": false` when holding and tapping do the same thing. The host then hides the redundant long-press choice for new shortcuts.

## 5. Update and share

- Raise `version` with each release. If you rename a field, use a declaration like `{"key":"level","previousKeys":["gain"],"label":"Level","type":"number","default":"50"}`. Existing matching values transfer and new keys receive defaults.
- Live install and update are the default. Set `restartOnInstall` or `restartOnUpdate` to true only if needed. Stream Pad offers the user a restart choice.
- The starter builds the manifest and one DLL. If you add runtime dependencies, copy them into the same release folder and list the filenames under `packageFiles`. For example, use `"packageFiles": ["PLUGIN-LICENSE.md", "presets.json"]`. The host stages a private runtime copy. Keep mutable data outside that copy.
- Test new installs, settings, tap, hold, invalid values, export and import. Remove the plugin folder and verify the pad stays in place with a missing-plugin warning. Reinstall it and verify that the saved values return.
- Distribute the complete release folder. Avoid secrets in settings, since a saved profile can contain both settings and plugin files.

## Artwork and Plugin Hub

See the root plugin.json for a working example. Put artwork in assets and declare each installed filename in packageFiles. Include it beside the DLL in the release folder. Change the copy list in both build scripts if you rename an asset. Use categoryImage for the plugin heading and image on each action for its palette icon. Keep icon as a fallback. Use imageCategories with a name and an images array of file and name pairs to offer reusable pad art. PNG, JPEG, WebP and GIF are supported. GIFs go into Animated. Other images go into Static. Users can rename or delete imported artwork.

Submit your independent project in its own top-level folder of StreamPadHub. State your license and permission to publish it. Edit hub.json for the storefront logo, screenshots, tags and description. Gallery files can stay in assets without being installed. Increment the three-part version in plugin.json for every release. Review the source before merging. The Hub compiles src/plugin.c and publishes the declared files automatically.

## Image categories from GitHub

VoiceMeeter demonstrates how an author can ship a category with a plugin. The six Audio On-Off GIFs live in [assets](assets/). They travel with the verified plugin ZIP and stay available offline. Stream Pad reads `imageCategories` when the image library opens. Users do not have to import individual files.

| Audio On-Off | 🟢 On | 🔴 Off |
| --- | :---: | :---: |
| **Microphone** | <img src="assets/active.gif" width="100" alt="Microphone on"> | <img src="assets/muted.gif" width="100" alt="Microphone off"> |
| **Music** | <img src="assets/music-on.gif" width="100" alt="Music on"> | <img src="assets/music-off.gif" width="100" alt="Music off"> |
| **Speaker** | <img src="assets/speaker-on.gif" width="100" alt="Speaker on"> | <img src="assets/speaker-off.gif" width="100" alt="Speaker off"> |

### 1. Package the images

This excerpt comes from the [VoiceMeeter manifest](plugin.json). Use your own category name, images and filenames for a new plugin. The code example is covered by the [developer terms](PLUGIN-LICENSE.md). The original GIFs are reserved for use within Stream Pad.

```json
{
  "categoryImage": "mixer.png",
  "packageFiles": [
    "mixer.png",
    "toggle.png",
    "active.gif",
    "muted.gif",
    "music-on.gif",
    "music-off.gif",
    "speaker-on.gif",
    "speaker-off.gif",
    "LICENSE.md",
    "PLUGIN-LICENSE.md",
    "README.md"
  ],
  "imageCategories": [
    {
      "name": "VoiceMeeter",
      "images": [
        {
          "file": "mixer.png",
          "name": "Mixer"
        },
        {
          "file": "toggle.png",
          "name": "Toggle"
        },
        {
          "file": "active.gif",
          "name": "Microphone on"
        },
        {
          "file": "muted.gif",
          "name": "Microphone muted"
        },
        {
          "file": "music-on.gif",
          "name": "Music on"
        },
        {
          "file": "music-off.gif",
          "name": "Music off"
        },
        {
          "file": "speaker-on.gif",
          "name": "Speaker on"
        },
        {
          "file": "speaker-off.gif",
          "name": "Speaker off"
        }
      ]
    }
  ]
}
```

- Put image files directly in `assets/`. In the manifest use only the filename. Include each installed file once in `packageFiles`. Include your notices with the package.
- `categoryImage` labels the plugin in the action library. `actions[].image` labels one action. `imageCategories` creates groups inside the image picker. Each group has a `name` and a list of `file` and `name` pairs.
- The same group name can populate both tabs. The two PNGs appear in **Static → VoiceMeeter**. The six GIFs appear in **Animated → VoiceMeeter**. Keep the group name stable so updates can find user-renamed groups.

### 2. Preview the listing

See [hub.json](hub.json). The `images` array supplies the Hub gallery. The `logo` field supplies the card icon. Listing a file in the gallery alone does not install it.

```json
{
  "logo": "mixer.png",
  "images": [
    "active.gif",
    "muted.gif",
    "music-on.gif",
    "music-off.gif",
    "speaker-on.gif",
    "speaker-off.gif"
  ]
}
```

### 3. Test and publish

1. Keep the copy lists in `build.bat` and `build.sh` in sync with the manifest. Build your own plugin locally, check the output files and install the complete folder in `%LOCALAPPDATA%\StreamPad\Plugins`.
2. In the Hub repository each plugin has its own folder on `main`. The [catalog builder](https://github.com/oqyh/StreamPadHub/blob/main/tools/publish.py) reads the manifest, builds the DLL, adds the declared files to a ZIP and publishes a checksum and gallery on the `catalog` branch through GitHub Actions.
3. In Stream Pad, select **Plugin Hub → Refresh → Install** or **Update**. The app downloads and verifies the ZIP. The first time you open the image library, it imports the pictures into local storage. Reopening the picker skips the same plugin version.
4. To release more images, add their files, update the manifest, preview and local build lists, then increase the plugin version. Keep plugin and action IDs stable. Users can install the update without replacing their pads.

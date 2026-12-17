# Making a custom Stream Pad plugin

Use the [Plugin Developer License](PLUGIN-LICENSE.md) for the SDK, build templates, snippets and Studio controls starter. Keep the license with your source and package. Write your own plugin implementation and supply your own artwork. The starter needs no mixer.

> [!IMPORTANT]
> Keep `StreamPadPlugin.dll` and `plugin.json` in the plugin root. Put every icon and animation directly in `images/`. [See the JSON example](#image-categories-from-github) to choose where each image appears in Stream Pad.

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
xcopy "SDK" "..\MyFirstPlugin\SDK" /E /I /Y
mkdir ..\MyFirstPlugin\images
copy Example\plugin.c ..\MyFirstPlugin\src\
copy Example\plugin.json ..\MyFirstPlugin\
```

Copy the entire `SDK` directory. The build uses `Package.c`, `PackagePaths.h` and the bundled cJSON sources to read the manifest. The helper stays in the temporary build directory.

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

### Add information below the command result

When a user selects a plugin pad, the plugin name, version, author and GitHub button stay below the command result. Presses, hotkey messages and errors update only the result.

Set `github` in `plugin.json` to the HTTPS address of your project on GitHub. Stream Pad can also use a known Hub folder if you omit this field. Add an optional `footer` for information shared by every pad. Put another `footer` inside an action to add a tip for just that action.

The [Studio controls example](Example/plugin.json) uses these top-level fields.

```json
{
  "github": "https://github.com/oqyh/StreamPadHub/tree/main/VoiceMeeter/Example",
  "footer": [
    {"label": "Platform", "value": "Windows x64"},
    {"label": "Plugin guide", "url": "https://github.com/oqyh/StreamPadHub/blob/main/VoiceMeeter/CUSTOM-PLUGINS.md"}
  ]
}
```

Inside the existing action object, add `"footer": "Hold the pad to run the other action."`

Both locations accept a plain string, a labeled value, a link or an array mixing all three. Stream Pad displays the shared entries first, followed by the selected action’s entries. Text is literal, including line breaks written as `\n`. HTML and scripts do not run. Use HTTPS links without embedded credentials. They open in the default browser only when clicked. Long notes scroll within the board. Omit `footer` to keep just the standard details.

### Custom images and touch controls

The complete source includes `StreamPad/SDK/TOUCH.md` with the SDK 1.2.0 image format, live display functions and touch panel assignments. The existing ON, OFF and optional unavailable format still works.

### Add a Help button

Add an optional `help` object inside an action in `plugin.json`. The editor places **Help** in the **Edit pad** header. Use `title` and `text` for a text guide. To show an image, include the exact `images/...` path in the plugin's `packageFiles` and set `help.image` to it. Leave the guide out of `imageCategories` to keep it separate from pad icons.

The VoiceMeeter action uses this pattern.

```json
{
  "help": {
    "title": "Find a VoiceMeeter API value",
    "image": "images/api-guide.gif",
    "text": "Hover over a switch and read the API line at the top.",
    "parameter": {"sample": "Strip[2].A2", "roots": ["Strip", "Bus"]},
    "example": {
      "check": "{parameter} = 1",
      "on": "{parameter} = 1",
      "off": "{parameter} = 0"
    }
  }
}
```

Both `parameter` and `example` are optional. For fixed examples, map editable text field keys to strings in `example`. For an indexed switch, add `parameter` and use `{parameter}` where the name belongs. The input accepts a single indexed name or an API line with a state of 0 or 1. `roots` lists the allowed prefixes. Only declared text and multiline fields are filled. The user must choose **Apply settings** to save. Validate the values again in the plugin.

#### Translated steps and Copy

Use `help.translations` for `ar`, `ru` and `zh-Hans`. A translation can override `title`, `text` and individual `fieldLabels` keyed by the same field names as `example`. Missing entries fall back to the default strings. Use plain text and a newline (`\n`) between instructions.

For a walkthrough add 2–16 entries to `help.steps` and declare each GIF in `packageFiles`. Keep the controls and cursor in the GIF. Put the instructions in `note` and the exact value to copy in `copy` (up to 1,024 characters). Stream Pad displays the value and button on separate lines. For a step without a sample, omit `copy`. Here is one entry from a two-step guide.

```json
{
  "image": "images/step-1.gif",
  "title": "Find the switch",
  "note": "Hover over A2.\nRead the API line.",
  "copy": "Strip[2].A2",
  "translations": {
    "ar": {"title": "تحديد زر التبديل", "note": "مرّر المؤشر فوق A2.\nاقرأ سطر API."},
    "ru": {"title": "Найдите переключатель", "note": "Наведите курсор на A2.\nПрочитайте строку API."},
    "zh-Hans": {"title": "找到开关", "note": "将鼠标悬停在 A2 上。\n查看 API 行。"}
  }
}
```

A language change keeps the current step and the user's input. The example commands and copy values always keep their original characters and order. The updated editor reads this metadata directly from the manifest. The plugin ABI stays at 1. Keep `help.image` and `help.text` as a fallback for earlier hosts.

Set `"multiple": true` inside `help.parameter` to accept semicolon-separated entries. The editor expands each `{parameter}` separately and joins the results. Set `"trailingSemicolon": true` in `help.parameter` to end each generated command with one semicolon, including the last. Omit it for plain name lists. Add `"gain": true` for indexed `.Gain` names and optional decimal readouts. For example, `Strip[2].Gain = 0.00;` fills `Strip[2].Gain`. The readout is discarded.

### Add a gain slider

Use a Stream Pad build with gain support. Declare the following properties on an action in `plugin.json` and add any target fields your plugin needs.

```json
{
  "dbFader": true,
  "holdHotkey": false,
  "fields": [
    {"key":"orientation","label":"Slider direction","type":"select","choices":["Vertical","Horizontal"],"default":"Vertical"}
  ]
}
```

The editor, Virtual pad and paired phones use the same slider. Only the slider direction needs to travel with the pad layout. The plugin reads its target settings on the host. Check the event type before using `e->state`.

- On `SP_DB_READ`, return the current level in `e->state` as signed hundredths of a dB, for example `-625` for −6.25 dB. Never write to the mixer on open.
- On `SP_DB_WRITE`, apply the requested `e->state` in the range `-6000` through `1200`. The UI may combine intermediate changes during a drag. Treat each value as an absolute level.
- Validate every target before writing. Return zero on success. On error, return a nonzero result and set `e->message`. These events extend ABI 1 without changing the event structure.

## 4. Handle events

The [shortcut starter](Example/plugin.c) uses [StreamPadKit](SDK/StreamPadKit.h). `SP_PLUGIN_ALL(shortcut)` checks ABI compatibility and sends a borrowed pad object to your handler. Use `sp_field(pad, "tap")` for the setting, `sp_held(pad)` for a hold and `sp_post` to queue an allowed command. The [VoiceMeeter handler](src/plugin.c) uses the same entry point to check settings and read the mixer. The [gain example](src/vm_gain.h) uses `sp_gain_input` and `sp_set_gain` to handle slider changes.

### Underlying ABI 1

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
- Keep runtime dependencies in the project root and list them in `packageFiles`. The build copies them automatically. Put artwork in `images/` and use the [image guide](#image-categories-from-github) below. For example, use `"packageFiles": ["PLUGIN-LICENSE.md", "presets.json"]`. The host stages a private runtime copy. Keep mutable data outside that copy.
- Test new installs, settings, tap, hold, invalid values, export and import. Remove the plugin folder and verify the pad stays in place with a missing-plugin warning. Reinstall it and verify that the saved values return.
- Distribute the complete release folder. Avoid secrets in settings, since a saved profile can contain both settings and plugin files.

## Image categories from GitHub

### 1. Put all artwork in one folder

Keep your original files in the project. Run `build.bat` to generate a fresh release. For VoiceMeeter, the output folder is `release\VoiceMeeter`. Install the entire folder, preserving the `images` directory.

| Path under the plugin folder | Purpose |
| --- | --- |
| `StreamPadPlugin.dll` | Windows x64 plugin, generated by the compiler |
| `plugin.json` | Installed manifest with actions, dependencies and image placement |
| `images/mixer.png`, `images/toggle.png` and `images/gain.png` | Heading and action icons |
| `images/*.gif` | Fourteen pad animations and the two Help guides with their steps |
| `README.md`, `LICENSE.md` and `PLUGIN-LICENSE.md` | Setup instructions and required notices |

Keep `hub.json` in the source project. It controls the Hub listing. The compiler and packaging helper stay out of the installed folder.

### 2. Choose where images appear

In [plugin.json](plugin.json), list each installed image once in `packageFiles`. Reference the exact same path wherever you want that image to appear. Use forward slashes and match the case of each filename. This excerpt shows the placement fields for three icons and a pair of animations. Keep your existing action IDs, settings and other manifest fields.

```json
{
  "packageFiles": [
    "images/mixer.png", "images/toggle.png", "images/gain.png",
    "images/mixer.gif", "images/toggle.gif",
    "README.md", "LICENSE.md", "PLUGIN-LICENSE.md"
  ],
  "categoryImage": "images/mixer.png",
  "actions": [
    {
      "id": "toggle",
      "name": "VoiceMeeter Toggle",
      "icon": "sliders",
      "image": "images/toggle.png"
    },
    {
      "id": "gain",
      "name": "VoiceMeeter Gain",
      "icon": "volume",
      "image": "images/gain.png",
      "useImageOnPad": true
    }
  ],
  "imageCategories": [
    {
      "name": "VoiceMeeter",
      "images": [
        {"file": "images/mixer.png", "name": "Mixer"},
        {"file": "images/toggle.png", "name": "Toggle"},
        {"file": "images/gain.png", "name": "Gain"},
        {"file": "images/mixer.gif", "name": "Mixer"},
        {"file": "images/toggle.gif", "name": "Toggle"}
      ]
    }
  ]
}
```

| JSON field | Where the user sees it |
| --- | --- |
| `categoryImage` | The plugin heading in **Plugins** |
| `actions[].image` | One action in the list. `icon` supplies a fallback |
| `actions[].useImageOnPad` | Set to `true` to copy the action image onto new non-toggle pads. Existing pads keep their artwork. |
| `imageCategories[].name` | Category name in **Choose Image** |
| `imageCategories[].images[]` | Pickable images with display names. GIFs appear in **Animated** and still images in **Static** |

For example, to add a **Live** animation, save your own `images/live.gif`, append `"images/live.gif"` to `packageFiles`, then append `{"file":"images/live.gif","name":"Live"}` to the chosen group's `images` array. To create another category, add a new group to `imageCategories`. Keep the artwork in the same folder. Rebuild without editing any copy commands.

Use PNG, JPEG, WebP or GIF up to 12 MiB each. Keep names unique ignoring case. Use only letters A–Z, digits, spaces, underscores, periods and hyphens in filenames. Only one directory level is supported. The build rejects loose artwork, deeper paths, missing files and references absent from `packageFiles`. Unlisted artwork stays out of the release.

The complete [VoiceMeeter example](images/) supplies fourteen matching static and animated designs including these four pairs. Use your own artwork when starting an independent plugin.

| VoiceMeeter | On | Off |
| --- | :---: | :---: |
| Microphone | <img src="images/studio-mic-on.gif" width="100" alt="Microphone on"> | <img src="images/studio-mic-off.gif" width="100" alt="Microphone muted"> |
| Music | <img src="images/studio-music-on.gif" width="100" alt="Music on"> | <img src="images/studio-music-off.gif" width="100" alt="Music off"> |
| Speaker | <img src="images/studio-speaker-on.gif" width="100" alt="Speaker on"> | <img src="images/studio-speaker-off.gif" width="100" alt="Speaker off"> |
| Audio | <img src="images/studio-audio-on.gif" width="100" alt="Audio on"> | <img src="images/studio-audio-off.gif" width="100" alt="Audio off"> |

### 3. Set up the Hub preview

The [hub.json](hub.json) listing uses the same paths. Add a logo and up to eight gallery images. A preview used only in this file stays in the gallery. Add it to `plugin.json` if users should receive it too.

```json
{
  "logo": "images/mixer.png",
  "images": [
    "images/mixer.gif", "images/toggle.gif",
    "images/gain.gif", "images/level-meter.gif",
    "images/balance.gif", "images/routing.gif"
  ]
}
```

### 4. Test and release

1. Run `build.bat`. Check the release folder against `packageFiles`. The build replaces this folder on success, so keep your sources and original images in the project directory.
2. Install the folder under `%LOCALAPPDATA%\StreamPad\Plugins`. Check the icons in **Plugins**, then check **Choose Image → Static** and **Animated**. Save and reload a profile containing a plugin pad.
3. Keep plugin IDs, action IDs and category names stable. Increase the three-part version for every release, including artwork updates. The picker imports new assets the first time it opens for that version and respects previously renamed groups.
4. Submit the project in its own top-level folder under [StreamPadHub](https://github.com/oqyh/StreamPadHub). Include your source, licenses and permission to publish. The [catalog builder](https://github.com/oqyh/StreamPadHub/blob/main/tools/publish.py) compiles reviewed code and packages the declared paths on the `catalog` branch. Test the **Plugin Hub → Refresh → Install** or **Update** flow.

## Attribution

Copyright © 2026 GoldKingZ. The Stream Pad SDK headers, starter code and packaging helpers use the GoldKingZ Plugin Developer License. Preserve this notice and the included license in derived projects.

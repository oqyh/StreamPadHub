# VoiceMeeter for Stream Pad

**Version 1.0.6 · Windows x64 · Stream Pad plugin ABI 1 · GoldKingZ**

Adjust gain or switch between two VoiceMeeter mixer configurations from a Stream Pad button or hotkey. The pad reads the current mixer state so it can show the correct ON or OFF image.

This is a standalone plugin project. You can move the entire folder to its own repository. The SDK header, source, example and build scripts are included. You only need the mixer and Stream Pad to use the plugin.

## Install from Plugin Hub

Choose **Plugins → Plugin Hub → VoiceMeeter**. Review the source and choose **Install**, or **Update** if an earlier version is installed. Version 1.0.6 ships three static icons and the six original Audio On-Off GIFs. Open **Choose Image → Animated → VoiceMeeter** to assign them. Existing Toggle pads keep their settings. The plugin requires VoiceMeeter on this PC.

## Install the ready-made plugin

In **Plugins → Plugin Hub**, select **Import local plugin**. Choose a compiled ZIP or `release\VoiceMeeter\plugin.json`. If the installed copy differs, you can install alongside it, replace with a backup, or cancel. To install by hand, follow the steps below.

1. Extract the plugin package. If the ZIP contains the DLL directly, extract it into a folder named `VoiceMeeter`. In Stream Pad, go to **Action library → Plugins → Plugin Hub → Open Plugins folder**.
2. Copy the **VoiceMeeter** folder there. The final folder `%LOCALAPPDATA%\StreamPad\Plugins\VoiceMeeter` should directly contain `StreamPadPlugin.dll` and `plugin.json` alongside the README, both license files and an `images` folder containing three PNGs, six animated icons and two complete guides and twelve individual step GIFs. Avoid an extra nested folder.
3. Start VoiceMeeter. In Stream Pad, open **Plugins → VoiceMeeter** and drag **VoiceMeeter Gain** or **VoiceMeeter Toggle** onto an empty pad.
4. Choose the mixer assignments below, select **Apply settings** and press the pad.

Use a Stream Pad build that supports the gain slider. For manual updates replace the complete old plugin folder so no loose artwork remains. Keep a single installation of `gkz.voicemeeter`. Stream Pad watches the folder and loads changes live. Removing that folder hides the category and leaves existing pads and settings in place.

## Configure your mixer

Open **Help** in the **Edit pad** header. Enter API names or complete lines, select **Fill fields** and review the result before choosing **Apply settings**.

- **[Gain](images/gain-guide.gif)** accepts `Strip[2].Gain = 0.00;` or multiple names such as `Strip[2].Gain;Strip[3].Gain`. Choose Vertical or Horizontal. The slider reads the first level when opened. Moving it sets all linked targets to the same level.
- **[Toggle](images/api-guide.gif)** accepts one switch or multiple switches separated by semicolons. The defaults below control two strips.

| Field | Default value | What it does |
| --- | --- | --- |
| Mode 1 Check | `Strip[3].A2 = 1;Strip[4].A2 = 1;` | Reports ON when both strips route to A2. A mixed state reports OFF. |
| Mode 1 Key Press | `Strip[3].A2 = 1;Strip[4].A2 = 1;` | Enables the two routes when the check reports OFF. |
| Mode 2 Key Press | `Strip[3].A2 = 0;Strip[4].A2 = 0;` | Disables the two routes when the check reports ON. |

Choose strips and buses that exist in your mixer. For a single mute button, set the check and Mode 1 to `Strip[0].Mute = 1` and Mode 2 to `Strip[0].Mute = 0`. Only numeric Strip or Bus assignments are accepted. Separate multiple assignments with a semicolon.

Under **Edit pad → Hotkeys**, assign **Toggle**, **ON · Mode 1** or **OFF · Mode 2**. Explicit ON and OFF shortcuts leave the mixer alone when it already matches the requested state. When a mixer read fails the plugin reports an unknown state and skips the write.

## Build from source

Double-click [build.bat](build.bat). The default build writes the DLL, manifest and artwork to `release\VoiceMeeter`. The DLL and `plugin.json` stay at the top level. The nine icons and both offline API guides go in `release\VoiceMeeter\images`. The build replaces the generated folder only after packaging succeeds. It leaves Stream Pad and the installed plugin untouched.

> [!TIP]
> Put new artwork in [images/](images/), declare its relative path in `packageFiles` and assign it through `categoryImage`, `actions[].image`, `actions[].help.image` or `imageCategories`. See the [JSON walkthrough](CUSTOM-PLUGINS.md#image-categories-from-github). Both build scripts read the same manifest.

Use an installed Visual Studio C++ x64 toolchain with a Windows SDK, MinGW-w64 x64 or Zig. The script tries them in that order and can reuse a locally cached Zig 0.15.2 compiler. It runs in Command Prompt without PowerShell, downloading a compiler or changing Windows settings.

| Command | Result |
| --- | --- |
| `build.bat` | Build VoiceMeeter with the first available compiler |
| `build.bat --msvc` | Use Visual C++ x64 |
| `build.bat --mingw` | Use MinGW-w64 x64 |
| `build.bat --zig` | Use Zig |
| `build.bat --example` | Build the simpler Studio controls example into `release\StudioControls` |
| `build.bat --no-pause` | Build VoiceMeeter from automation |

Flags can be combined. For a Linux cross-build use `bash build.sh --mingw` or `bash build.sh --zig`. Set `CC` to your x64 MinGW compiler if it has a different name. A native C compiler (`cc` or `HOSTCC`) builds the Linux packaging helper.

## Build your own plugin

Start with [Making a custom plugin](CUSTOM-PLUGINS.md). It includes a working starter, how to define fields, how to handle pad events and how to release a new version without losing pad settings.

| File | Responsibility |
| --- | --- |
| [plugin.json](plugin.json) | Category, action ID, editor fields, version and restart policy |
| [src/plugin.c](src/plugin.c) | Plugin entry point, validation, state and button actions |
| [src/vm_remote.h](src/vm_remote.h) | Finds the installed VoiceMeeter Remote API, connects and releases it |
| [src/vm_commands.h](src/vm_commands.h) | Validates assignments and compares mixer values |
| [SDK/StreamPad.h](SDK/StreamPad.h) | Local copy of the ABI 1 interface |
| [SDK/Package.c](SDK/Package.c) | Validates artwork references and copies declared files into the generated package |
| [Example](Example) | A smaller plugin that controls the virtual pad and audio |

## Verify a build

After building, run `python Tests\verify.py` to inspect the DLL architecture, entry point and manifest. Run `python Tests\package.py` to exercise a rebuild over an older layout, new artwork and recovery from missing or invalid files in a temporary project. The optional checks in the standalone project workflow also exercise settings, state transitions and DLL loading. Python is only used for verification.

GoldKingZ publishes the official plugin through the Hub. Local builds are for personal use and testing under the [software license](LICENSE.md). For independent plugins, see the [developer license](PLUGIN-LICENSE.md). VoiceMeeter supplies its own Remote API at runtime. Only install native plugins from authors you trust, since the DLL runs with your Windows account's permissions.

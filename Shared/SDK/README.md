# Stream Pad plugin SDK 1.3.0

[Edit Pad fields and dropdowns](EDIT-PAD.md) covers locked values, file pickers, conditions, presets and menus supplied by the PC.

## Design a touch plugin

Start with `StreamPad/SDK/TOUCH.md` in the source archive. The Studio example uses five image IDs. The Counter example maps swipes to buttons. The companion app provides the state editor, slider layout and gesture handling. After installing this host, new states and gestures using these options can ship in the plugin.

## Read a working plugin

Every GoldKingZ entry point uses the public SDK. Pick a feature, find its action ID in the plugin manifest, then follow that ID into the handler. The application loads a Windows DLL. The source code stays available here for developers.

| Plugin | Where to look |
| --- | --- |
| [VoiceMeeter](../../VoiceMeeter/src/plugin.c) | Follow `SP_PLUGIN_ALL(voiceMeeter)` through field validation, toggle feedback and [gain read/write](../../VoiceMeeter/src/vm_gain.h). |
| [Discord](../../Discord/src/plugin.c) | Follow the command into [live state images](../../Discord/src/Voice.h), the [call controls](../../Discord/src/Calls.h) or [channel detection](../../Discord/src/Channels.h). |
| [OBS Studio](../../OBSStudio/src/plugin.c) | Trace a scene, input or recording action through the WebSocket request. |
| [Twitch](../../Twitch/src/plugin.c) | Follow a channel action and the [event subscription handler](../../Twitch/src/Events.h). |
| [Kick](../../Kick/src/plugin.c) | Read the input checks and the speech and chat implementation. |
| [YouTube Live](../../YouTube/src/plugin.c) | Follow a live status request into the cached result. |

The five service plugins use `SP_PLUGIN_ALL(serviceEvent)`. The [shared adapter](../Runtime.h) reads the action ID, fields, panel and revision with StreamPadKit. It copies those values before returning from the event. The plugin's `check` validates the job and its `run` handles background work. The SDK wraps ABI 1. Extended payloads such as the Discord speaker grid use the host’s specific event structures.

For a small plugin, copy `StreamPad/SDK/Example/Studio` from the combined source archive. The example uses `sp_triggered` for a panel and a single pad, `sp_shared_get_bool` and `sp_shared_set_bool` for the shared lamp, and `sp_set_state` for ON, OFF and unavailable images. It needs no service runtime.

## Localize Help

Add a plain text guide to an action or package a series of GIFs with translated instructions. See the [step and Copy example](../../VoiceMeeter/CUSTOM-PLUGINS.md#translated-steps-and-copy) and [VoiceMeeter manifest](../../VoiceMeeter/plugin.json). The host handles playback, RTL layout and clipboard feedback. No DLL changes are required.

## Build your first plugin

**Start with a working plugin.** The two-project source ZIP includes `StreamPad/SDK/Example/Counter`. Copy that folder to a new project, edit `plugin.json` and `plugin.c` and run its `build.bat`. Choose **Plugin Hub → Import local plugin** and select the built `plugin.json` beside the DLL.

Use [StreamPadKit.h](StreamPadKit.h) for a simple C or C++ handler. It wraps the existing [ABI 1 interface](StreamPad.h). Use a Stream Pad build that supports Plugin UI 1.

## Add a live button to a Hub plugin

For a plugin with a `src/plugin.c` file like the neighboring Hub projects, add this object to `actions` in its manifest.

```json
{
  "id": "lamp",
  "name": "Light",
  "ui": {"version": 1, "columns": 1},
  "fields": [
    {"key":"light","label":"Power","type":"indicator","symbol":"●","default":"top-right:Always"}
  ],
  "controls": [
    {"id":"switch","kind":"button","label":"Turn on","activeLabel":"Turn off"}
  ]
}
```

Use this handler for a one-action example. The button switches a local value and shows the result on the tile. For physical hardware, read the device’s actual state and send commands in the press branch.

```c
#include "../../Shared/SDK/StreamPadKit.h"

static void light(SpPad *pad) {
    int on = sp_get_bool(pad, "power", 0);
    if (sp_reading(pad)) {
        sp_set_status(pad, on ? "On" : "Off");
        sp_set_indicator(pad, "light", on);
        sp_set_active(pad, "switch", on);
    } else if (sp_pressed(pad, "switch")) {
        sp_set_bool(pad, "power", !on);
    }
}

SP_PLUGIN(light)
```

The typed helpers also support `int`, `number` and `text`. Getters read a temporary value, a saved setting or the fallback you pass. Setters store a temporary value for this action and slot. The user saves profile preferences through Edit pad. Keep state reads fast and never retain a pointer after the callback.

When you add a control or change its behavior, build and publish the plugin. Existing clients with Plugin UI 1 can receive that update through the Hub. See `StreamPad/SDK/QUICKSTART.md` in the main project for the full list of settings, gestures and display helpers.

StreamPadKit.h and these starter snippets use the [Plugin Developer License](LICENSE.md).

## Attribution

Copyright © 2026 GoldKingZ. The Stream Pad SDK headers, starter code and packaging helpers use the GoldKingZ Plugin Developer License. Preserve this notice and the included license in derived projects.

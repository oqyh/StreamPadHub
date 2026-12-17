# Edit Pad fields

Use the StreamPad.exe shipped with SDK 1.3.0. Add fields to an action in plugin.json. The host renders the controls, translates built-in choices and saves each value under its key. Existing ABI 1 plugins can keep their current manifests.

## Start with a locked value and a dropdown

```json
{
  "fields": [
    {"key":"link","label":"Audio link","readOnly":true,"editLabel":"Edit link","copyable":true},
    {"key":"direction","label":"Slider direction","type":"select","preset":"direction"},
    {"key":"policy","label":"On tap","type":"select","choices":["go","ask"],"choiceLabels":["Open immediately","Ask first"]}
  ]
}
```

Read the settings in your handler.

```c
const char *link = sp_field(pad, "link");
const char *direction = sp_field(pad, "direction");
int confirm = !strcmp(sp_field(pad, "policy"), "ask");
```

A preset provides the menu. Your handler determines what happens when the user presses the pad. A plugin's Edit button unlocks the field inline. The built-in Audio Link action opens its media editor through a host callback.

## Choose a field

Use up to 32 fields per action. Keep keys stable and lowercase. Use string defaults, including "true" and "false" for checkboxes. Selects start on the first option unless a default is specified.

| Setting | Behavior |
| --- | --- |
| type | text, multiline, number, checkbox or select. UI version 1 also supports range and indicator. |
| readOnly | Locks the value. Without editLabel the host preserves the existing value or initial default on editor saves. |
| editLabel | Unlocks the field for editing. Leaving the field locks it again. Requires readOnly. |
| copyable | Adds Copy to unmasked text, multiline or numeric values. |
| picker | file, audio, folder or application. Also accepts a dropped path. |
| recordKeys | Records a shortcut as text. Use the host hotkey controls to register a global shortcut. |
| masked | Hides text and adds Show and Hide. Profiles still store plain values. Never put secrets here. |
| color | Shows the RGB picker, favorites and hex value. Supply a default such as #FFB454. |
| menu | Uses a host list. Use audioOutput, effect, speed or font on a text field. |
| showIf, enableIf | Hide or disable a field based on another checkbox or select. Keep its saved value. |
| preset | Supplies both IDs and labels for a select. For a custom menu supply choices and optional choiceLabels in matching order. |

Pick one of picker, recordKeys, masked, color or menu per text field. Shortcut capture cannot be locked. Indicators use their own visibility menu. The audio output menu uses an empty string for the board output, @default for Windows and a device ID for a specific output. Speed uses a percentage string. Font stores the name. Effects use the host effect name.

```json
{
  "fields": [
    {"key":"active","label":"Use sound","type":"checkbox","default":"true"},
    {"key":"sound","label":"Sound","picker":"audio","enableIf":{"field":"active","equals":"true"}},
    {"key":"device","label":"Play through","menu":"audioOutput"},
    {"key":"accent","label":"Highlight","color":true,"default":"#FFB454"}
  ]
}
```

## Presets

The IDs are case sensitive. Playback hold adds Off before the press actions, so the numeric IDs differ.

| Preset | Stored IDs in menu order |
| --- | --- |
| playback | 0 (Play / stop), 1 (Play / restart), 2 (Play / overlap), 3 (Loop / stop) |
| playbackHold | 0 (Off), 1 (Play / stop), 2 (Play / restart), 3 (Play / overlap), 4 (Loop / stop) |
| stopAudio | all (Stop all audios), last (Stop last audio played), first (Stop first audio played) |
| stopAudioHold | off (Off), all (Stop all audios), last (Stop last audio played), first (Stop first audio played) |
| direction | Vertical, Horizontal |
| volume | slider (Show slider), up (Volume up), down (Volume down) |
| timerHold | off (Off), reset (Reset timer), restart (Restart timer) |
| media | Play / pause, Stop, Next track, Previous track, Volume up, Volume down, Mute |
| confirmation | tap (One tap), ask (Ask first) |
| visibility | Always, On (Only when on), Off (Only when off), Hidden |
| position | top-right (Top right), middle-right (Middle right), bottom-right (Bottom right), top-left (Top left), middle-left (Middle left), bottom-left (Bottom left) |
| scope | master (Default output), app (App volume), system (System sounds), input (Microphone / input), output (Playback device) |
| applicationHold | none (Do nothing), close (Close application) |
| layerFont | 0 (App default), 1 (Arial), 2 (Georgia), 3 (Monospace), 4 (Impact) |
| weight | empty (App default), 400 (Regular), 500 (Medium), 600 (Semibold), 700 (Bold), 900 (Black) |
| align | empty (Auto align), left (Left), center (Center), right (Right) |

See Choices.js for the shared catalog. The host embeds EditPad.js. Plugins use JSON and never need to inject JavaScript. Use the Score Counter example under Layout to try the locked score range.

## Automatic saving

Stream Pad saves dropdowns and switches immediately and groups text edits after a short pause. Leaving the editor flushes pending changes. Required fields must be valid before the host saves the form. Plugin actions should still validate their saved settings before use.

# Plugin maintenance

Use the public Stream Pad SDK for every GoldKingZ plugin change and every new plugin. Keep the implementation in the repository so developers can learn from it.

- Use `SP_PLUGIN` or `SP_PLUGIN_ALL` in `src/plugin.c`. Use `Shared/SDK/StreamPadKit.h` directly for small handlers or the SDK-backed `Shared/Runtime.h` for a service that needs a worker. Keep any local SDK copy in sync.
- Keep the plugin-specific implementation in its own source folder. Link the source from the plugin README. Document the path from manifest action to handler and any feature that requires a newer host.
- Keep existing plugin IDs, action IDs and user settings compatible. Bump the plugin version and add a changelog entry for each release.
- Before shipping, run `python tools/check_sdk.py`, the affected plugin tests, the Windows x64 build and `python tools/publish.py dist` to check a local catalog. Review the resulting archive. Publishing to a remote repository requires a separate request.

## Code style

Write source and examples with clear names, short functions and no inline or standalone explanatory comments. Put explanations in README files and developer guides. Keep existing copyright notices, licenses and third-party sources intact.

## Edit Pad

Use the public SDK for every new or changed Edit Pad control, including dropdown choices, defaults, validation, file actions and locked fields. Extend the common renderer and manifest contract first when a capability is missing. Share it between built-in actions and plugins. Keep device access and action-specific processing in the host or plugin handler. Document each new option in EDIT-PAD.md, synchronize the SDK copies and test both editor paths. Keep saved values stable across languages and updates.

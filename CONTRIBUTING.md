# Submit a Stream Pad plugin

**GoldKingZ releases** use the [public SDK](Shared/SDK/README.md). Every plugin update includes a readable `src/plugin.c` entry point using `SP_PLUGIN` or `SP_PLUGIN_ALL`, a source link in its README and the implementation of its actions. Run `python tools/check_sdk.py` before publishing. Independent ABI 1 plugins remain compatible.

1. Start with the [plugin guide](VoiceMeeter/CUSTOM-PLUGINS.md). Give your plugin a unique ID and its own top-level folder.
2. Include your source, manifest, setup instructions, license, supported Windows requirements and the artwork you have permission to distribute. Describe any network, device, file or system access.
3. Put icons and animations directly in `images/`. Keep the DLL and manifest at the plugin root. Declare each installed path in `packageFiles` and use [the placement fields](VoiceMeeter/CUSTOM-PLUGINS.md#image-categories-from-github) to organize the picker. Build and inspect the generated folder before submitting.
4. Include the [Plugin Developer License](PLUGIN-LICENSE.md) with any covered starter material. List required notices in `packageFiles`. Follow the [publishing guide](PUBLISHING.md) to test the package.
5. Keep a `## Changelog` section in the plugin README. Use version headings such as `### [1.0.3]` and one bullet per change. [See the example](PUBLISHING.md#show-release-notes-in-stream-pad).
6. Open a pull request against `main`. Include test steps, a summary of changes and the license covering your contribution. Omit credentials, user profiles, private data, generated catalogs and compiled binaries.

Please include a statement granting the permissions needed to publish your plugin. For example, if accurate for your submission, use the following wording.

> I have the rights to submit this version of the plugin, its listing and artwork. I authorize GoldKingZ to build, test, host, display and distribute this submission and the resulting packages through StreamPadHub and Stream Pad under the stated terms.

For a bug report, include the plugin version, Stream Pad version, Windows version, reproduction steps and what happened. Remove private information from screenshots and logs.

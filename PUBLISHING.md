# Publishing StreamPadHub

Open the **Plugins** tab in Stream Pad, choose **Plugin Hub**, and select **Details** to see the author, actions, preview images and source. Install only native plugins you trust. The [VoiceMeeter example](VoiceMeeter/) includes source, a standalone Windows build, its own palette icons, and static and animated artwork for use inside the app.

## Publish the first catalog

Use a build of Stream Pad that supports `images/` before publishing VoiceMeeter 1.0.3. Earlier builds expect all plugin files at the root.

1. Create the public repository **oqyh/StreamPadHub**. The Windows app uses this exact owner and repository name.
2. Extract the starter and commit its contents directly to the root of the main branch. Include the hidden .github/workflows/publish.yml file. The root should show VoiceMeeter, tools and README.md.
3. Enable GitHub Actions and allow the publish job to write repository contents. Keep Issues enabled for reports. Review the **Publish Plugin Hub** run in Actions.
4. Once it succeeds, verify the [generated index](https://raw.githubusercontent.com/oqyh/StreamPadHub/catalog/index.json). Choose **Refresh** in Stream Pad. An empty site or a missing catalog shows an unpublished message. Allow time for GitHub's cache to refresh.
5. To test the first install on Windows, open VoiceMeeter in the Hub, review its source, then install it. Start the VoiceMeeter application. Open Image to see the two still images in Static → VoiceMeeter and six GIFs in Animated → VoiceMeeter. See the [image category walkthrough](VoiceMeeter/CUSTOM-PLUGINS.md#image-categories-from-github).

Only edit main. Each publication replaces the generated catalog branch, including its history. Keep that branch exclusively for generated files. Protect main and review all contributions before merging. Building a native module and checking its digest cannot establish whether the author's code is safe to run.

## Add a plugin

Create a new top-level folder for your own plugin. The [starter guide](VoiceMeeter/CUSTOM-PLUGINS.md) explains how to use the SDK and the Studio controls example under the [developer license](PLUGIN-LICENSE.md). Write your own implementation and provide authorized artwork. The VoiceMeeter implementation and branding are reserved. See [Contributing](CONTRIBUTING.md) for publication permissions.

Use letters, digits, hyphens and underscores for the folder name. The catalog builder discovers every top-level folder containing `plugin.json`.

| File | Purpose |
| --- | --- |
| plugin.json | ABI 1 manifest with a unique lowercase ID, name, author, three-part version, actions and optional artwork |
| hub.json | Optional listing with category, description, tags, logo and images |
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

## Local build on Linux

Install Python 3.10 or later, gcc-mingw-w64-x86-64-posix and binutils-mingw-w64-x86-64. From the repository root run the following command.

    python3 tools/publish.py dist

The generated dist folder contains index.json, images and packages. Use a clean output directory when checking a release. Windows users can build each example independently with its own build.bat.

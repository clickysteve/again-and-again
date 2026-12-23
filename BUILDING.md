# Building Again and Again

Needs CMake, Ninja and Xcode's command line tools. JUCE is not vendored; link a JUCE 8 checkout (8.0.12 is what CI uses):

```bash
ln -s /path/to/JUCE JUCE
```

## Dev build

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```
```bash
cmake --build build
```

This copies the plugins to `~/Library/Audio/Plug-Ins`. Add `-DAA_COPY_PLUGIN_AFTER_BUILD=OFF` if you'd rather it didn't,
and `-DCMAKE_OSX_ARCHITECTURES=arm64` for a quicker build.

## Tests

```bash
cmake --build build --target EngineTests ProcessorTests
```
```bash
tools/check.sh
```

`auval -v aufx AgAg Amfs` checks the AU once it is installed.

Two more tools: `Snapshot <folder> <preset>:<take>:<scale>` draws the window to a PNG, and
`Render <in.wav> <folder> [preset ...]` runs a file through presets.

## Release: signed and notarised installer

`Again_and_Again_<version>.pkg` holds the AU, VST3 and CLAP (universal, macOS 12 or later). The version lives in `CMakeLists.txt`.

On your Mac, with both Developer ID certificates in the login keychain. A notarytool profile belongs to the team, not
the app, so Loop Saboteur's works here:

```bash
AA_NOTARY_PROFILE=LOOPSAB_NOTARY tools/package-macos.sh
```

`--no-notarize` signs and packages only; `--skip-build` repackages `build_release/`. Output lands in `dist/`.

### From GitHub

Same as Grid Theory. Nothing builds on push. Actions > build checks Linux and Windows (macOS if ticked). Pushing a tag
that matches the version builds everything and publishes a release, marked pre-release if the tag has a suffix:

```bash
git tag v0.1.0-beta.1 && git push origin v0.1.0-beta.1
```

It needs Grid Theory's repository secrets: `MACOS_CERTS_P12`, `MACOS_CERTS_PASSWORD`, and either `NOTARY_KEY_P8`,
`NOTARY_KEY_ID`, `NOTARY_ISSUER_ID` or `NOTARY_APPLE_ID`, `NOTARY_APP_PASSWORD`, `NOTARY_TEAM_ID`.

## The manual and the web page

`tools/manual/words.py` holds the words for both. The pictures in the PDF are drawn by the plugin's own code.

```bash
cmake --build build --target Art
python3 tools/manual/build.py
```

That takes about 12 seconds and makes `docs/Again-and-Again-Manual.pdf`, `site/index.html`, `site/data.js` and the pictures.
It needs Google Chrome for the PDF. `build.py --web` makes only the web page, and needs nothing but Python.
Run it again after changing a place, a machine, a preset or the version number.

To see the page: `python3 -m http.server --directory site`, then open localhost:8000. A push to `main` that touches `site/` or
the PDF publishes it (`.github/workflows/pages.yml`).

`site/engine.js` is a second copy of the room and tape sums, in JavaScript. If you change `RoomResponse.cpp` or
`TapeEngine::nextTake`, change it too, then check that they still agree:

```bash
cmake --build build --target Reference
tools/manual/parity.sh
```

# Building

You need macOS, Xcode's command line tools, CMake and Ninja, and JUCE 8 in a folder called `JUCE` (or a link to one):

```bash
git clone --depth 1 --branch 8.0.12 https://github.com/juce-framework/JUCE.git
```

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```
```bash
cmake --build build
```

That makes universal AU, VST3, CLAP and Standalone builds and copies the plugins into `~/Library/Audio/Plug-Ins`. The first configure fetches the CLAP wrapper from GitHub, at a pinned commit.

## Checks
```bash
cmake --build build --target EngineTests ProcessorTests Snapshot Render
```
- `build/EngineTests`: delay times, losses, stability, CPU
- `build/ProcessorTests`: saving, tempo, presets, layouts, dragging things in the picture. Add 1, 2, 3 or 4 to run one part, so the parts can run side by side
- `build/Snapshot <folder> [preset ...]`: the interface as PNGs
- `build/Render <in.wav> <folder> [preset ...]`: a sound through the presets
- `auval -v aufx GHos Amfs`

## Release
Needs Developer ID Application and Installer certificates in the keychain, and a stored `notarytool` profile:

```bash
GH_NOTARY_PROFILE=YOUR_PROFILE tools/package-macos.sh
```

`--no-notarize` signs and packages without submitting to Apple. The version, and the label people see, live in `CMakeLists.txt`.

## The manual
`docs/Garden-Hose-Manual.pdf` and the pictures in `docs/images` are drawn by the plugin's own code:

```bash
cmake --build build --target Art
python3 tools/manual/build.py
```

It needs Google Chrome to make the PDF. `docs/images/ends.png` is page 8.

## The online manual
`docs/index.html` is made from the same words and pictures as the PDF, plus sounds recorded through the plugin:

```bash
cmake --build build --target Art Clips
python3 tools/manual/web.py
python3 -m http.server -d docs
```

It needs `ffmpeg` and `numpy`. Its look is in `tools/manual/web.css` and its workings in `tools/manual/web.js`; after changing only those, `web.py --page` skips the pictures and sounds. The delay sums in `web.js` copy `Source/HoseEngine.h`, so change both together. The download link follows the version in `CMakeLists.txt`.

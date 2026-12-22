# Build Digitakt Companion on macOS

Install Xcode Command Line Tools (`xcode-select --install`) and CMake 3.22 or
newer. Run this from the repository root on a Mac:

```bash
bash MacOS/build-macos.sh
```

The script defaults to the Mac's native architecture. Pass `arm64` for Apple
Silicon, `x86_64` for Intel, or `universal` for both. The deployment target is
macOS 11. The script fetches the pinned JUCE and CLAP dependencies into
`MacOS/third_party/` and compiles the shared application and audio engine
from `Windows/` and `Audio/`.

Build files go into `MacOS/build/<architecture>/`. The app, VST3 and CLAP
bundles, factory patches, and license notices go into
`MacOS/dist/<architecture>/`. Universal builds use `arm64_x86_64` for the
directory name. The script runs the DSP, patch and recorder tests when the
target can run on the build Mac.

Open **Digitakt Companion.app** from the output folder. Allow audio input
when macOS prompts, then choose the Digitakt or audio interface in
**Utility → Audio**. The app uses Core Audio and Core MIDI.

Each successful build installs or replaces `DTX Companion.clap` in
`~/Library/Audio/Plug-Ins/CLAP/` and keeps a copy in the build output.
Rescan plugins or reopen your DAW if it has already scanned the old build.
For VST3, copy the complete bundle from `Plugins/` to
`~/Library/Audio/Plug-Ins/VST3/`.

The build is intended for local testing. [Function overview](../FUNCTION_OVERVIEW.md)

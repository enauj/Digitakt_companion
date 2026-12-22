#!/usr/bin/env bash
set -euo pipefail

usage() {
    echo "Usage: bash MacOS/build-macos.sh [native|arm64|x86_64|universal]"
    echo "Installs DTX Companion.clap in ~/Library/Audio/Plug-Ins/CLAP after a successful build."
}

install_user_clap() (
    local bundle=$1
    local plugin_dir=$2
    local name=${bundle##*/}
    local destination="$plugin_dir/$name"
    local staging
    mkdir -p "$plugin_dir" || return 1
    staging=$(mktemp -d "$plugin_dir/.dtx-install.XXXXXX") || return 1
    trap 'rm -rf "$staging"' EXIT

    ditto "$bundle" "$staging/new" || return 1
    if [[ -e "$destination" || -L "$destination" ]]; then
        mv "$destination" "$staging/previous" || return 1
    fi
    if ! mv "$staging/new" "$destination"; then
        if [[ -e "$staging/previous" || -L "$staging/previous" ]]; then
            if ! mv "$staging/previous" "$destination"; then
                trap - EXIT
                printf 'Previous CLAP bundle kept at %s\n' "$staging/previous" >&2
            fi
        fi
        return 1
    fi
    printf 'Installed CLAP at %s\n' "$destination"
)

if [[ ${1:-} == --help ]]; then
    usage
    exit 0
fi

if [[ $# -gt 1 ]]; then
    usage >&2
    exit 2
fi

case "${1:-native}" in
    native) arch=$(uname -m) ;;
    arm64|x86_64) arch=$1 ;;
    universal) arch='arm64;x86_64' ;;
    *) usage >&2; exit 2 ;;
esac

if [[ $(uname -s) != Darwin ]]; then
    echo "Run this script on a Mac with Xcode Command Line Tools and CMake 3.22 or newer." >&2
    exit 1
fi

for tool in git cmake ctest xcrun ditto lipo; do
    if ! command -v "$tool" >/dev/null; then
        echo "Missing required tool: $tool" >&2
        exit 1
    fi
done
xcrun --sdk macosx --show-sdk-path >/dev/null

macos_dir=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
repo_dir=$(cd "$macos_dir/.." && pwd)
source_dir="$repo_dir/Windows"
dependencies="$macos_dir/third_party"
juce_dir="$dependencies/JUCE"
clap_dir="$dependencies/clap-juce-extensions"
# Match the dependency revisions used by build.ps1.
juce_revision=ea77444750de45e036e0279bb0291144bf8e3688
clap_revision=7adee3a1bd4684d4caa5601100e364abccff4b4d
mkdir -p "$dependencies"

if [[ ! -d "$juce_dir" ]]; then
    git clone --depth 1 --branch 8.0.16-security https://github.com/juce-framework/JUCE.git "$juce_dir"
fi
if [[ ! -d "$clap_dir" ]]; then
    git clone --no-checkout https://github.com/free-audio/clap-juce-extensions.git "$clap_dir"
    git -C "$clap_dir" checkout --detach "$clap_revision"
fi
if [[ $(git -C "$juce_dir" rev-parse HEAD) != "$juce_revision" ||
      $(git -C "$clap_dir" rev-parse HEAD) != "$clap_revision" ]]; then
    echo "Local JUCE or CLAP checkout differs from the pinned revision." >&2
    exit 1
fi
git -C "$clap_dir" submodule update --init --recursive

label=${arch/;/_}
build="$macos_dir/build/$label"
dist="$macos_dir/dist/$label"
# Running CTest requires a slice that can execute on this Mac.
tests=OFF
if [[ $arch == "$(uname -m)" || $arch == 'arm64;x86_64' ]]; then
    tests=ON
fi
cmake -S "$source_dir" -B "$build" -G "Unix Makefiles" \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="$arch" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DBUILD_TESTING="$tests" \
    -DJUCE_SOURCE_DIR="$juce_dir" -DCLAP_JUCE_EXTENSIONS_SOURCE_DIR="$clap_dir" \
    -DCOMPANION_VST3_AUTO_MANIFEST="$tests"
cmake --build "$build" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
if [[ $tests == ON ]]; then
    ctest --test-dir "$build" --output-on-failure
fi

app='Digitakt Companion.app'
vst='DTX Companion.vst3'
clap='DTX Companion.clap'
app_bundle="$build/DigitaktCompanion_artefacts/Release/$app"
vst_bundle="$build/CompanionPlugin_artefacts/Release/VST3/$vst"
clap_bundle="$build/CompanionPlugin_artefacts/Release/CLAP/$clap"
for executable in "$app_bundle/Contents/MacOS/Digitakt Companion" \
                  "$vst_bundle/Contents/MacOS/DTX Companion" \
                  "$clap_bundle/Contents/MacOS/DTX Companion"; do
    if [[ $arch == 'arm64;x86_64' ]]; then
        lipo -verify_arch arm64 x86_64 "$executable"
    else
        lipo -verify_arch "$arch" "$executable"
    fi
done

mkdir -p "$dist/Plugins"
ditto "$app_bundle" "$dist/$app"
ditto "$vst_bundle" "$dist/Plugins/$vst"
ditto "$clap_bundle" "$dist/Plugins/$clap"
ditto "$source_dir/Patches" "$dist/Patches"
cp "$repo_dir/LICENSE" "$dist/LICENSE.txt"
cp "$juce_dir/LICENSE.md" "$dist/JUCE-LICENSE.md"
cp "$clap_dir/LICENSE.md" "$dist/CLAP-ADAPTER-LICENSE.md"
cp "$clap_dir/clap-libs/clap/LICENSE" "$dist/CLAP-SDK-LICENSE.txt"
cp "$clap_dir/clap-libs/clap-helpers/LICENSE" "$dist/CLAP-HELPERS-LICENSE.txt"
cp "$juce_dir/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt" "$dist/VST3-SDK-LICENSE.txt"
install_user_clap "$clap_bundle" "$HOME/Library/Audio/Plug-Ins/CLAP"
printf 'macOS build ready at %s\n' "$dist"

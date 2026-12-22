param(
    [ValidateSet('Release', 'Debug')][string]$Configuration = 'Release',
    [switch]$DSPOnly,
    [switch]$SkipTests,
    [string]$PackageDirectory = 'dist'
)
$ErrorActionPreference = 'Stop'
function Invoke-Checked {
    param([string]$Program, [string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}

function Install-UserClap {
    param([string]$Source, [string]$PluginDirectory)
    if ([string]::IsNullOrWhiteSpace($PluginDirectory)) {
        throw 'Cannot find the per-user CLAP directory.'
    }

    [IO.Directory]::CreateDirectory($PluginDirectory) | Out-Null
    $target = Join-Path $PluginDirectory ([IO.Path]::GetFileName($Source))
    $staged = Join-Path $PluginDirectory ('.dtx-install-' + [guid]::NewGuid().ToString('N'))
    $backup = "$staged.backup"
    try {
        [IO.File]::Copy($Source, $staged)
        if ([IO.File]::Exists($target)) {
            [IO.File]::Replace($staged, $target, $backup)
        } else {
            [IO.File]::Move($staged, $target)
        }
    } finally {
        if ([IO.File]::Exists($staged)) { [IO.File]::Delete($staged) }
    }
    if ([IO.File]::Exists($backup)) { [IO.File]::Delete($backup) }
    Write-Host "Installed CLAP at $target"
}

$buildDir = Join-Path $PSScriptRoot $(if ($DSPOnly) { 'build-dsp' } else { 'build' })
$juceDir = Join-Path $PSScriptRoot 'third_party/JUCE'
$clapDir = Join-Path $PSScriptRoot 'third_party/clap-juce-extensions'
$clapRevision = '7adee3a1bd4684d4caa5601100e364abccff4b4d'
if (-not $DSPOnly -and -not (Test-Path -LiteralPath (Join-Path $juceDir 'CMakeLists.txt'))) {
    Invoke-Checked git @('clone', '--depth', '1', '--branch', '8.0.16-security', 'https://github.com/juce-framework/JUCE.git', $juceDir)
}
if (-not $DSPOnly) {
    $revision = & git -C $juceDir rev-parse HEAD
    if ($LASTEXITCODE -ne 0 -or $revision -ne 'ea77444750de45e036e0279bb0291144bf8e3688') {
        throw 'Unexpected JUCE revision. This build is pinned to 8.0.16-security (ea77444750de45e036e0279bb0291144bf8e3688).'
    }
    if (-not (Test-Path -LiteralPath (Join-Path $clapDir 'CMakeLists.txt'))) {
        Invoke-Checked git @('clone', '--no-checkout', 'https://github.com/free-audio/clap-juce-extensions.git', $clapDir)
        Invoke-Checked git @('-C', $clapDir, 'checkout', '--detach', $clapRevision)
        Invoke-Checked git @('-C', $clapDir, 'submodule', 'update', '--init', '--recursive')
    }
    $actualClapRevision = & git -C $clapDir rev-parse HEAD
    if ($LASTEXITCODE -ne 0 -or $actualClapRevision -ne $clapRevision) { throw 'Unexpected clap-juce-extensions revision.' }
}
$dspOption = if ($DSPOnly) { 'ON' } else { 'OFF' }
Invoke-Checked cmake @('-S', $PSScriptRoot, '-B', $buildDir, '-A', 'x64', "-DCOMPANION_DSP_ONLY=$dspOption")
Invoke-Checked cmake @('--build', $buildDir, '--config', $Configuration, '--parallel', '1')
if (-not $SkipTests) { Invoke-Checked ctest @('--test-dir', $buildDir, '-C', $Configuration, '--output-on-failure') }
if (-not $DSPOnly) {
    $destination = Join-Path $PSScriptRoot $PackageDirectory
    New-Item -ItemType Directory -Path $destination -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $buildDir "DigitaktCompanion_artefacts/$Configuration/Digitakt Companion.exe") -Destination $destination -Force
    $pluginDestination = Join-Path $destination 'Plugins'
    New-Item -ItemType Directory -Path $pluginDestination -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $buildDir "CompanionPlugin_artefacts/$Configuration/VST3/DTX Companion.vst3") -Destination $pluginDestination -Recurse -Force
    Copy-Item -LiteralPath (Join-Path $buildDir "CompanionPlugin_artefacts/$Configuration/CLAP/DTX Companion.clap") -Destination $pluginDestination -Force
    Copy-Item -LiteralPath (Join-Path $clapDir 'LICENSE.md') -Destination (Join-Path $destination 'CLAP-ADAPTER-LICENSE.md') -Force
    Copy-Item -LiteralPath (Join-Path $clapDir 'clap-libs/clap/LICENSE') -Destination (Join-Path $destination 'CLAP-SDK-LICENSE.txt') -Force
    Copy-Item -LiteralPath (Join-Path $clapDir 'clap-libs/clap-helpers/LICENSE') -Destination (Join-Path $destination 'CLAP-HELPERS-LICENSE.txt') -Force
    Copy-Item -LiteralPath (Join-Path $juceDir 'modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt') -Destination (Join-Path $destination 'VST3-SDK-LICENSE.txt') -Force
    Copy-Item -LiteralPath (Join-Path $juceDir 'modules/juce_audio_devices/native/asio/LICENSE.txt') -Destination (Join-Path $destination 'ASIO-SDK-LICENSE.txt') -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'README.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../LICENSE') -Destination (Join-Path $destination 'LICENSE.txt') -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'MIDI_CC_REFERENCE.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'DSP_RETRIGGER_NOTES.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'FILTER_RESPONSE_NOTES.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'RECORDING.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'PARTS_AND_PRESETS.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../VERSION.txt') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'COPPERWILD.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Assets/Copperwild/ARTWORK.md') -Destination (Join-Path $destination 'COPPERWILD_ARTWORK.md') -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../COPPERWILD_LORE.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../COPPERWILD_NARRATIVE.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../COPPERWILD_UI_PLAN.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../COPPERWILD_IMPLEMENTATION_PLAN.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../CHANGELOG.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../FEATURE_REPORT.md') -Destination $destination -Force
    foreach ($doc in @('README.md', 'COPPERWILD.md')) {
        $docPath = Join-Path $destination $doc
        (Get-Content -LiteralPath $docPath -Raw).Replace('](../COPPERWILD_LORE.md)', '](COPPERWILD_LORE.md)') | Set-Content -LiteralPath $docPath -Encoding utf8
    }
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../FUTURE_IDEAS.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'THIRD_PARTY.md') -Destination $destination -Force
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Patches') -Destination $destination -Recurse -Force
    if (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'VALIDATION.md')) {
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'VALIDATION.md') -Destination $destination -Force
    }
    Copy-Item -LiteralPath (Join-Path $juceDir 'LICENSE.md') -Destination (Join-Path $destination 'JUCE-LICENSE.md') -Force
    $localAppData = [Environment]::GetFolderPath([Environment+SpecialFolder]::LocalApplicationData)
    if ([string]::IsNullOrWhiteSpace($localAppData)) {
        throw 'Cannot find your local application data folder to install the CLAP plugin.'
    }
    Install-UserClap -Source (Join-Path $pluginDestination 'DTX Companion.clap') -PluginDirectory (Join-Path $localAppData 'Programs/Common/CLAP')
    Write-Host "App ready: $destination\Digitakt Companion.exe"
}

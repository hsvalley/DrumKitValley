param(
    [string[]]$Presets = @("rock", "jazz", "electronic")
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$AssetsDir = Join-Path $ScriptDir "..\assets"
$GeneratedDir = Join-Path $AssetsDir "generated"
$NormalizedDir = Join-Path $GeneratedDir "_normalized_wav"
$SampleDrums = @("kick", "snare", "openhat", "hihat", "tom", "crash")

Write-Host "=== DrumKit Valley audio sample converter ==="
Write-Host ""

$pythonCommand = $null
$pythonArgs = @()
$candidates = @(
    @{ Command = "python"; Args = @() },
    @{ Command = "py"; Args = @("-3") },
    @{ Command = "python3"; Args = @() }
)

foreach ($candidate in $candidates) {
    $cmd = Get-Command $candidate.Command -ErrorAction SilentlyContinue
    if (-not $cmd) {
        continue
    }

    try {
        $versionOutput = & $cmd.Source @($candidate.Args) --version 2>&1
        if ($LASTEXITCODE -eq 0 -and $versionOutput -match "Python 3\.") {
            $pythonCommand = $cmd.Source
            $pythonArgs = @($candidate.Args)
            break
        }
    } catch {
        continue
    }
}

if (-not $pythonCommand) {
    Write-Error "Python 3.7+ was not found. Install Python and make sure python, py, or python3 is in PATH."
}

$ffmpegCmd = Get-Command ffmpeg -ErrorAction SilentlyContinue
if (-not $ffmpegCmd) {
    Write-Error "ffmpeg was not found. Install ffmpeg and make sure it is in PATH. It is required to normalize WAV files to 16-bit mono."
}

foreach ($preset in $Presets) {
    $outputDir = Join-Path $GeneratedDir $preset
    $normalizedOutputDir = Join-Path $NormalizedDir $preset
    New-Item -ItemType Directory -Force -Path $outputDir | Out-Null
    New-Item -ItemType Directory -Force -Path $normalizedOutputDir | Out-Null
}

foreach ($preset in $Presets) {
    Write-Host "Converting $preset preset..."

    $converted = 0
    $skipped = 0

    foreach ($drum in $SampleDrums) {
        $inputPath = Join-Path $AssetsDir "samples\$preset\$drum.wav"
        $normalizedPath = Join-Path $NormalizedDir "$preset\$drum.wav"
        $outputPath = Join-Path $AssetsDir "generated\$preset\$($drum)_drum.h"
        $arrayName = "${preset}_${drum}"

        if (Test-Path -LiteralPath $inputPath) {
            Write-Host "  Normalizing $drum.wav to 16-bit mono 48kHz..."
            & $ffmpegCmd.Source -y -hide_banner -loglevel error -i $inputPath -ac 1 -ar 48000 -sample_fmt s16 $normalizedPath
            if ($LASTEXITCODE -ne 0) {
                Write-Error "WAV normalization failed: $inputPath"
            }

            Write-Host "  Converting $drum.wav to C header..."
            & $pythonCommand @pythonArgs (Join-Path $ScriptDir "audio_converter.py") $normalizedPath $outputPath $arrayName
            if ($LASTEXITCODE -eq 0) {
                $converted++
            } else {
                Write-Error "Conversion failed: $inputPath"
            }
        } else {
            Write-Host "  Warning: $inputPath does not exist, skipped"
            $skipped++
        }
    }

    Write-Host "  Done: $converted converted, $skipped skipped"
    Write-Host ""
}

Write-Host "=========================================="
Write-Host "Conversion complete."
Write-Host ""
Write-Host "Generated headers: $GeneratedDir"
Write-Host ""
Write-Host "Next steps:"
Write-Host "1. Check generated header files"
Write-Host "2. Update firmware/hub/main/sound_bank.c"
Write-Host "3. Rebuild firmware"
Write-Host ""
Write-Host "See assets/README.md for details."

# Known-answer VGA depth acceptance. Only the existing board launcher can program the FPGA.
[CmdletBinding()]
param([switch]$PrepareOnly, [string]$Output, [string]$Python = 'python')
$ErrorActionPreference = 'Stop'
$core = Join-Path $PSScriptRoot 'SAD/niosv-stereo-block-matching-accelerator'
$smoke = Join-Path $core 'host/windows/depth8_smoke.py'
if (-not $Output) { $Output = Join-Path $core ("build/depth8-bench-{0}" -f (Get-Date -Format 'yyyyMMdd-HHmmss-fff')) }
if (Test-Path -LiteralPath $Output) { throw "Use a fresh output directory: $Output" }
$run = (New-Item -ItemType Directory -Path $Output).FullName
$inputs = Join-Path $run 'inputs'
$board = Join-Path $run 'board'
Start-Transcript -Path (Join-Path $run 'console.txt') | Out-Null
try {
    & $Python $smoke generate $inputs
    if ($LASTEXITCODE -ne 0) { throw 'Could not generate VGA inputs; no programming attempted.' }
    & "$PSScriptRoot/Test-SAD02.ps1" -Profile sad2-vga -Depth8 -Manifest (Join-Path $inputs 'pairs.json') -MetresPerCode 0.10 -Output $board -Python $Python -PrepareOnly:$PrepareOnly
    if ($PrepareOnly) { Write-Host 'Prepared VGA image. No board test was run.'; return }
    $capture = Join-Path $board 'sad2-vga/sad2-vga'
    & $Python $smoke check $capture
    if ($LASTEXITCODE -ne 0) { throw "Depth known-answer check failed: $capture" }
    Write-Host "PASS: physical VGA depth acceptance. Keep this run directory: $run"
} finally { Stop-Transcript | Out-Null }

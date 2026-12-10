[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Sof,
    [string]$Manifest = 'build/interiors-100-v1/inputs/manifest.json',
    [string]$Output = ("build/interiors-100-v1/usb-device-{0}" -f (Get-Date -Format 'yyyyMMdd-HHmmss')),
    [string]$Reference,
    [ValidateRange(1, 2147483647)][int]$Limit,
    [string]$QuartusRoot = $env:QUARTUS_ROOTDIR
)
$ErrorActionPreference = 'Stop'
if (-not $QuartusRoot) { $QuartusRoot = 'C:/intelFPGA_lite/22.1std/quartus' }
$tools = Join-Path $QuartusRoot 'bin64'
$sofPath = (Resolve-Path -LiteralPath $Sof).Path
$buildDir = Split-Path -Parent $sofPath
if ((Split-Path -Leaf $buildDir) -eq 'output_files') { $buildDir = Split-Path -Parent $buildDir }
$snapshot = Join-Path $buildDir 'sad_profiles.json'
$manifestPath = (Resolve-Path -LiteralPath $Manifest).Path
$client = Join-Path $PSScriptRoot '../host/windows/batch.py'
if (Test-Path -LiteralPath $Output) { throw "Choose a new output directory. $Output already exists." }
$batch = @($client, $manifestPath, $Output, '--cypress', '--timeout-ms', 60000)
if ($PSBoundParameters.ContainsKey('Limit')) { $batch += @('--limit', $Limit) }
if ($Reference) { $batch += @('--reference', (Resolve-Path -LiteralPath $Reference).Path) }

$chain = & "$tools/jtagconfig.exe"
if ($LASTEXITCODE -ne 0) { throw 'Could not read the JTAG chain.' }
$cables = [regex]::Matches(($chain -join [Environment]::NewLine), '(?m)^\d+\) (USB-Blaster \[[^\r\n]+\])\s*$')
$devices = [regex]::Matches(($chain -join [Environment]::NewLine), '(?m)^\s+([0-9A-Fa-f]{8})\s+')
if ($cables.Count -ne 1 -or $devices.Count -ne 1 -or $devices[0].Groups[1].Value -ne '020F70DD') {
    throw 'Expected one DE2-115 and one USB-Blaster on the programming chain.'
}
& "$tools/quartus_pgm.exe" -c $($cables[0].Groups[1].Value) -m jtag -o "p;$sofPath@1"
if ($LASTEXITCODE -ne 0) { throw 'FPGA programming failed.' }

$instance = 'USB\VID_09FB&PID_0DE2\Terasic_Technologies_Inc.'
$deadline = (Get-Date).AddSeconds(30)
do {
    $device = (pnputil.exe /enum-devices /connected /instanceid $instance /services) -join [Environment]::NewLine
    if ($device -match '(?im)^\s*Service:\s*WinUSB\s*$') { break }
    Start-Sleep -Milliseconds 500
} while ((Get-Date) -lt $deadline)
if ($device -notmatch '(?im)^\s*Service:\s*WinUSB\s*$') {
    throw "The Cypress USB DEVICE interface did not start with WinUSB. $device"
}
$previousProfiles = $env:SAD_PROFILES
try {
    if (Test-Path -LiteralPath $snapshot -PathType Leaf) { $env:SAD_PROFILES = $snapshot }
    & python @batch
    if ($LASTEXITCODE -ne 0) { throw 'The USB DEVICE batch did not complete.' }
} finally {
    $env:SAD_PROFILES = $previousProfiles
}

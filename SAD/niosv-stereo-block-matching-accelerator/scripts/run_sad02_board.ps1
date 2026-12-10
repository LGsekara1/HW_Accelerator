[CmdletBinding()]
param(
    [ValidatePattern('^(all|sad2-[a-z0-9-]+)$')][string]$Mode = 'all',
    [string]$ImageDir,
    [Alias('Profile')][string]$ProfileName = $env:SAD_PROFILE,
    [string]$Manifest,
    [switch]$Depth8,
    [string]$MetresPerCode = '0.10',
    [string]$Reference,
    [string]$Output,
    [string]$Python = 'python',
    [string]$QuartusRoot = $env:QUARTUS_ROOTDIR
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath "$PSScriptRoot/..").Path
$client = "$root/host/windows/sad02_board.py"
if (-not $QuartusRoot) { $QuartusRoot = 'C:/intelFPGA_lite/22.1std/quartus' }
if (-not $Output) { $Output = "$root/build/sad02-board-$(Get-Date -Format 'yyyyMMdd-HHmmss-fff')" }
if (Test-Path -LiteralPath $Output) { throw "Choose an unused output directory: $Output" }
if ($Mode -eq 'all' -and ($Manifest -or $ImageDir)) { throw 'Select one -Mode for a custom manifest or image directory.' }
if ($Reference -and -not $Manifest) { throw '-Reference requires -Manifest.' }
if ($Depth8 -and (-not $Manifest -or $Reference)) { throw '-Depth8 requires a calibrated -Manifest and cannot use disparity reference files.' }
$modes = if ($Mode -eq 'all') { 'sad2-vga','sad2-1080p' } else { $Mode }
function ImageFolder($m) {
    if ($ImageDir) { return (Resolve-Path -LiteralPath $ImageDir).Path }
    return "$root/board-images/$m"
}
function Client($action, $m) {
    $argv = @($client, $action, $m, (ImageFolder $m), '--out', (Join-Path $Output $m))
    if ($ProfileName) { $argv += @('--profile', $ProfileName) }
    if ($Manifest) { $argv += @('--manifest', (Resolve-Path -LiteralPath $Manifest).Path) }
    if ($Reference) { $argv += @('--reference', (Resolve-Path -LiteralPath $Reference).Path) }
    & $Python @argv
    if ($LASTEXITCODE -ne 0) { throw "SAD2 $m $action failed. No retry or fallback." }
}
# Preflight the entire selection before touching the board or installing anything.
foreach ($m in $modes) { Client 'check' $m }
$probe = 'import usb.core, libusb_package, PIL; assert libusb_package.get_libusb1_backend() is not None'
& $Python -c $probe
if ($LASTEXITCODE -ne 0) {
    & $Python -m pip install -r "$root/host/windows/requirements.txt"
    if ($LASTEXITCODE -ne 0) { throw 'Python host dependency installation failed.' }
    & $Python -c $probe
    if ($LASTEXITCODE -ne 0) { throw 'Python USB backend unavailable.' }
}
foreach ($m in $modes) {
    Client 'check' $m
    $sof = (Resolve-Path -LiteralPath "$(ImageFolder $m)/image.sof").Path
    $chain = & "$QuartusRoot/bin64/jtagconfig.exe"
    if ($LASTEXITCODE -ne 0) { throw 'Could not read JTAG chain.' }
    $chain = $chain -join "`n"
    $cables = [regex]::Matches($chain, '(?m)^\d+\) ([^\r\n]+?)\s*$')
    $devices = [regex]::Matches($chain, '(?m)^\s+([0-9a-fA-F]{8})\s+')
    if ($cables.Count -ne 1 -or $cables[0].Groups[1].Value -notmatch '^USB-Blaster \[[^\]]+\]$' -or $devices.Count -ne 1 -or $devices[0].Groups[1].Value -ne '020F70DD') {
        throw 'Expected exactly one USB-Blaster and one DE2-115 on the chain.'
    }
    & "$QuartusRoot/bin64/quartus_pgm.exe" -c $cables[0].Groups[1].Value -m jtag -o "p;$sof@1"
    if ($LASTEXITCODE -ne 0) { throw 'FPGA programming failed.' }
    $deadline = (Get-Date).AddSeconds(30)
    do {
        $device = (pnputil.exe /enum-devices /connected /instanceid 'USB\VID_09FB&PID_0DE2\Terasic_Technologies_Inc.' /services) -join "`n"
        if ($LASTEXITCODE -eq 0 -and $device -match '(?im)^\s*Service:\s*WinUSB\s*$') { break }
        Start-Sleep -Milliseconds 500
    } while ((Get-Date) -lt $deadline)
    if ($LASTEXITCODE -ne 0 -or $device -notmatch '(?im)^\s*Service:\s*WinUSB\s*$') { throw 'Cypress USB DEVICE not connected with WinUSB. Check cable and driver binding.' }
    if ($Depth8) {
        & $Python "$root/host/windows/depth8.py" $Manifest (Join-Path $Output $m) --metres-per-code $MetresPerCode --timeout-ms 120000
        if ($LASTEXITCODE -ne 0) { throw 'Depth capture failed; no fallback to raw disparity.' }
    } else { Client 'run' $m }
}

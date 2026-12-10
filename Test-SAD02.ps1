[CmdletBinding()]
param(
    [string]$Profile,
    [string]$Manifest,
    [switch]$Depth8,
    [string]$MetresPerCode = '0.10',
    [string]$Reference,
    [string]$Images,
    [string]$Output,
    [string]$Python = 'python',
    [switch]$PrepareOnly
)
# From a Windows checkout. The only programming path is a qualified volatile SOF.
$ErrorActionPreference = 'Stop'
$root = Join-Path $PSScriptRoot 'SAD/niosv-stereo-block-matching-accelerator'
if (-not $Output) { $Output = Join-Path $root ("build/board-{0}" -f (Get-Date -Format 'yyyyMMdd-HHmmss-fff')) }
if (Test-Path -LiteralPath $Output) { throw "Use a fresh output directory: $Output" }
if ($Manifest -and -not $Profile) { throw '-Manifest requires one explicit -Profile.' }
if ($Reference -and -not $Manifest) { throw '-Reference requires -Manifest.' }
if ($Depth8 -and (-not $Manifest -or $Reference)) { throw '-Depth8 requires a calibrated -Manifest and cannot use raw disparity -Reference files.' }
$names = if ($Profile) { @($Profile) } else { @('sad2-vga','sad2-1080p') }
$paths = @{}
foreach ($name in $names) {
    if ($name -notmatch '^sad2-[a-z0-9-]+$') { throw 'Choose a named sad2-* registry entry.' }
    if ($Images) { $paths[$name] = (Resolve-Path -LiteralPath (Join-Path $Images $name)).Path }
    else {
        $tmp = [IO.Path]::GetTempFileName()
        try {
            & $Python "$root/scripts/prepare_sad02.py" $name --destination $tmp
            if ($LASTEXITCODE -ne 0) { throw "Could not prepare $name. No programming attempted." }
            $paths[$name] = (Get-Content -LiteralPath $tmp -Raw -Encoding UTF8).Trim()
        } finally { Remove-Item -LiteralPath $tmp -ErrorAction SilentlyContinue }
    }
    # Check both bundles before programming the first; never silently substitute VGA, SAD1 or a mock.
    $check = @("$root/host/windows/sad02_board.py", 'check', $name, $paths[$name], '--profile', $name)
    if ($Manifest) { $check += @('--manifest', $Manifest) }
    & $Python @check
    if ($LASTEXITCODE -ne 0) { throw "Invalid $name image bundle." }
}
if ($PrepareOnly) { $paths.GetEnumerator() | Format-Table -AutoSize; return }
foreach ($name in $names) {
    $params = @{ Mode=$name; ImageDir=$paths[$name]; ProfileName=$name; Output=(Join-Path $Output $name); Python=$Python }
    if ($Manifest) { $params.Manifest=$Manifest }
    if ($Depth8) { $params.Depth8=$true; $params.MetresPerCode=$MetresPerCode }
    if ($Reference) { $params.Reference=$Reference }
    & "$root/scripts/run_sad02_board.ps1" @params
}

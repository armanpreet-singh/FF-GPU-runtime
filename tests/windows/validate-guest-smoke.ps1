[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "../..")).Path
$smokePath = Join-Path $repoRoot "scripts/windows/ff-gpu-guest-smoke.ps1"
$manifestPath = Join-Path $repoRoot "docs/ff-gpu-runtime/GUEST_IMAGE_MANIFEST.example.json"
if (-not (Test-Path -LiteralPath $smokePath -PathType Leaf)) { throw "Guest smoke script is missing." }
if (-not (Test-Path -LiteralPath $manifestPath -PathType Leaf)) { throw "Guest manifest example is missing." }

$tokens = $null
$parseErrors = $null
$ast = [System.Management.Automation.Language.Parser]::ParseFile($smokePath,[ref]$tokens,[ref]$parseErrors)
if ($parseErrors.Count -gt 0) {
    $details = $parseErrors | ForEach-Object { $_.Message }
    throw "Guest smoke PowerShell parse failed: $($details -join '; ')"
}
$parameters = @($ast.ParamBlock.Parameters | ForEach-Object { $_.Name.VariablePath.UserPath })
foreach ($required in @("QemuPath","QemuImgPath","GuestDiskPath","GuestManifestPath","AdbPath")) {
    if ($parameters -notcontains $required) { throw "Missing required script parameter: $required" }
}
$source = Get-Content -LiteralPath $smokePath -Raw
if ($source -match "(?i)\b(Invoke-WebRequest|Start-BitsTransfer|curl\.exe)\b") {
    throw "Guest smoke script must not download guest images or dependencies."
}
$m = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
foreach ($required in @("schemaVersion","name","sourceUrl","version","license","androidRelease","apiLevel","abi","imageFormat","diskInterface","sha256","adbTcpPort","bootMode")) {
    if ($null -eq $m.PSObject.Properties[$required]) { throw "Manifest example missing field: $required" }
}
if ([int]$m.schemaVersion -ne 1) { throw "Manifest example schema version must be 1." }
Write-Host "Guest smoke script parses; required inputs and manifest fields are present."
Write-Host "No guest image is downloaded or executed by this validation."

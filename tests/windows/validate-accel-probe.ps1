[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "../..")).Path
$probePath = Join-Path $repoRoot "scripts/windows/ff-gpu-accel-probe.ps1"
if (-not (Test-Path -LiteralPath $probePath -PathType Leaf)) {
    throw "QEMU accelerator probe script is missing."
}
$tokens = $null
$parseErrors = $null
$ast = [System.Management.Automation.Language.Parser]::ParseFile($probePath,[ref]$tokens,[ref]$parseErrors)
if ($parseErrors.Count -gt 0) {
    $details = $parseErrors | ForEach-Object { $_.Message }
    throw "Accelerator probe PowerShell parse failed: $($details -join '; ')"
}
$parameters = @($ast.ParamBlock.Parameters | ForEach-Object { $_.Name.VariablePath.UserPath })
foreach ($required in @("QemuPath","Acceleration","RuntimeLibraryDirectory","OutputDirectory","TimeoutSeconds")) {
    if ($parameters -notcontains $required) {
        throw "Accelerator probe is missing parameter: $required"
    }
}
$source = Get-Content -LiteralPath $probePath -Raw
foreach ($requiredToken in @("-accel","-qmp","stdio","qmp_capabilities","quit","WaitForExit","QemuExitCode")) {
    if (-not $source.Contains($requiredToken)) {
        throw "Accelerator probe is missing QMP/accelerator contract token: $requiredToken"
    }
}
if ($source -match "(?i)\b(Invoke-WebRequest|Start-BitsTransfer|curl\.exe)\b") {
    throw "Accelerator probe must not download dependencies."
}
Write-Host "Accelerator probe script parses and exposes the expected QMP/exit-code contract."
Write-Host "No QEMU process or WHPX accelerator is started by this CI validation."

[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$QemuPath,
    [string]$QemuImgPath,
    [string]$RuntimeLibraryDirectory,
    [string]$OutputDirectory = ".\ff-gpu-preflight"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
if ($env:OS -ne "Windows_NT") { throw "This preflight is intended for Windows hosts." }

function Resolve-RequiredFile {
    param([string]$Path, [string]$Label)
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { throw "$Label was not found: $Path" }
    return (Resolve-Path -LiteralPath $Path).Path
}

function Resolve-RequiredDirectory {
    param([string]$Path, [string]$Label)
    if (-not (Test-Path -LiteralPath $Path -PathType Container)) { throw "$Label was not found: $Path" }
    return (Resolve-Path -LiteralPath $Path).Path
}

function Invoke-Probe {
    param([string]$Name, [string]$Executable, [string[]]$Arguments, [bool]$Required = $false)

    $process = $null
    $stdoutText = ""
    $stderrText = ""
    $code = 9009

    try {
        # Capture native stdout/stderr through .NET rather than PowerShell's
        # 2>&1 error stream. QEMU can write normal help/version text to stderr;
        # with ErrorActionPreference=Stop that can throw on a successful exit.
        $startInfo = [System.Diagnostics.ProcessStartInfo]::new()
        $startInfo.FileName = $Executable
        $startInfo.WorkingDirectory = (Get-Location).Path
        $startInfo.UseShellExecute = $false
        $startInfo.CreateNoWindow = $true
        $startInfo.RedirectStandardOutput = $true
        $startInfo.RedirectStandardError = $true

        foreach ($argument in $Arguments) {
            [void]$startInfo.ArgumentList.Add([string]$argument)
        }

        $process = [System.Diagnostics.Process]::new()
        $process.StartInfo = $startInfo
        if (-not $process.Start()) {
            throw "Unable to start executable: $Executable"
        }

        # Drain both pipes asynchronously to avoid deadlocks on long help output.
        $stdoutTask = $process.StandardOutput.ReadToEndAsync()
        $stderrTask = $process.StandardError.ReadToEndAsync()
        $process.WaitForExit()
        $stdoutText = $stdoutTask.GetAwaiter().GetResult()
        $stderrText = $stderrTask.GetAwaiter().GetResult()
        $code = $process.ExitCode
    }
    catch {
        $stderrText = [string]::Concat($stderrText, $_.Exception.ToString())
        $code = 9009
    }
    finally {
        if ($null -ne $process) {
            $process.Dispose()
        }
    }

    $stdoutLog = "$Name.stdout.txt"
    $stderrLog = "$Name.stderr.txt"
    $log = "$Name.txt"
    [System.IO.File]::WriteAllText((Join-Path $script:OutDir $stdoutLog), $stdoutText, [System.Text.UTF8Encoding]::new($false))
    [System.IO.File]::WriteAllText((Join-Path $script:OutDir $stderrLog), $stderrText, [System.Text.UTF8Encoding]::new($false))

    $sections = @()
    if (-not [string]::IsNullOrEmpty($stdoutText)) {
        $sections += "[stdout]"
        $sections += $stdoutText.TrimEnd()
    }
    if (-not [string]::IsNullOrEmpty($stderrText)) {
        $sections += "[stderr]"
        $sections += $stderrText.TrimEnd()
    }
    $body = [string]::Join([Environment]::NewLine, [string[]]$sections)
    [System.IO.File]::WriteAllText((Join-Path $script:OutDir $log), $body, [System.Text.UTF8Encoding]::new($false))
    $lines = @($body -split "\r?\n")

    $failureHint = $null
    if ($code -eq -1073741515) {
        $failureHint = "Windows loader status 0xC0000135 (STATUS_DLL_NOT_FOUND): add the QEMU runtime DLL directory to PATH or pass -RuntimeLibraryDirectory."
    }

    return [pscustomobject]@{
        Name = $Name
        Executable = $Executable
        Arguments = $Arguments
        ExitCode = $code
        Required = $Required
        Passed = ($code -eq 0)
        LogFile = $log
        StdoutLogFile = $stdoutLog
        StderrLogFile = $stderrLog
        FailureHint = $failureHint
        OutputExcerpt = [string]::Join([Environment]::NewLine, [string[]]@($lines | Select-Object -First 24))
    }
}

$runtimeDllDirectory = $null
if (-not [string]::IsNullOrWhiteSpace($RuntimeLibraryDirectory)) {
    $runtimeDllDirectory = Resolve-RequiredDirectory -Path $RuntimeLibraryDirectory -Label "Runtime DLL directory"
    $pathEntries = @($env:Path -split [System.IO.Path]::PathSeparator)
    $alreadyInPath = @($pathEntries | Where-Object { $_.Trim().TrimEnd('\') -ieq $runtimeDllDirectory.TrimEnd('\') })
    if ($alreadyInPath.Count -eq 0) {
        $env:Path = "$runtimeDllDirectory$([System.IO.Path]::PathSeparator)$env:Path"
    }
}

$qemu = Resolve-RequiredFile -Path $QemuPath -Label "QEMU executable"
$qemuImg = $null
if (-not [string]::IsNullOrWhiteSpace($QemuImgPath)) {
    $qemuImg = Resolve-RequiredFile -Path $QemuImgPath -Label "qemu-img executable"
}
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
$script:OutDir = (Resolve-Path -LiteralPath $OutputDirectory).Path

$qemuItem = Get-Item -LiteralPath $qemu
$qemuHash = (Get-FileHash -LiteralPath $qemu -Algorithm SHA256).Hash

$probes = @()
$probes += Invoke-Probe -Name "qemu-version" -Executable $qemu -Arguments @("--version") -Required $true
$probes += Invoke-Probe -Name "machine-help" -Executable $qemu -Arguments @("-machine", "help") -Required $true
$probes += Invoke-Probe -Name "accelerator-help" -Executable $qemu -Arguments @("-accel", "help")
$probes += Invoke-Probe -Name "display-help" -Executable $qemu -Arguments @("-display", "help")
if ($null -ne $qemuImg) {
    $probes += Invoke-Probe -Name "qemu-img-version" -Executable $qemuImg -Arguments @("--version") -Required $true
}

$osInfo = $null
$computerInfo = $null
$cpuInfo = @()
$gpuInfo = @()
$warnings = @()
try { $osInfo = Get-CimInstance Win32_OperatingSystem -ErrorAction Stop | Select-Object Caption, Version, BuildNumber, OSArchitecture }
catch { $warnings += "OS inventory unavailable: $($_.Exception.Message)" }
try { $computerInfo = Get-CimInstance Win32_ComputerSystem -ErrorAction Stop | Select-Object Manufacturer, Model, HypervisorPresent, TotalPhysicalMemory }
catch { $warnings += "Computer inventory unavailable: $($_.Exception.Message)" }
try { $cpuInfo = @(Get-CimInstance Win32_Processor -ErrorAction Stop | Select-Object Name, Manufacturer, NumberOfCores, NumberOfLogicalProcessors, VirtualizationFirmwareEnabled, VMMonitorModeExtensions) }
catch { $warnings += "CPU inventory unavailable: $($_.Exception.Message)" }
try { $gpuInfo = @(Get-CimInstance Win32_VideoController -ErrorAction Stop | Select-Object Name, DriverVersion, DriverDate, VideoProcessor, PNPDeviceID, AdapterRAM) }
catch { $warnings += "Display-adapter inventory unavailable: $($_.Exception.Message)" }

$accel = $probes | Where-Object Name -eq "accelerator-help" | Select-Object -First 1
$whpx = $false
if ($null -ne $accel) {
    $accelLog = Join-Path $script:OutDir $accel.LogFile
    if (Test-Path -LiteralPath $accelLog) {
        $whpx = [bool](Get-Content -LiteralPath $accelLog -Raw | Select-String -Pattern "(?i)\bwhpx\b")
    }
}

$failures = @($probes | Where-Object { $_.Required -and -not $_.Passed })
$report = [ordered]@{
    SchemaVersion = 1
    GeneratedAtUtc = (Get-Date).ToUniversalTime().ToString("o")
    Host = [ordered]@{
        OS = $osInfo
        Computer = $computerInfo
        Processor = $cpuInfo
        DisplayAdapters = $gpuInfo
        ProcessorArchitecture = $env:PROCESSOR_ARCHITECTURE
        PowerShellVersion = $PSVersionTable.PSVersion.ToString()
    }
    Qemu = [ordered]@{
        Path = $qemu
        FileLength = $qemuItem.Length
        LastWriteTimeUtc = $qemuItem.LastWriteTimeUtc.ToString("o")
        Sha256 = $qemuHash
        QemuImgPath = $qemuImg
        RuntimeLibraryDirectory = $runtimeDllDirectory
        WhpxListedByQemu = $whpx
    }
    Probes = @($probes)
    InventoryWarnings = @($warnings)
    RequiredProbeFailures = @($failures | ForEach-Object Name)
    Interpretation = "This report verifies executable startup and command-line introspection only. WHPX being listed does not prove that hardware acceleration initializes. WMI display-adapter names do not prove which GPU rendered a frame. No Android guest or game was launched."
}
$json = $report | ConvertTo-Json -Depth 8
[System.IO.File]::WriteAllText((Join-Path $script:OutDir "summary.json"), $json, [System.Text.UTF8Encoding]::new($false))

$md = @(
    "# FF-GPU Runtime — Windows Preflight",
    "",
    "- Generated (UTC): $($report.GeneratedAtUtc)",
    "- QEMU: $qemu",
    "- QEMU SHA-256: $qemuHash",
    "- WHPX listed by QEMU: $whpx",
    "",
    "Host OS/CPU/display inventory is in summary.json.",
    "",
    "| Probe | Exit code | Required | Result | Logs | Failure hint |",
    "| --- | ---: | --- | --- | --- |"
)
foreach ($p in $probes) {
    $state = if ($p.Passed) { "PASS" } else { "WARN/FAIL" }
    $required = if ($p.Required) { "yes" } else { "no" }
    $md += "| $($p.Name) | $($p.ExitCode) | $required | $state | $($p.LogFile); $($p.StdoutLogFile); $($p.StderrLogFile) | $($p.FailureHint) |"
}
$md += ""
$md += $report.Interpretation
if ($warnings.Count -gt 0) {
    $md += ""
    $md += "Inventory warnings:"
    foreach ($warning in $warnings) { $md += "- $warning" }
}
[System.IO.File]::WriteAllText((Join-Path $script:OutDir "summary.md"), [string]::Join([Environment]::NewLine, [string[]]$md), [System.Text.UTF8Encoding]::new($false))

Write-Host "FF-GPU Windows preflight report: $script:OutDir"
Write-Host "QEMU SHA-256: $qemuHash"
Write-Host "WHPX listed by QEMU: $whpx"
if ($failures.Count -gt 0) {
    [Console]::Error.WriteLine("Required probe(s) failed: $($failures.Name -join ', ')")
    exit 1
}
Write-Host "Required preflight probes passed."
exit 0

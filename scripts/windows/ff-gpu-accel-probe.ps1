[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$QemuPath,
    [ValidateSet("whpx", "tcg")][string]$Acceleration = "whpx",
    [string]$RuntimeLibraryDirectory,
    [string]$OutputDirectory = ".\ff-gpu-accel-probe",
    [ValidateRange(10, 120)][int]$TimeoutSeconds = 30
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
if ($env:OS -ne "Windows_NT") {
    throw "This accelerator probe is intended for Windows hosts."
}

function Resolve-RequiredFile {
    param([string]$Path, [string]$Label)
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        throw "$Label was not found: $Path"
    }
    return (Resolve-Path -LiteralPath $Path).Path
}

function Read-QmpMessage {
    param(
        [System.Diagnostics.Process]$Process,
        [int]$TimeoutMilliseconds
    )

    $readTask = $Process.StandardOutput.ReadLineAsync()
    if (-not $readTask.Wait($TimeoutMilliseconds)) {
        throw "Timed out waiting for a QMP response."
    }
    $line = $readTask.GetAwaiter().GetResult()
    if ($null -eq $line) {
        throw "QEMU closed the QMP stream before completing the handshake."
    }
    [void]$script:QmpTranscript.Add($line)
    try {
        return ($line | ConvertFrom-Json -ErrorAction Stop)
    }
    catch {
        throw "QEMU emitted a non-JSON QMP line: $line"
    }
}

function Read-QmpResponse {
    param(
        [System.Diagnostics.Process]$Process,
        [string]$ExpectedId,
        [int]$TimeoutMilliseconds
    )

    $deadline = [DateTime]::UtcNow.AddMilliseconds($TimeoutMilliseconds)
    while ([DateTime]::UtcNow -lt $deadline) {
        if ($Process.HasExited) {
            throw "QEMU exited while waiting for QMP response '$ExpectedId' (exit $($Process.ExitCode))."
        }
        $remaining = [int][Math]::Max(1, ($deadline - [DateTime]::UtcNow).TotalMilliseconds)
        $message = Read-QmpMessage -Process $Process -TimeoutMilliseconds $remaining
        $idProperty = $message.PSObject.Properties["id"]
        if ($null -ne $idProperty -and [string]$idProperty.Value -eq $ExpectedId) {
            if ($null -ne $message.PSObject.Properties["error"]) {
                throw "QMP command '$ExpectedId' failed: $($message.error | ConvertTo-Json -Compress -Depth 5)"
            }
            return $message
        }
    }
    throw "Timed out waiting for QMP response '$ExpectedId'."
}

$script:QmpTranscript = [System.Collections.Generic.List[string]]::new()
$process = $null
$stderrTask = $null
$stderrText = ""
$report = [ordered]@{
    SchemaVersion = 1
    Status = "failed"
    StartedAtUtc = (Get-Date).ToUniversalTime().ToString("o")
    CompletedAtUtc = $null
    HostOS = $null
    QemuPath = $null
    QemuSha256 = $null
    AccelerationRequested = $Acceleration
    Machine = "q35"
    QmpGreeting = $null
    CapabilityResponse = $null
    QuitResponse = $null
    QemuExitCode = $null
    QemuStderr = $null
    Error = $null
    Interpretation = "A pass proves QEMU initialized the requested accelerator sufficiently to create a minimal q35 machine and complete a QMP handshake. It does not prove graphics rendering, physical GPU selection, Android guest compatibility, or presentation on a display."
}

try {
    New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
    $outDir = (Resolve-Path -LiteralPath $OutputDirectory).Path
    $qemu = Resolve-RequiredFile -Path $QemuPath -Label "QEMU executable"

    if (-not [string]::IsNullOrWhiteSpace($RuntimeLibraryDirectory)) {
        if (-not (Test-Path -LiteralPath $RuntimeLibraryDirectory -PathType Container)) {
            throw "Runtime DLL directory was not found: $RuntimeLibraryDirectory"
        }
        $runtimeDir = (Resolve-Path -LiteralPath $RuntimeLibraryDirectory).Path
        $pathEntries = @($env:Path -split [System.IO.Path]::PathSeparator)
        $alreadyPresent = @($pathEntries | Where-Object { $_.Trim().TrimEnd('\') -ieq $runtimeDir.TrimEnd('\') })
        if ($alreadyPresent.Count -eq 0) {
            $env:Path = "$runtimeDir$([System.IO.Path]::PathSeparator)$env:Path"
        }
    }

    $report.HostOS = (Get-CimInstance Win32_OperatingSystem | Select-Object -First 1 -ExpandProperty Caption)
    $report.QemuPath = $qemu
    $report.QemuSha256 = (Get-FileHash -LiteralPath $qemu -Algorithm SHA256).Hash

    $startInfo = [System.Diagnostics.ProcessStartInfo]::new()
    $startInfo.FileName = $qemu
    $startInfo.WorkingDirectory = (Get-Location).Path
    $startInfo.UseShellExecute = $false
    $startInfo.CreateNoWindow = $true
    $startInfo.RedirectStandardInput = $true
    $startInfo.RedirectStandardOutput = $true
    $startInfo.RedirectStandardError = $true
    $startInfo.StandardInputEncoding = [System.Text.UTF8Encoding]::new($false)
    $startInfo.StandardOutputEncoding = [System.Text.UTF8Encoding]::new($false)

    $arguments = @(
        "-machine", "q35",
        "-accel", $Acceleration,
        "-nodefaults",
        "-no-user-config",
        "-display", "none",
        "-monitor", "none",
        "-S",
        "-qmp", "stdio"
    )
    foreach ($argument in $arguments) {
        [void]$startInfo.ArgumentList.Add([string]$argument)
    }

    $process = [System.Diagnostics.Process]::new()
    $process.StartInfo = $startInfo
    if (-not $process.Start()) {
        throw "Unable to start QEMU with acceleration '$Acceleration'."
    }
    $stderrTask = $process.StandardError.ReadToEndAsync()
    $greeting = Read-QmpMessage -Process $process -TimeoutMilliseconds ($TimeoutSeconds * 1000)
    if ($null -eq $greeting.PSObject.Properties["QMP"]) {
        throw "QEMU did not return the expected QMP greeting. Check qmp.log and qemu.stderr.txt."
    }
    $report.QmpGreeting = $greeting

    $process.StandardInput.WriteLine('{"execute":"qmp_capabilities","id":"ffgpu-capabilities"}')
    $process.StandardInput.Flush()
    $capabilityResponse = Read-QmpResponse -Process $process -ExpectedId "ffgpu-capabilities" -TimeoutMilliseconds ($TimeoutSeconds * 1000)
    if ($null -eq $capabilityResponse.PSObject.Properties["return"]) {
        throw "QMP capability negotiation did not return success."
    }
    $report.CapabilityResponse = $capabilityResponse

    $process.StandardInput.WriteLine('{"execute":"quit","id":"ffgpu-quit"}')
    $process.StandardInput.Flush()
    try {
        $quitResponse = Read-QmpResponse -Process $process -ExpectedId "ffgpu-quit" -TimeoutMilliseconds 5000
        $report.QuitResponse = $quitResponse
    }
    catch {
        # QEMU may close the QMP stream immediately after processing quit.
        if (-not $process.HasExited) {
            throw
        }
    }

    if (-not $process.WaitForExit($TimeoutSeconds * 1000)) {
        throw "QEMU did not exit after the QMP quit command."
    }
    $process.WaitForExit()
    $report.QemuExitCode = $process.ExitCode
    if ($process.ExitCode -ne 0) {
        throw "QEMU exited with code $($process.ExitCode) after QMP shutdown."
    }
    $report.Status = "passed"
}
catch {
    $report.Status = "failed"
    $report.Error = $_.Exception.Message
}
finally {
    if ($null -ne $process) {
        try {
            if (-not $process.HasExited) {
                $process.Kill()
                [void]$process.WaitForExit(10000)
            }
            if ($null -ne $stderrTask -and $stderrTask.IsCompleted) {
                $stderrText = $stderrTask.GetAwaiter().GetResult()
            }
            if ($process.HasExited -and $null -eq $report.QemuExitCode) {
                $report.QemuExitCode = $process.ExitCode
            }
        }
        catch {
            $report.Error = [string]::Concat([string]$report.Error, " Cleanup: ", $_.Exception.Message)
            $report.Status = "failed"
        }
        $process.Dispose()
    }

    $report.QemuStderr = $stderrText
    $report.CompletedAtUtc = (Get-Date).ToUniversalTime().ToString("o")
    if (Test-Path -LiteralPath $OutputDirectory -PathType Container) {
        $resolvedOut = (Resolve-Path -LiteralPath $OutputDirectory).Path
        [IO.File]::WriteAllText((Join-Path $resolvedOut "qmp.log"), [string]::Join([Environment]::NewLine, [string[]]$script:QmpTranscript), [System.Text.UTF8Encoding]::new($false))
        [IO.File]::WriteAllText((Join-Path $resolvedOut "qemu.stderr.txt"), $stderrText, [System.Text.UTF8Encoding]::new($false))
        [IO.File]::WriteAllText((Join-Path $resolvedOut "summary.json"), ($report | ConvertTo-Json -Depth 10), [System.Text.UTF8Encoding]::new($false))
        $markdown = @(
            "# FF-GPU Runtime — QEMU Accelerator Probe",
            "",
            "- Result: $($report.Status)",
            "- Acceleration requested: $Acceleration",
            "- QEMU: $($report.QemuPath)",
            "- QEMU SHA-256: $($report.QemuSha256)",
            "- QMP greeting: $($null -ne $report.QmpGreeting)",
            "- QMP capability negotiation: $($null -ne $report.CapabilityResponse)",
            "- QEMU exit code: $($report.QemuExitCode)",
            "- Error: $($report.Error)",
            "",
            $report.Interpretation
        )
        [IO.File]::WriteAllText((Join-Path $resolvedOut "summary.md"), [string]::Join([Environment]::NewLine, [string[]]$markdown), [System.Text.UTF8Encoding]::new($false))
    }
}

Write-Host "QEMU accelerator probe report: $OutputDirectory"
Write-Host "Acceleration requested: $Acceleration"
Write-Host "Result: $($report.Status)"
if ($report.Status -ne "passed") {
    [Console]::Error.WriteLine("Accelerator probe failed: $($report.Error)")
    exit 1
}
Write-Host "QEMU accelerator initialization and QMP handshake passed."
exit 0

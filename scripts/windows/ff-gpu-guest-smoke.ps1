[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$QemuPath,
    [Parameter(Mandatory = $true)][string]$QemuImgPath,
    [Parameter(Mandatory = $true)][string]$GuestDiskPath,
    [Parameter(Mandatory = $true)][string]$GuestManifestPath,
    [Parameter(Mandatory = $true)][string]$AdbPath,
    [string]$RuntimeLibraryDirectory,
    [string]$OutputDirectory = ".\ff-gpu-guest-smoke",
    [ValidateSet("whpx", "tcg")][string]$Acceleration = "whpx",
    [ValidateSet("q35", "pc")][string]$Machine = "q35",
    [ValidateRange(1024, 32768)][int]$MemoryMiB = 4096,
    [ValidateRange(1, 64)][int]$Vcpus = 4,
    [ValidateRange(30, 900)][int]$AdbTimeoutSeconds = 180,
    [ValidateRange(30, 900)][int]$BootTimeoutSeconds = 240,
    [ValidateRange(1024, 65535)][int]$HostAdbPort = 5555
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
if ($env:OS -ne "Windows_NT") { throw "This script is for Windows hosts." }

function Get-FilePath {
    param([string]$Path, [string]$Label)
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { throw "$Label not found: $Path" }
    return (Resolve-Path -LiteralPath $Path).Path
}

function Invoke-Native {
    param([string]$Executable, [string[]]$Arguments, [int]$TimeoutMs = 15000)
    $p = [System.Diagnostics.Process]::new()
    try {
        $si = [System.Diagnostics.ProcessStartInfo]::new()
        $si.FileName = $Executable
        $si.WorkingDirectory = (Get-Location).Path
        $si.UseShellExecute = $false
        $si.CreateNoWindow = $true
        $si.RedirectStandardOutput = $true
        $si.RedirectStandardError = $true
        foreach ($a in $Arguments) { [void]$si.ArgumentList.Add([string]$a) }
        $p.StartInfo = $si
        if (-not $p.Start()) { throw "Could not start $Executable" }
        $outTask = $p.StandardOutput.ReadToEndAsync()
        $errTask = $p.StandardError.ReadToEndAsync()
        $timedOut = -not $p.WaitForExit($TimeoutMs)
        if ($timedOut) { $p.Kill(); $p.WaitForExit() }
        else { $p.WaitForExit() }
        return [pscustomobject]@{
            ExitCode = if ($timedOut) { 124 } else { $p.ExitCode }
            TimedOut = $timedOut
            StdOut = $outTask.GetAwaiter().GetResult()
            StdErr = $errTask.GetAwaiter().GetResult()
        }
    }
    finally { $p.Dispose() }
}

function Test-LocalPort {
    param([int]$Port)
    $client = [System.Net.Sockets.TcpClient]::new()
    try {
        $ar = $client.BeginConnect("127.0.0.1", $Port, $null, $null)
        if (-not $ar.AsyncWaitHandle.WaitOne(500)) { return $false }
        $client.EndConnect($ar)
        return $client.Connected
    }
    catch { return $false }
    finally { $client.Dispose() }
}

$script:OutDir = $null
$adbLog = [System.Collections.Generic.List[string]]::new()
$qemu = $null
$qemuOutTask = $null
$qemuErrTask = $null
$qemuOut = ""
$qemuErr = ""
$report = [ordered]@{
    SchemaVersion = 1
    Status = "failed"
    StartedAtUtc = (Get-Date).ToUniversalTime().ToString("o")
    CompletedAtUtc = $null
    Qemu = $null
    AccelerationRequested = $Acceleration
    Guest = $null
    AdbEndpoint = "127.0.0.1:$HostAdbPort"
    AdbDeviceDetected = $false
    AndroidBootCompleted = $false
    AndroidProperties = $null
    Error = $null
    Interpretation = "This verifies only the supplied guest disk boot and ADB properties. It does not prove WHPX initialization, GPU rendering, physical adapter selection or application compatibility."
}

try {
    New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
    $script:OutDir = (Resolve-Path -LiteralPath $OutputDirectory).Path

    $qemuPathResolved = Get-FilePath $QemuPath "QEMU executable"
    $qemuImgResolved = Get-FilePath $QemuImgPath "qemu-img executable"
    $diskPathResolved = Get-FilePath $GuestDiskPath "Android guest disk"
    $manifestPathResolved = Get-FilePath $GuestManifestPath "Guest manifest"
    $adbPathResolved = Get-FilePath $AdbPath "ADB executable"

    if (-not [string]::IsNullOrWhiteSpace($RuntimeLibraryDirectory)) {
        if (-not (Test-Path -LiteralPath $RuntimeLibraryDirectory -PathType Container)) {
            throw "Runtime DLL directory not found: $RuntimeLibraryDirectory"
        }
        $runtimeDir = (Resolve-Path -LiteralPath $RuntimeLibraryDirectory).Path
        $env:Path = "$runtimeDir$([IO.Path]::PathSeparator)$env:Path"
    }

    $m = Get-Content -LiteralPath $manifestPathResolved -Raw | ConvertFrom-Json
    $required = @("schemaVersion","name","sourceUrl","version","license","androidRelease","apiLevel","abi","imageFormat","diskInterface","sha256","adbTcpPort","bootMode")
    foreach ($field in $required) {
        if ($null -eq $m.PSObject.Properties[$field]) { throw "Guest manifest missing field: $field" }
    }
    if ([int]$m.schemaVersion -ne 1) { throw "Unsupported guest manifest schema." }
    foreach ($field in @("name","version","license","androidRelease")) {
        if ([string]::IsNullOrWhiteSpace([string]$m.$field) -or [string]$m.$field -match "^REPLACE") {
            throw "Complete guest manifest field '$field' before testing."
        }
    }
    $source = $null
    if (-not [Uri]::TryCreate([string]$m.sourceUrl,[UriKind]::Absolute,[ref]$source) -or $source.Scheme -ne "https") {
        throw "Guest sourceUrl must be HTTPS."
    }
    if ([int]$m.apiLevel -lt 1) { throw "Manifest apiLevel must be positive." }
    if ([string]$m.abi -ne "x86_64") { throw "The configured QEMU target requires ABI x86_64." }
    if ([string]$m.imageFormat -notin @("raw","qcow2")) { throw "imageFormat must be raw or qcow2." }
    if ([string]$m.diskInterface -notin @("ide","virtio")) { throw "diskInterface must be ide or virtio." }
    if ([string]$m.bootMode -ne "disk") { throw "This harness supports bootable disks, not installer ISOs." }
    $guestPort = [int]$m.adbTcpPort
    if ($guestPort -lt 1 -or $guestPort -gt 65535) { throw "adbTcpPort is out of range." }
    $expectedHash = ([string]$m.sha256).Trim().ToUpperInvariant()
    if ($expectedHash -notmatch "^[A-F0-9]{64}$") { throw "Manifest sha256 must be 64 hexadecimal characters." }

    $diskHash = (Get-FileHash -LiteralPath $diskPathResolved -Algorithm SHA256).Hash
    if ($diskHash -ne $expectedHash) { throw "Guest SHA-256 mismatch. Expected $expectedHash; observed $diskHash." }

    $overlay = Join-Path $script:OutDir ("guest-overlay-{0}.qcow2" -f (Get-Date -Format "yyyyMMdd-HHmmss-fff"))
    $overlayResult = Invoke-Native $qemuImgResolved @("create","-f","qcow2","-F",[string]$m.imageFormat,"-b",$diskPathResolved,$overlay) 60000
    [IO.File]::WriteAllText((Join-Path $script:OutDir "qemu-img-overlay.log"),$overlayResult.StdOut + [Environment]::NewLine + $overlayResult.StdErr)
    if ($overlayResult.ExitCode -ne 0 -or -not (Test-Path -LiteralPath $overlay -PathType Leaf)) {
        throw "Could not create disposable qcow2 overlay; inspect qemu-img-overlay.log."
    }

    $report.Guest = [ordered]@{
        Name = [string]$m.name
        SourceUrl = [string]$m.sourceUrl
        Version = [string]$m.version
        License = [string]$m.license
        AndroidReleaseExpected = [string]$m.androidRelease
        ApiLevelExpected = [int]$m.apiLevel
        AbiExpected = [string]$m.abi
        DiskFormat = [string]$m.imageFormat
        DiskInterface = [string]$m.diskInterface
        DiskSha256 = $diskHash
        OverlayPath = $overlay
    }

    $netdev = "user,id=net0,hostfwd=tcp:127.0.0.1:$HostAdbPort-:$guestPort"
    $drive = "file=$overlay,format=qcow2,if=$([string]$m.diskInterface)"
    $serial = "file:$(Join-Path $script:OutDir 'guest-serial.log')"
    $qemuArgs = @("-machine",$Machine,"-accel",$Acceleration,"-m",[string]$MemoryMiB,"-smp",[string]$Vcpus,
        "-boot","c","-drive",$drive,"-netdev",$netdev,"-device","e1000,netdev=net0",
        "-display","none","-serial",$serial,"-monitor","none","-no-reboot")
    $report.Qemu = [ordered]@{
        Path = $qemuPathResolved
        Sha256 = (Get-FileHash -LiteralPath $qemuPathResolved -Algorithm SHA256).Hash
        QemuImgPath = $qemuImgResolved
        Machine = $Machine
        MemoryMiB = $MemoryMiB
        Vcpus = $Vcpus
        Arguments = $qemuArgs
        Pid = $null
        ExitCode = $null
    }

    if (Test-LocalPort $HostAdbPort) {
        throw "Host ADB port $HostAdbPort is already in use. Choose another -HostAdbPort value."
    }

    $si = [System.Diagnostics.ProcessStartInfo]::new()
    $si.FileName = $qemuPathResolved
    $si.WorkingDirectory = (Get-Location).Path
    $si.UseShellExecute = $false
    $si.CreateNoWindow = $true
    $si.RedirectStandardOutput = $true
    $si.RedirectStandardError = $true
    foreach ($a in $qemuArgs) { [void]$si.ArgumentList.Add([string]$a) }
    $qemu = [System.Diagnostics.Process]::new()
    $qemu.StartInfo = $si
    if (-not $qemu.Start()) { throw "Could not start QEMU." }
    $report.Qemu.Pid = $qemu.Id
    $qemuOutTask = $qemu.StandardOutput.ReadToEndAsync()
    $qemuErrTask = $qemu.StandardError.ReadToEndAsync()

    $portReady = $false
    $deadline = [DateTime]::UtcNow.AddSeconds($AdbTimeoutSeconds)
    while ([DateTime]::UtcNow -lt $deadline) {
        if ($qemu.HasExited) { throw "QEMU exited before the forwarded ADB port became available. Inspect QEMU and serial logs." }
        if (Test-LocalPort $HostAdbPort) { $portReady = $true; break }
        Start-Sleep -Seconds 1
    }
    if (-not $portReady) { throw "Timed out waiting for forwarded ADB port. Ensure guest adbd listens on TCP $guestPort." }

    $endpoint = "127.0.0.1:$HostAdbPort"
    $connect = Invoke-Native $adbPathResolved @("connect",$endpoint) 15000
    [void]$adbLog.Add("adb connect $endpoint")
    [void]$adbLog.Add($connect.StdOut)
    [void]$adbLog.Add($connect.StdErr)

    $deviceSeen = $false
    $deviceDeadline = [DateTime]::UtcNow.AddSeconds(30)
    $endpointPattern = [Regex]::Escape($endpoint)
    $devicePoll = 0
    while ([DateTime]::UtcNow -lt $deviceDeadline) {
        if ($qemu.HasExited) { throw "QEMU exited while waiting for ADB device enumeration." }
        if (($devicePoll % 3) -eq 0) {
            $retryConnect = Invoke-Native $adbPathResolved @("connect",$endpoint) 15000
            [void]$adbLog.Add("adb connect retry: $($retryConnect.StdOut.Trim()) $($retryConnect.StdErr.Trim())")
        }
        $devices = Invoke-Native $adbPathResolved @("devices","-l") 15000
        [void]$adbLog.Add($devices.StdOut)
        [void]$adbLog.Add($devices.StdErr)
        if ($devices.ExitCode -eq 0 -and $devices.StdOut -match "(?m)^$endpointPattern\s+device\b") { $deviceSeen = $true; break }
        $devicePoll++
        Start-Sleep -Seconds 2
    }
    if (-not $deviceSeen) { throw "ADB did not report $endpoint as a device. Configure adbd for TCP port $guestPort in the supplied guest image." }
    $report.AdbDeviceDetected = $true

    $booted = $false
    $bootDeadline = [DateTime]::UtcNow.AddSeconds($BootTimeoutSeconds)
    while ([DateTime]::UtcNow -lt $bootDeadline) {
        if ($qemu.HasExited) { throw "QEMU exited before sys.boot_completed became 1." }
        $boot = Invoke-Native $adbPathResolved @("-s",$endpoint,"shell","getprop","sys.boot_completed") 15000
        [void]$adbLog.Add($boot.StdOut)
        if ($boot.ExitCode -eq 0 -and $boot.StdOut.Trim() -eq "1") { $booted = $true; break }
        Start-Sleep -Seconds 2
    }
    if (-not $booted) { throw "Android did not report sys.boot_completed=1 before timeout." }
    $report.AndroidBootCompleted = $true

    $properties = [ordered]@{}
    foreach ($property in @("ro.build.version.release","ro.build.version.sdk","ro.product.cpu.abi","ro.build.fingerprint")) {
        $value = Invoke-Native $adbPathResolved @("-s",$endpoint,"shell","getprop",$property) 15000
        if ($value.ExitCode -ne 0) { throw "Could not read Android property $property." }
        $properties[$property] = $value.StdOut.Trim()
        [void]$adbLog.Add("$property=$($value.StdOut.Trim())")
    }
    if ([string]$properties["ro.build.version.release"] -ne [string]$m.androidRelease) { throw "Android release does not match the manifest." }
    if ([string]$properties["ro.build.version.sdk"] -ne [string]$m.apiLevel) { throw "Android API level does not match the manifest." }
    if ([string]$properties["ro.product.cpu.abi"] -ne [string]$m.abi) { throw "Guest ABI does not match the manifest." }
    if ([string]::IsNullOrWhiteSpace([string]$properties["ro.build.fingerprint"])) { throw "Guest build fingerprint is empty." }
    $report.AndroidProperties = $properties
    $report.Status = "passed"
}
catch {
    $report.Status = "failed"
    $report.Error = $_.Exception.Message
}
finally {
    if ($null -ne $qemu) {
        try {
            if (-not $qemu.HasExited) { $qemu.Kill(); [void]$qemu.WaitForExit(10000) }
            if ($qemu.HasExited) { $report.Qemu.ExitCode = $qemu.ExitCode }
        }
        catch { $report.Error = "QEMU cleanup failed: $($_.Exception.Message)"; $report.Status = "failed" }
        if ($null -ne $qemuOutTask -and $qemuOutTask.IsCompleted) { $qemuOut = $qemuOutTask.GetAwaiter().GetResult() }
        if ($null -ne $qemuErrTask -and $qemuErrTask.IsCompleted) { $qemuErr = $qemuErrTask.GetAwaiter().GetResult() }
        $qemu.Dispose()
    }

    if ($null -ne $script:OutDir) {
        [IO.File]::WriteAllText((Join-Path $script:OutDir "qemu.stdout.txt"),$qemuOut)
        [IO.File]::WriteAllText((Join-Path $script:OutDir "qemu.stderr.txt"),$qemuErr)
        [IO.File]::WriteAllText((Join-Path $script:OutDir "adb.log"),[string]::Join([Environment]::NewLine,[string[]]$adbLog))
        $report.CompletedAtUtc = (Get-Date).ToUniversalTime().ToString("o")
        $json = $report | ConvertTo-Json -Depth 10
        [IO.File]::WriteAllText((Join-Path $script:OutDir "summary.json"),$json)
        $md = @("# Android Guest Smoke Test","","Result: $($report.Status)","Error: $($report.Error)","","$($report.Interpretation)")
        [IO.File]::WriteAllText((Join-Path $script:OutDir "summary.md"),[string]::Join([Environment]::NewLine,[string[]]$md))
    }
}

Write-Host "Android guest smoke report: $script:OutDir"
Write-Host "Result: $($report.Status)"
if ($report.Status -ne "passed") {
    [Console]::Error.WriteLine("Guest smoke failed: $($report.Error)")
    exit 1
}
Write-Host "Android boot and ADB property checks passed."
exit 0

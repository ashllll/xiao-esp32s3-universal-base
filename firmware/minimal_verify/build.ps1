<#
.SYNOPSIS
    Windows-safe ESP-IDF build, flash, monitor, and host-test wrapper for
    XIAO ESP32-S3 Universal Baseboard v14.1 minimal verification firmware.

.DESCRIPTION
    1. Automatically activates ESP-IDF (from $env:IDF_PATH, -IdfProfile, or eim_idf.json).
    2. Works around Windows Python 3.13 + GCC spec-file ANSI codepage bugs when
       the repository path contains non-ASCII characters by syncing source files
       into a short ASCII staging workspace under $env:LOCALAPPDATA (preserving
       incremental Ninja/ccache build speed and keeping the repo clean).
    3. Never hardcodes machine-specific user paths.
#>
[CmdletBinding()]
param(
    [ValidateSet("build", "size", "flash", "monitor", "flash-monitor", "fullclean", "test")]
    [string]$Action = "build",
    [string]$Port = "",
    [string]$IdfProfile = ""
)

$ErrorActionPreference = "Stop"
$ProjectDir = Split-Path -Parent $MyInvocation.MyCommand.Path

function Resolve-IdfProfile {
    param([string]$ExplicitPath)
    if ($ExplicitPath) {
        if (-not (Test-Path $ExplicitPath)) {
            throw "Specified IdfProfile not found: $ExplicitPath"
        }
        return $ExplicitPath
    }
    if ($env:IDF_PROFILE -and (Test-Path $env:IDF_PROFILE)) {
        return $env:IDF_PROFILE
    }
    $eimJsonCandidates = @(
        (Join-Path $env:SystemDrive "Espressif\tools\eim_idf.json"),
        (Join-Path $env:USERPROFILE ".espressif\tools\eim_idf.json")
    )
    foreach ($candidate in $eimJsonCandidates) {
        if (Test-Path $candidate) {
            try {
                $cfg = Get-Content $candidate -Raw | ConvertFrom-Json
                $selected = $cfg.idfInstalled | Where-Object { $_.id -eq $cfg.idfSelectedId } | Select-Object -First 1
                if (-not $selected) {
                    $selected = $cfg.idfInstalled | Select-Object -First 1
                }
                if ($selected -and $selected.activationScript -and (Test-Path $selected.activationScript)) {
                    return $selected.activationScript
                }
            } catch {
                # Fall through to next candidate
            }
        }
    }
    return $null
}

if ($Action -eq "test") {
    Write-Host "==> Running hardware contract verifier..."
    python (Join-Path $ProjectDir "tests\verify_hw_contract.py")
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    $vsDevCmd = $null
    if (Test-Path $vswhere) {
        $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($vsPath) {
            $cand = Join-Path $vsPath "Common7\Tools\VsDevCmd.bat"
            if (Test-Path $cand) { $vsDevCmd = $cand }
        }
    }
    if (-not $vsDevCmd) {
        Write-Warning "MSVC BuildTools not detected via vswhere; skipping native C codec test compilation."
        exit 0
    }

    $tmpOut = Join-Path $env:TEMP "xiao-base-host-test"
    New-Item -ItemType Directory -Force -Path $tmpOut | Out-Null
    $exePath = Join-Path $tmpOut "test_codecs.exe"
    $cmdLine = "`"$vsDevCmd`" -arch=amd64 >nul && cl /nologo /W4 /WX /utf-8 " +
        "/I `"$ProjectDir\components\base_board\include`" " +
        "/I `"$ProjectDir\components\tmp102\include`" " +
        "/I `"$ProjectDir\components\max17260\include`" " +
        "`"$ProjectDir\tests\test_codecs.c`" " +
        "`"$ProjectDir\components\tmp102\tmp102_codec.c`" " +
        "`"$ProjectDir\components\max17260\max17260_codec.c`" " +
        "`"/Fe:$exePath`" `"/Fo:$tmpOut\\`" && `"$exePath`""
    Write-Host "==> Compiling and running host C codec tests (MSVC /W4 /WX)..."
    cmd /c $cmdLine
    exit $LASTEXITCODE
}

if (-not (Get-Command idf.py -ErrorAction SilentlyContinue)) {
    $profilePath = Resolve-IdfProfile -ExplicitPath $IdfProfile
    if ($profilePath) {
        . $profilePath | Out-Null
    } elseif ($env:IDF_PATH -and (Test-Path (Join-Path $env:IDF_PATH "export.ps1"))) {
        . (Join-Path $env:IDF_PATH "export.ps1") | Out-Null
    } else {
        throw "ESP-IDF environment not found. Pass -IdfProfile or activate ESP-IDF first."
    }
}

if (-not (Get-Command xtensa-esp32s3-elf-gcc -ErrorAction SilentlyContinue)) {
    throw "xtensa-esp32s3-elf-gcc not found in PATH. Repair ESP-IDF xtensa-esp-elf toolchain first."
}

$workDir = $ProjectDir
$needsAsciiWorkaround = ($ProjectDir -match "[^\x00-\x7F]")

if ($needsAsciiWorkaround) {
    $stageRoot = if ($env:LOCALAPPDATA) { $env:LOCALAPPDATA } else { $env:TEMP }
    $workDir = Join-Path $stageRoot "xiao-base-v141-fw"
    if ($Action -eq "fullclean") {
        if (Test-Path $workDir) {
            Remove-Item -Recurse -Force $workDir
            Write-Host "==> Cleaned ASCII staging workspace: $workDir"
        }
        exit 0
    }
    New-Item -ItemType Directory -Force -Path $workDir | Out-Null
    # Sync source tree (excluding build/sdkconfig/tests) while preserving timestamps for fast incremental builds
    $null = robocopy "$ProjectDir" "$workDir" /MIR /XD build managed_components tests .git /XF sdkconfig sdkconfig.old build.ps1 README.md /NFL /NDL /NJH /NJS /NP
    if ($LASTEXITCODE -ge 8) {
        throw "robocopy staging sync failed with exit code $LASTEXITCODE"
    }
    $LASTEXITCODE = 0
    Write-Host "==> Synced non-ASCII project to ASCII staging workspace: $workDir"
}

Push-Location $workDir
try {
    $portArgs = @()
    if ($Port) {
        $portArgs = @("-p", $Port)
    }

    switch ($Action) {
        "fullclean" {
            idf.py fullclean
            if (Test-Path "sdkconfig") { Remove-Item -Force "sdkconfig" }
        }
        "build" {
            if (-not (Test-Path "sdkconfig")) {
                idf.py set-target esp32s3
                if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
            }
            idf.py build
        }
        "size" {
            idf.py size
        }
        "flash" {
            if (-not $Port) { throw "Specify -Port COMx for flash." }
            idf.py @portArgs flash
        }
        "monitor" {
            if (-not $Port) { throw "Specify -Port COMx for monitor." }
            idf.py @portArgs monitor
        }
        "flash-monitor" {
            if (-not $Port) { throw "Specify -Port COMx for flash-monitor." }
            idf.py @portArgs flash monitor
        }
    }
    exit $LASTEXITCODE
} finally {
    Pop-Location
}

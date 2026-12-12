#Requires -Version 7.2
<#
.SYNOPSIS
Build a Sherlock sketch for the Mega 2560 and retain the full CLI output.
.EXAMPLE
.\Tools\Compile-Arduino.ps1 -SketchPath .\Arduino\Movement_Baseline\Movement_Baseline.ino
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory, Position = 0)]
    [ValidateNotNullOrEmpty()]
    [string]$SketchPath
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$target = 'arduino:avr:mega:cpu=atmega2560'
# LOCALAPPDATA can point at a sandbox instead of the existing IDE installation.
$local = Join-Path $env:USERPROFILE 'AppData\Local'
$cli = Join-Path $local 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
$config = Join-Path $env:USERPROFILE '.arduinoIDE\arduino-cli.yaml'
$data = Join-Path $local 'Arduino15'
$sketchbook = Join-Path $env:USERPROFILE 'Documents\Arduino'
$settings = @{
    ARDUINO_DIRECTORIES_DATA              = $data
    ARDUINO_DIRECTORIES_DOWNLOADS         = Join-Path $data 'staging'
    ARDUINO_DIRECTORIES_USER              = $sketchbook
    ARDUINO_DIRECTORIES_BUILTIN_LIBRARIES = Join-Path $data 'libraries'
    ARDUINO_UPDATER_ENABLE_NOTIFICATION   = 'false'
}

$previous = @{}
$result = 1
try {
    $sketch = Get-Item -LiteralPath $SketchPath
    if ($sketch.PSIsContainer) {
        $sketch = Get-Item -LiteralPath (Join-Path $sketch.FullName ($sketch.Name + '.ino'))
    }
    if ($sketch -isnot [System.IO.FileInfo] -or $sketch.Extension -ne '.ino' -or
        $sketch.BaseName -ne $sketch.Directory.Name) {
        throw 'Specify the main .ino file or its matching sketch directory.'
    }
    foreach ($path in @($cli, $config, "$data\packages\arduino\hardware\avr",
                        "$data\libraries", "$sketchbook\libraries")) {
        if (-not (Test-Path -LiteralPath $path)) {
            throw "Missing Arduino installation path: $path"
        }
    }
    $logs = Join-Path (Split-Path -Parent $PSScriptRoot) 'Build\Arduino'
    [void][System.IO.Directory]::CreateDirectory($logs)
    $log = Join-Path $logs "$($sketch.BaseName)-$(Get-Date -Format 'yyyyMMdd-HHmmss-fffffff').log"
    Write-Host "Compiling $($sketch.FullName) for $target"
    Write-Host "Compiler log: $log"

    foreach ($key in $settings.Keys) {
        $previous[$key] = [Environment]::GetEnvironmentVariable($key, 'Process')
        [Environment]::SetEnvironmentVariable($key, $settings[$key], 'Process')
    }
    # Use only the compile subcommand. Never forward arbitrary CLI flags.
    $options = @('compile', '--config-file', $config, '--fqbn', $target,
                 '--clean', '--warnings', 'all', '--verbose', '--no-color', $sketch.FullName)
    & $cli @options 2>&1 | ForEach-Object { $_.ToString() } | Tee-Object -FilePath $log
    $result = $LASTEXITCODE
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
} finally {
    foreach ($key in $previous.Keys) {
        # Preserve the distinction between an absent variable and an empty string.
        [Environment]::SetEnvironmentVariable($key, ($previous[$key] ?? [NullString]::Value), 'Process')
    }
}

if ($result -eq 0) {
    Write-Host 'Compilation succeeded.'
} else {
    [Console]::Error.WriteLine("Compilation failed (exit code $result).")
}
exit $result

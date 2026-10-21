param(
    [string]$CliPath = '',
    [string]$BuildPath = ''
)
$ErrorActionPreference = 'Stop'
if (-not $CliPath) {
    $command = Get-Command arduino-cli -ErrorAction SilentlyContinue
    if ($command) { $CliPath = $command.Source }
    else {
        $candidate = Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
        if (Test-Path -LiteralPath $candidate) { $CliPath = $candidate }
        else { throw 'Specify -CliPath for the existing arduino-cli executable. No installation is performed.' }
    }
}
if (-not $BuildPath) { $BuildPath = Join-Path $env:TEMP 'project2-main-aux-build' }
# Arduino copies sketch .cpp files. Keep relative original-source includes valid.
# This reviewed helper uses a checkout path without spaces to avoid nested
# PowerShell -> CLI -> compiler quoting differences. It never moves the checkout.
if ($PSScriptRoot -match '\s') { throw 'Use a checkout path without spaces for this compile-only helper.' }
$includeFlag = '-I' + $PSScriptRoot.Replace('\', '/')
& $CliPath compile --fqbn arduino:avr:mega --build-property ('compiler.cpp.extra_flags=' + $includeFlag) --build-path $BuildPath $PSScriptRoot
if ($LASTEXITCODE -ne 0) { throw "Mega compile failed: $LASTEXITCODE" }
# Deliberately no port selection, upload or device command.

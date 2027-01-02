# Tests that projects made with an older version keep their actions, with the real extension:
#
#   pwsh tests/upgrade/run.ps1 -Extension <Control Map.mfx for the editor>
#
# Needs Visual Studio. The extension cannot be loaded without Fusion's mmfs2.dll, so the script makes a stand-in for it.
param([Parameter(Mandatory)][string]$Extension)
$ErrorActionPreference = "Stop"

$build = New-Item -ItemType Directory -Force "$PSScriptRoot/../../build/upgrade"
$visualStudio = & "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe" -latest -property installationPath
Copy-Item $Extension "$build/Control Map.mfx"
Push-Location $build
function Invoke-Tool([string]$Command) {
	cmd /c "`"$visualStudio\VC\Auxiliary\Build\vcvars32.bat`" >nul && $Command"
	if ($LASTEXITCODE -ne 0) { throw "This did not work: $Command" }
}

# What the extension wants from mmfs2.dll: functions with a number instead of a name. 172 is GetSurfacePrototype
Invoke-Tool 'dumpbin /nologo /imports:mmfs2.dll "Control Map.mfx" > imports.txt'
$numbers = Select-String '^\s+Ordinal\s+(\d+)\s*$' imports.txt | ForEach-Object { $_.Matches[0].Groups[1].Value }
if ($numbers -notcontains "172") { Get-Content imports.txt; throw "GetSurfacePrototype is not in the list of imports" }
$numbers | ForEach-Object {
	$function = if ($_ -eq "172") { "_getSurfacePrototype@16" } else { "_notForTheTest" }
	"#pragma comment(linker, `"/EXPORT:f$_=$function,@$_,NONAME`")"
} | Set-Content exports.h

Invoke-Tool "cl /nologo /EHsc /LD /I. `"$PSScriptRoot\mmfs2.cpp`" /Fe:mmfs2.dll"
Invoke-Tool "cl /nologo /std:c++17 /EHsc /W3 `"$PSScriptRoot\test_upgrade.cpp`" `"$PSScriptRoot\..\..\core\settings.cpp`" `"$PSScriptRoot\..\..\core\inputs.cpp`" user32.lib /Fe:test_upgrade.exe"
& ./test_upgrade.exe "$build/Control Map.mfx" "$PSScriptRoot/version1.bin"
if ($LASTEXITCODE -ne 0) { throw "The test of the upgrade failed: $LASTEXITCODE" }
Pop-Location

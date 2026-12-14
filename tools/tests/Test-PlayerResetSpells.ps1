$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath("$PSScriptRoot/../..")
$out = "$repo/build-extractors/runtime-test/player-reset-spells"

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory "$out/current" -RuntimeDirectories @($out) -Test {
    $source = Get-Content -LiteralPath "$repo/src/server/game/Entities/Player/Player.cpp" -Raw
    $start = $source.IndexOf('void Player::resetSpells()')
    $end = $source.IndexOf('void Player::UpdateSkillsForLevel()', $start)
    if ($start -lt 0 -or $end -le $start) { throw 'Player spell reset body missing' }
    [IO.File]::WriteAllText("$out/ResetSpells.inc", $source.Substring($start, $end - $start))

    $setup = ''
    if (!(Get-Command cl.exe -ErrorAction SilentlyContinue)) {
        $vs = & "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        $setup = "call `"$vs/VC/Auxiliary/Build/vcvars64.bat`" >nul`n"
    }
    [IO.File]::WriteAllText("$out/run.cmd", @"
@echo off
${setup}cl /nologo /EHsc /std:c++17 /W4 /MTd /I"$out" "$PSScriptRoot/PlayerResetSpellsTest.cpp" /Fe"$out/test.exe" /Fo"$out/test.obj"
if errorlevel 1 exit /b 1
"$out/test.exe"
exit /b %errorlevel%
"@)
    & "$out/run.cmd"
    if ($LASTEXITCODE) { throw 'Player spell reset regression failed' }
}

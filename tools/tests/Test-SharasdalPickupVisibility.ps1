param([Parameter(Mandatory)][string]$OutputDirectory)

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDirectory)
$null = New-Item -ItemType Directory -Path $out -Force

function Get-Block([string]$Source, [string]$Marker) {
    $start = $Source.IndexOf($Marker)
    if ($start -lt 0) { throw "Missing production block: $Marker" }
    $end = $Source.IndexOf('{', $start)
    if ($end -lt 0) { throw "Missing production body: $Marker" }
    $depth = 1
    while ($depth -and (++$end -lt $Source.Length)) {
        if ($Source[$end] -eq '{') { ++$depth }
        if ($Source[$end] -eq '}') { --$depth }
    }
    if ($depth) { throw "Unclosed production body: $Marker" }
    $Source.Substring($start, $end - $start + 1)
}

$object = Get-Content -Raw "$repo/src/server/game/Entities/GameObject/GameObject.cpp"
$controller = Get-Content -Raw "$repo/src/server/scripts/Scenario/Artifacts/Shaman/Sharasdal/sharasdal_acquisition.h"
$pickup = Get-Block $object 'if (IsSharasdalPickup(*this))'
$hint = @(
    (Get-Block $object 'bool IsSharasdalPickup(')
    "bool GameObject::ActivateToQuest(Player* target) const {"
    $pickup
    'return false;'
    '}'
)
$hint | Set-Content -LiteralPath "$out/PickupHint.inc" -Encoding ascii
@('bool Physical(', 'bool Progress(', 'bool CanTake(') | ForEach-Object {
    Get-Block $controller $_
} | Set-Content -LiteralPath "$out/AcquisitionAdmission.inc" -Encoding ascii
@('void Cancel(', 'uint32 GetData(', 'void Begin(') | ForEach-Object {
    Get-Block $controller $_
} | Set-Content -LiteralPath "$out/PickupController.inc" -Encoding ascii
@('bool OnGossipHello(', 'void OnLootStateChanged(') | ForEach-Object {
    Get-Block $controller $_
} | Set-Content -LiteralPath "$out/PickupEvents.inc" -Encoding ascii

Copy-Item -LiteralPath "$repo/src/server/game/Quests/SharasdalLoot.h" -Destination $out
[IO.File]::WriteAllText("$out/Define.h", '// Types supplied by the test fixture.')
$vswhere = "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe"
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs -or $LASTEXITCODE) { throw 'MSVC x64 toolchain unavailable' }
@"
@echo off
call "$vs/VC/Auxiliary/Build/vcvars64.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /WX /fsanitize=address /Zi /I"$out" "$PSScriptRoot/SharasdalPickupVisibilityTest.cpp" /Fe"$out/test.exe" /Fo"$out/test.obj" /Fd"$out/compiler.pdb" /link /INCREMENTAL:NO /PDB:"$out/test.pdb"
if errorlevel 1 exit /b %errorlevel%
"$out/test.exe"
exit /b %errorlevel%
"@ | Set-Content -LiteralPath "$out/run.cmd" -Encoding ascii
& "$out/run.cmd"
if ($LASTEXITCODE) { throw "Sharas'dal pickup behavior test failed: $LASTEXITCODE" }

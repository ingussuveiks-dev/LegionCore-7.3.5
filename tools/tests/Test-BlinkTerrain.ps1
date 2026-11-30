param([Parameter(Mandatory=$true)][string]$FixtureConfig, [string]$OutputDirectory)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path "$PSScriptRoot/../..").Path
if(!$OutputDirectory){$OutputDirectory="$repo/build-extractors/runtime-test/blink-terrain"}
$out=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDirectory)
$null=New-Item -ItemType Directory -Path $out -Force
$runtime="$repo/build-extractors/bin/Release"
$cfg=Get-Content -LiteralPath $FixtureConfig -Raw
if($cfg -notmatch '(?m)^LoginDatabaseInfo\s*=\s*"127\.0\.0\.1;[0-9]+;[^;]+;[^;]+;fixture_auth"\s*$') { throw 'An isolated login fixture is required' }
if($cfg -notmatch '(?m)^CharacterDatabaseInfo\s*=\s*"127\.0\.0\.1;[0-9]+;[^;]+;[^;]+;fixture_char"\s*$') { throw 'An isolated fixture configuration is required' }
& {
    [xml]$project=Get-Content "$repo/build-extractors/src/server/worldserver/worldserver.vcxproj"
    $group=$project.Project.ItemDefinitionGroup | Where-Object Condition -like '*Release|x64*' | Select-Object -First 1
    $includes=$group.ClCompile.AdditionalIncludeDirectories.Split(';') | Where-Object {$_ -and $_ -notlike '%*'}
    $libs=$group.Link.AdditionalDependencies.Split(';') | Where-Object {$_ -and $_ -notlike '%*'} | ForEach-Object {
        if($_ -like '..*'){[IO.Path]::GetFullPath((Join-Path "$repo/build-extractors/src/server/worldserver" $_))}else{$_}
    }
    $game=$libs | Where-Object {$_ -match 'game[\\/]Release[\\/]game.lib$'} | Select-Object -First 1
    if(!$game){throw 'Missing final-link game library'}
    $vs=& "$([Environment]::GetFolderPath('ProgramFilesX86'))/Microsoft Visual Studio/Installer/vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $extra=@('tools/tests','src/server/scripts/Legion','src/common/Collision/Management','src/common/Collision','dep/g3dlite/include','dep/recastnavigation/Detour/Include') | ForEach-Object {Join-Path $repo $_}
    $compilerArgs=@('/nologo','/EHsc','/std:c++17','/MD','/DNDEBUG','/DNOMINMAX','/DWIN32_LEAN_AND_MEAN','/D_WIN32_WINNT=0x0601','/DBOOST_ALL_NO_LIB')
    $compilerArgs+=($includes+$extra+@('C:/local/boost_1_85_0','C:/wamp64/bin/mysql/mysql5.7.44/include','C:/Program Files/OpenSSL-Win64/include') | ForEach-Object {'/I"'+$_+'"'})
    $compilerArgs+='"'+$PSScriptRoot+'/BlinkTerrainNative.cpp"'
    $compilerArgs+=@('/Fe"'+$out+'/blink.exe"','/Fo"'+$out+'/blink.obj"','/link','/DEBUG','/MAP:"'+$out+'/blink.map"','/PDB:"'+$out+'/blink.pdb"')
    $compilerArgs+=($libs|ForEach-Object {'"'+$_+'"'})
    [IO.File]::WriteAllText("$out/build.cmd","@echo off"+[Environment]::NewLine+'call "'+$vs+'/VC/Auxiliary/Build/vcvars64.bat" >nul'+[Environment]::NewLine+'cl '+($compilerArgs -join ' ')+[Environment]::NewLine+'exit /b %errorlevel%'+[Environment]::NewLine)
    & "$out/build.cmd" *> "$out/build.log"
    if($LASTEXITCODE){Get-Content "$out/build.log" -Tail 25;throw 'Native Blink build failed'}
}
$run="$out/run-$(Get-Date -Format 'yyyyMMdd-HHmmss-fff')"
$null=New-Item -ItemType Directory -Path "$run/logs" -Force
$cfg=[regex]::Replace($cfg,'(?m)^LogsDir\s*=.*$',('LogsDir = "'+"$run/logs".Replace('\','/')+'"'))
$cfg=[regex]::Replace($cfg,'(?m)^DataDir\s*=.*$',('DataDir = "'+$runtime.Replace('\','/')+'"'))
[IO.File]::WriteAllText("$run/worldserver.conf",$cfg)
try {
    & "$repo/tools/tests/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $run -Test {
        $prior=$env:PATH
        try {
            $env:PATH="$runtime;$prior"
            Push-Location $run
            try { & "$out/blink.exe" "$run/worldserver.conf" "$runtime/" > "$run/stdout.log" 2> "$run/stderr.log"; $exit=$LASTEXITCODE }
            finally { Pop-Location }
        } finally { $env:PATH=$prior }
        [IO.File]::WriteAllText("$run/exit.txt",[string]$exit)
        Get-Content "$run/stdout.log" | Where-Object {$_ -match '^(CASE |SPELL |SITE |PASS)'} | Select-Object -Last 16
        if($exit -or (Get-Item "$run/stderr.log").Length){
            Get-Content "$run/stderr.log" -Tail 25
            Get-Content "$run/stdout.log" -Tail 12
            throw "Native Blink exit=$exit or stderr at $run"
        }
    }
} finally { Remove-Item -LiteralPath "$run/worldserver.conf" -Force }

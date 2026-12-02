param(
    [Parameter(Mandatory)][string]$FixtureConfig,
    [Parameter(Mandatory)][string]$OutputDirectory
)

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$projectPath = "$repo/build-extractors/src/server/worldserver/worldserver.vcxproj"
$release = "$repo/build-extractors/bin/Release"
$fixture = (Resolve-Path -LiteralPath $FixtureConfig).Path
$out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDirectory)
$null = New-Item -ItemType Directory -Force $out

[xml]$project = Get-Content -LiteralPath $projectPath
$link = $project.Project.ItemDefinitionGroup | Where-Object Condition -like '*Release|x64*' | Select-Object -First 1
$includes = $link.ClCompile.AdditionalIncludeDirectories.Split(';') | Where-Object { $_ -and $_ -notlike '%*' }
$includes += Get-Content -LiteralPath "$repo/build-extractors/CMakeCache.txt" | ForEach-Object {
    if ($_ -match '^(BOOST_ROOT|MYSQL_INCLUDE_DIR|OPENSSL_INCLUDE_DIR):[^=]+=(.+)$') { $Matches[2] }
}
$libraries = $link.Link.AdditionalDependencies.Split(';') | Where-Object { $_ -and $_ -notlike '%*' } | ForEach-Object {
    if ($_ -like '..*') { [IO.Path]::GetFullPath((Join-Path (Split-Path $projectPath) $_)) } else { $_ }
}
$vs = & "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe" -latest -products '*' `
    -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$compiler = @('/nologo','/EHsc','/std:c++20','/MD','/DNDEBUG','/DNOMINMAX','/DWIN32_LEAN_AND_MEAN',
    '/D_WIN32_WINNT=0x0601','/DBOOST_ALL_NO_LIB')
$compiler += $includes | ForEach-Object { '/I"' + $_ + '"' }
$compiler += '"' + "$PSScriptRoot/MySQLUpdaterNative.cpp" + '"'
$compiler += @('/Fe"'+$out+'/updater.exe"', '/Fo"'+$out+'/updater.obj"', '/link')
$compiler += $libraries | ForEach-Object { '"' + $_ + '"' }
[IO.File]::WriteAllText("$out/build.cmd", "@echo off`ncall `"$vs/VC/Auxiliary/Build/vcvars64.bat`" >nul`ncl $($compiler -join ' ')`nexit /b %errorlevel%`n")
& "$out/build.cmd"
if ($LASTEXITCODE) { throw 'MySQL updater probe did not build' }

[IO.File]::WriteAllText("$out/good.sql", "CREATE TABLE IF NOT EXISTS updater_probe (id int PRIMARY KEY);`nINSERT IGNORE INTO updater_probe VALUES (42);`n")
[IO.File]::WriteAllText("$out/bad.sql", "SELECT * FROM updater_probe_deliberately_absent;`n")
$previousPath = $env:PATH
$previousTemp = $env:TEMP
$previousTmp = $env:TMP
$temp = (New-Item -ItemType Directory -Force "$out/temp").FullName
try {
    $env:PATH = "$release;$previousPath"
    $env:TEMP = $temp
    $env:TMP = $temp
    & "$out/updater.exe" $fixture "$out/good.sql" > "$out/good.stdout.log" 2> "$out/good.stderr.log"
    if ($LASTEXITCODE -or (Get-Item "$out/good.stderr.log").Length -or
        !(Select-String -LiteralPath "$out/good.stdout.log" -Pattern 'PASS MySQL updater applied' -Quiet)) {
        throw 'Applying valid SQL produced an unexpected diagnostic or exit status'
    }
    & "$out/updater.exe" $fixture "$out/bad.sql" > "$out/bad.stdout.log" 2> "$out/bad.stderr.log"
    if ($LASTEXITCODE -ne 1 -or
        !(Select-String -LiteralPath "$out/bad.stderr.log" -Pattern 'ERROR 1146.*updater_probe_deliberately_absent' -Quiet) -or
        (Select-String -LiteralPath "$out/bad.stderr.log" -Pattern 'Using a password on the command line' -Quiet)) {
        throw 'The expected SQL error did not survive the updater with its original failure status'
    }
} finally {
    $env:PATH = $previousPath
    $env:TEMP = $previousTemp
    $env:TMP = $previousTmp
}
$leftover = Get-ChildItem -LiteralPath $temp -Directory -Filter 'legion-mysql-*'
if ($leftover) { throw 'The updater left a temporary credential directory behind' }
'PASS valid SQL, retained failure diagnostics, and private option cleanup on both outcomes'

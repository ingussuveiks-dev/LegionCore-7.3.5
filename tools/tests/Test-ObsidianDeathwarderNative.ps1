param(
    [Parameter(Mandatory)][string]$FixtureConfig,
    [string]$ImportLibraryDirectory,
    [string]$GameLibrary,
    [string]$TrackingMigration,
    [switch]$TrackingBaseline,
    [switch]$Baseline
)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$runtime = (Resolve-Path "$repo/build-extractors/bin/Release").Path
$projectDirectory = (Resolve-Path "$repo/build-extractors/src/server/worldserver").Path
$trackingPath = if ($TrackingMigration) { (Resolve-Path -LiteralPath $TrackingMigration).Path } else { $null }
$testDir = Join-Path $repo ('build-extractors/runtime-test/deathwarder-' + [Guid]::NewGuid().ToString('N'))
$config = Get-Content -LiteralPath $FixtureConfig -Raw
$ports = @()
foreach ($database in @{Login='fixture_auth'; Character='fixture_char'; World='legion_world'; Hotfix='legion_hotfixes'}.GetEnumerator()) {
    $connection = [regex]::Match($config, ('(?m)^' + $database.Key + 'DatabaseInfo\s*=\s*"127\.0\.0\.1;(\d+);[^;"\r\n]+;[^;"\r\n]+;' + $database.Value + '"'))
    if (!$connection.Success -or $connection.Groups[1].Value -eq '3306') { throw 'An isolated loopback fixture is required' }
    $ports += $connection.Groups[1].Value
}
if (@($ports | Select-Object -Unique).Count -ne 1) { throw 'All test schemas must use the same isolated fixture' }
if (!(Get-Command cl.exe -ErrorAction SilentlyContinue)) { throw 'Run this test from the x64 Visual Studio developer shell' }

New-Item -ItemType Directory -Path "$testDir/logs" -Force | Out-Null
$questSource = Get-Content "$repo/src/server/game/Globals/QuestData.cpp" -Raw
$projection = [regex]::Match($questSource, '(?s)void QuestDataStoreMgr::LoadQuests\(\).*?WorldDatabase.Query\(("SELECT ".*?" FROM quest_template")\);').Groups[1].Value
if (!$projection) { throw 'The native quest row layout could not be read' }
[IO.File]::WriteAllText("$testDir/NativeDeathwarderQuest.inc", $projection + ' " WHERE ID IN(39576,48381) ORDER BY ID"')

[xml]$project = Get-Content "$projectDirectory/worldserver.vcxproj"
$release = $project.Project.ItemDefinitionGroup | Where-Object Condition -like '*Release|x64*' | Select-Object -First 1
if ($release.ClCompile.RuntimeLibrary -ne 'MultiThreadedDLL' -or $release.ClCompile.LanguageStandard -ne 'stdcpp20') {
    throw 'The generated Release ABI differs from the native test'
}
$includes = $release.ClCompile.AdditionalIncludeDirectories.Split(';') | Where-Object { $_ -and $_ -notlike '%*' }
$libs = $release.Link.AdditionalDependencies.Split(';') | Where-Object { $_ -and $_ -notlike '%*' }
if ($GameLibrary) {
    $stagedGame = (Resolve-Path -LiteralPath $GameLibrary).Path
    $libs = $libs | ForEach-Object { if ((Split-Path $_ -Leaf) -eq 'game.lib') { $stagedGame } else { $_ } }
}
if ($ImportLibraryDirectory) {
    $importDirectory = (Resolve-Path -LiteralPath $ImportLibraryDirectory).Path
    $imports = @{ 'libmysql.lib'='libmysql.lib'; 'libssl.lib'='libssl-3-x64.lib'; 'libcrypto.lib'='libcrypto-3-x64.lib' }
    $libs = $libs | ForEach-Object {
        $name = Split-Path $_ -Leaf
        if ($imports.ContainsKey($name) -and !(Test-Path -LiteralPath $_)) {
            (Resolve-Path -LiteralPath (Join-Path $importDirectory $imports[$name])).Path
        } else { $_ }
    }
}
$argsForCl = @('/nologo','/EHsc','/std:c++20','/MD','/DNDEBUG','/DNOMINMAX','/DWIN32_LEAN_AND_MEAN','/D_WIN32_WINNT=0x0601','/DBOOST_ALL_NO_LIB','/bigobj')
$extra = @($testDir, "$repo/dep/recastnavigation/Detour/Include", "$repo/src/server/scripts/Legion",
    'C:/local/boost_1_85_0','C:/wamp64/bin/mysql/mysql5.7.44/include','C:/Program Files/OpenSSL-Win64/include')
$argsForCl += @($includes) + $extra | ForEach-Object { '/I"' + $_ + '"' }
$argsForCl += @('"' + "$PSScriptRoot/NativeObsidianDeathwarder.cpp" + '"',
    '/Fo"' + "$testDir/probe.obj" + '"', '/Fe"' + "$testDir/probe.exe" + '"',
    '/Fd"' + "$testDir/compiler.pdb" + '"', '/link', '/DEBUG',
    '/PDB:"' + "$testDir/probe.pdb" + '"')
$argsForCl += $libs | ForEach-Object { '"' + $_ + '"' }
[IO.File]::WriteAllLines("$testDir/build.rsp", [string[]]$argsForCl)
Push-Location $projectDirectory
try {
    & cl.exe "@$testDir/build.rsp"
    if ($LASTEXITCODE) { throw "Native build failed in $testDir" }
} finally { Pop-Location }

$configPath = "$testDir/worldserver.conf"
$config = [regex]::Replace($config, '(?m)^LogsDir\s*=.*$', ('LogsDir = "' + $testDir.Replace('\','/') + '/logs"'))
$oldPath = $env:PATH
$oldConfig = $env:LEGION_DIALOGUE_CONFIG
$oldBaseline = $env:DEATHWARDER_BASELINE
$oldTrackingMigration = $env:DEATHWARDER_TRACKING_MIGRATION
$oldTrackingBaseline = $env:DEATHWARDER_TRACKING_BASELINE
Push-Location $runtime
try {
    [IO.File]::WriteAllText($configPath, $config)
    $env:PATH = "$runtime;$oldPath"
    $env:LEGION_DIALOGUE_CONFIG = $configPath
    $env:DEATHWARDER_BASELINE = if ($Baseline) { '1' } else { $null }
    $env:DEATHWARDER_TRACKING_MIGRATION = $trackingPath
    $env:DEATHWARDER_TRACKING_BASELINE = if ($TrackingBaseline) { '1' } else { $null }
    & "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory "$testDir/evidence" -RuntimeDirectories @($testDir) -Test {
        & "$testDir/probe.exe" "$runtime/dbc/enUS/" > "$testDir/stdout.log" 2> "$testDir/stderr.log"
        $result = $LASTEXITCODE
        if ($result -or (Get-Item "$testDir/stderr.log").Length) {
            Get-Content "$testDir/stderr.log" -Tail 18
            throw "Obsidian Deathwarder native test failed in $testDir"
        }
        $results = @(Select-String -LiteralPath "$testDir/stdout.log" -Pattern '^(PASS|EXPECTED COUNTERFACTUAL)')
        $expected = if ($Baseline) { 1 } else { 4 }
        if ($results.Count -ne $expected) { throw "Missing native result in $testDir" }
        $results | ForEach-Object Line
    }
} finally {
    Pop-Location
    $env:PATH = $oldPath
    $env:LEGION_DIALOGUE_CONFIG = $oldConfig
    $env:DEATHWARDER_BASELINE = $oldBaseline
    $env:DEATHWARDER_TRACKING_MIGRATION = $oldTrackingMigration
    $env:DEATHWARDER_TRACKING_BASELINE = $oldTrackingBaseline
    if (Test-Path -LiteralPath $configPath) { Remove-Item -LiteralPath $configPath }
}

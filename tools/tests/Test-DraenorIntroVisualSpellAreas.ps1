param(
    [string]$ConfigFile = "$PSScriptRoot/../../build-extractors/bin/Release/worldserver.conf",
    [string]$MySql = 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe',
    [switch]$VerifyLiveData
)

$ErrorActionPreference = 'Stop'
$migration = Get-Content -Raw -LiteralPath "$PSScriptRoot/../../sql/updates/world/2026_12_03_17_draenor_intro_visual_spell_areas.sql"
$setting = Get-Content -LiteralPath $ConfigFile | Where-Object { $_ -match '^WorldDatabaseInfo\s*=' }
$dbHost, $dbPort, $dbUser, $dbPassword, $dbSchema = $setting.Split('"')[1].Split(';')

function Invoke-WorldSql([string]$sql) {
    $previousPassword = $env:MYSQL_PWD
    try {
        $env:MYSQL_PWD = $dbPassword
        $sql | & $MySql --no-defaults --batch --skip-column-names --default-character-set=utf8mb4 `
            "--host=$dbHost" "--port=$dbPort" "--user=$dbUser" "--database=$dbSchema"
        if ($LASTEXITCODE) { throw "World SQL exited with $LASTEXITCODE" }
    } finally { $env:MYSQL_PWD = $previousPassword }
}

$checks = @'
SELECT spell,area,quest_start,autocast,
       IF((quest_start_status & 8) AND (quest_end = 0 OR quest_end_status & 8), 1, 0),
       IF((quest_start_status & 2) AND (quest_end = 0 OR quest_end_status & 2), 1, 0),
       IF((quest_start_status & 64) AND (quest_end = 0 OR quest_end_status & 64), 1, 0),
       IF((quest_start_status & 1) AND (quest_end = 0 OR quest_end_status & 1), 1, 0)
FROM spell_area WHERE spell IN (159176,159177,161119) ORDER BY spell,area,quest_start;
SELECT COUNT(*) FROM spell_scene WHERE (MiscValue,SceneScriptPackageID,PlaybackFlags) IN ((628,1029,16),(629,817,16),(672,858,16))
 AND COALESCE(ScriptName,'')='';
SELECT COUNT(*) FROM spell_scene_event WHERE MiscValue IN (628,629,672);
SELECT GROUP_CONCAT(CONCAT_WS(':',spell,area,quest_start,quest_end,quest_start_status,quest_end_status,autocast) ORDER BY spell,area,quest_start)
FROM spell_area WHERE quest_start IN (34420,34436,34741) AND spell NOT IN (159176,159177,161119);
SELECT COUNT(*) FROM quest_objectives WHERE QuestID IN (34436,34741) AND Type=0 AND Amount=1;
'@

$before = @(Invoke-WorldSql "START TRANSACTION READ ONLY;`n$checks`nROLLBACK;")
$original = @("159176`t7041`t34420`t1`t0`t0`t0`t0", "159177`t7041`t34420`t1`t0`t0`t0`t0",
              "161119`t7042`t34436`t1`t0`t0`t0`t0", "161119`t7042`t34741`t1`t0`t0`t0`t0")
$corrected = @("159176`t7041`t34420`t1`t0`t1`t0`t0", "159177`t7041`t34420`t1`t0`t1`t0`t0",
               "161119`t7042`t34436`t1`t1`t0`t0`t0", "161119`t7042`t34741`t1`t1`t0`t0`t0")
$expected = if ($VerifyLiveData) { $corrected } else { $original }
if ($before.Count -ne 8 -or ($before[0..3] -join ',') -cne ($expected -join ',') -or
    $before[4] -ne '3' -or $before[5] -ne '0' -or $before[6] -eq 'NULL' -or $before[7] -ne '2') {
    throw "Unexpected Dark Portal visual scene data: $($before -join ',')"
}

$after = @(Invoke-WorldSql @"
CREATE TEMPORARY TABLE original_spell_area SELECT * FROM spell_area WHERE quest_start IN (34420,34436,34741) OR spell IN (159176,159177,161119);
CREATE TEMPORARY TABLE spell_area LIKE original_spell_area;
INSERT INTO spell_area SELECT * FROM original_spell_area;
$migration
$checks
$migration
$checks
"@)
$expected = $corrected + $before[4..7]
if (($after -join ',') -cne (($expected + $expected) -join ',')) { throw 'Scene migration altered a native package, objective or neighboring quest rule' }
"PASS two complete-only scenes, both incomplete-only Keli'dan variants, native packages without credit callbacks and repeat migration"

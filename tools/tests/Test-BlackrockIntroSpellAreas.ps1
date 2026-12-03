param(
    [string]$ConfigFile = "$PSScriptRoot/../../build-extractors/bin/Release/worldserver.conf",
    [string]$MySql = 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe',
    [switch]$VerifyLiveData
)

$ErrorActionPreference = 'Stop'
$migration = Get-Content -Raw -LiteralPath "$PSScriptRoot/../../sql/updates/world/2026_12_03_19_blackrock_intro_presentation_spell_areas.sql"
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
FROM spell_area WHERE spell IN (162676,163263,163618,178256) ORDER BY spell,area,quest_start;
SELECT COUNT(*) FROM spell_scene WHERE (MiscValue,SceneScriptPackageID,PlaybackFlags,COALESCE(ScriptName,'')) IN
 ((723,893,20,'sceneTrigger_q34987'),(730,908,16,''),(740,912,16,''));
SELECT COUNT(*) FROM spell_scene_event WHERE MiscValue IN (723,730,740);
SELECT COUNT(*) FROM quest_objectives WHERE (QuestID,ObjectID,Amount) IN
 ((34987,112323,1),(34987,80520,1),(34446,81024,1),(35884,81024,1));
SELECT COUNT(*) FROM spell_area WHERE spell=167421 AND area=7025 AND quest_start=0 AND quest_end=0 AND autocast=1;
'@

$before = @(Invoke-WorldSql "START TRANSACTION READ ONLY;`n$checks`nROLLBACK;")
$prefixes = @("162676`t7043`t34987`t1", "163263`t7043`t34439`t1", "163618`t7025`t34446`t1",
              "163618`t7025`t35884`t1", "178256`t7025`t34446`t1", "178256`t7025`t35884`t1")
$original = @($prefixes | ForEach-Object { "$_`t0`t0`t0`t0" })
$corrected = @("$($prefixes[0])`t0`t1`t0`t0", "$($prefixes[1])`t1`t1`t0`t0") +
    @($prefixes[2..5] | ForEach-Object { "$_`t1`t0`t0`t0" })
$expected = if ($VerifyLiveData) { $corrected } else { $original }
if ($before.Count -ne 10 -or ($before[0..5] -join ',') -cne ($expected -join ',') -or
    ($before[6..9] -join ',') -cne '3,0,4,1') {
    throw "Unexpected Blackrock scene and movement data: $($before -join ',')"
}

$after = @(Invoke-WorldSql @"
CREATE TEMPORARY TABLE original_spell_area SELECT * FROM spell_area WHERE spell IN (162676,163263,163618,167421,178256);
CREATE TEMPORARY TABLE spell_area LIKE original_spell_area;
INSERT INTO spell_area SELECT * FROM original_spell_area;
$migration
$checks
$migration
$checks
"@)
$expected = $corrected + $before[6..9]
if (($after -join ',') -cne (($expected + $expected) -join ',')) { throw 'Scene migration changed presentation packages or quest objectives' }
"PASS six Blackrock area rules, unchanged plunger and dock objectives, retained Khadgar aura and repeat migration"

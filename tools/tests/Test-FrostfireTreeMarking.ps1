param(
    [string]$ConfigFile = "$PSScriptRoot/../../build-extractors/bin/Release/worldserver.conf",
    [string]$MySql = 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe',
    [switch]$VerifyLiveData
)

$ErrorActionPreference = 'Stop'
$migration = Get-Content -Raw -LiteralPath "$PSScriptRoot/../../sql/updates/world/2026_12_03_14_frostfire_tree_marking_detection.sql"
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
SELECT IF((quest_start_status & 8) AND (quest_end = 0 OR quest_end_status & 8), 1, 0),
       IF((quest_start_status & 2) AND (quest_end = 0 OR quest_end_status & 2), 1, 0),
       IF((quest_start_status & 64) AND (quest_end = 0 OR quest_end_status & 64), 1, 0),
       IF((quest_start_status & 1) AND (quest_end = 0 OR quest_end_status & 1), 1, 0), autocast
FROM spell_area WHERE spell=49416 AND area=6720 AND quest_start=34375;
SELECT GROUP_CONCAT(CONCAT_WS(':',area,quest_start,quest_end,quest_start_status,quest_end_status,autocast) ORDER BY area)
FROM spell_area WHERE spell=49416 AND area<>6720;
SELECT COUNT(*) FROM gameobject WHERE id=230527 AND map=1116 AND zoneId=6720;
SELECT COUNT(*) FROM gameobject_template WHERE entry=230527 AND type=10 AND data10=160657 AND ScriptName='go_wod_q34375';
SELECT COUNT(*) FROM quest_objectives WHERE QuestID=34375 AND Type=2 AND ObjectID=230527 AND Amount=6;
'@

$expectation = if ($VerifyLiveData) { "1`t1`t0`t0`t1" } else { "0`t0`t0`t0`t1" }
$before = @(Invoke-WorldSql "START TRANSACTION READ ONLY;`n$checks`nROLLBACK;")
if ($before.Count -ne 5 -or $before[0] -cne $expectation -or $before[1] -eq 'NULL' -or
    [int]$before[2] -lt 6 -or $before[3] -ne '1' -or $before[4] -ne '1') {
    throw "Unexpected original Frostfire rows: $($before -join ',')"
}

$after = @(Invoke-WorldSql @"
CREATE TEMPORARY TABLE original_spell_area SELECT * FROM spell_area WHERE spell=49416;
CREATE TEMPORARY TABLE spell_area LIKE original_spell_area;
INSERT INTO spell_area SELECT * FROM original_spell_area;
$migration
$checks
$migration
$checks
"@)
$expected = @("1`t1`t0`t0`t1") + $before[1..4]
if (($after -join ',') -cne (($expected + $expected) -join ',')) { throw 'Frostfire migration altered a shared detection row or tree objective' }
"PASS Frostfire native tree placements, six-tree objective, active-only status admission, unrelated detection rows and repeat migration"

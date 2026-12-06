param(
    [string]$Migration = "$PSScriptRoot/../../sql/updates/world/2026_12_06_06_grizzleweald_moist_grizzlecomb.sql",
    [string]$ConfigFile = "$PSScriptRoot/../../build-extractors/bin/Release/worldserver.conf",
    [string]$Client = 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe',
    [switch]$VerifyLive
)

$ErrorActionPreference = 'Stop'
$checks = @'
SELECT 'fruit spawns', COUNT(*) FROM gameobject WHERE id=251419 AND map=1220 AND zoneId=7558 AND areaId=8278;
SELECT 'distinct restored locations', COUNT(DISTINCT position_x,position_y) FROM gameobject
WHERE id=251419 AND guid BETWEEN 25301001 AND 25301014 AND spawnMask=1 AND phaseMask=1
AND spawntimesecs=180 AND state=1 AND position_z BETWEEN 150 AND 195;
SELECT 'native conditional personal chest', COUNT(*) FROM gameobject_template
WHERE entry=251419 AND type=3 AND (flags & 4) <> 0 AND Data0=1691 AND Data1=251419
AND questItem1=138788 AND Data30=66726 AND Data31=1;
SELECT 'quest fruit per chest', COUNT(*) FROM gameobject_loot_template
WHERE Entry=251419 AND Item=138788 AND QuestRequired=1 AND Chance=100 AND MinCount=1 AND MaxCount=1;
SELECT 'five-fruit objective', COUNT(*) FROM quest_objectives
WHERE QuestID=42857 AND Type=1 AND ObjectID=138788 AND Amount=5;
SELECT 'separate offer and receiver', COUNT(*) FROM gameobject_queststarter s
JOIN creature_questender e ON e.quest=s.quest WHERE s.id=251425 AND s.quest=42857 AND e.id=109631;
SELECT 'placed grell loot route', COUNT(DISTINCT actor.entry) FROM creature_loot_template loot
JOIN creature_template actor ON actor.lootid=loot.Entry
JOIN creature spawn ON spawn.id=actor.entry AND spawn.map=1220 AND spawn.spawnMask<>0
WHERE actor.entry IN (109045,109714) AND loot.Item=138788 AND loot.QuestRequired=1 AND loot.Chance>0;
'@

$sql = @('START TRANSACTION READ ONLY;', $checks)
if (!$VerifyLive) {
    $migrationSql = Get-Content -LiteralPath $Migration -Raw
    $shadow = @'
CREATE TEMPORARY TABLE saved_grizzlecomb LIKE gameobject;
INSERT INTO saved_grizzlecomb SELECT * FROM gameobject
WHERE id IN (251419,251425) OR guid BETWEEN 25301001 AND 25301014;
CREATE TEMPORARY TABLE gameobject LIKE saved_grizzlecomb;
INSERT INTO gameobject SELECT * FROM saved_grizzlecomb;
START TRANSACTION READ ONLY;
DELETE FROM gameobject WHERE id=251419 AND guid BETWEEN 25301001 AND 25301014;
'@
    $sql = @($shadow,$checks,$migrationSql,$checks,$migrationSql,$checks)
}
$sql = ($sql + 'ROLLBACK;') -join [Environment]::NewLine

$line = Get-Content -LiteralPath $ConfigFile | Where-Object { $_ -match '^WorldDatabaseInfo\s*=' }
$connection = $line.Split('"')[1].Split(';')
$oldPassword = $env:MYSQL_PWD
try {
    $env:MYSQL_PWD = $connection[3]
    $arguments = @('--no-defaults','--batch','--skip-column-names',"--host=$($connection[0])",
        "--port=$($connection[1])","--user=$($connection[2])","--database=$($connection[4])")
    $rows = $sql | & $Client @arguments
    if ($LASTEXITCODE) { throw "Grizzlecomb SQL exited $LASTEXITCODE" }
} finally {
    $env:MYSQL_PWD = $oldPassword
}
$expected = @('14','14','1','1','1','1','2')
if (!$VerifyLive) { $expected = @('0','0','1','1','1','1','2') + $expected + $expected }
if ($rows.Count -ne $expected.Count) { throw "Expected $($expected.Count) checks, received $($rows.Count)" }
for ($i = 0; $i -lt $expected.Count; ++$i) {
    $label, $value = $rows[$i] -split [char]9
    if ($value -ne $expected[$i]) { throw "$label returned '$value' instead of '$($expected[$i])' at check $i" }
}
$rows

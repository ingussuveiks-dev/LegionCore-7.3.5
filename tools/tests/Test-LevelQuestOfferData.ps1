param(
    [string]$MigrationDirectory = "$PSScriptRoot/../../sql/updates/world",
    [string]$ConfigFile = "$PSScriptRoot/../../build-extractors/bin/Release/worldserver.conf",
    [string]$Client = 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe',
    [switch]$VerifyLive
)

$ErrorActionPreference = 'Stop'
$checks = @'
SELECT 'object offers', COUNT(*) FROM gameobject_queststarter
WHERE (id,quest) IN ((250536,42445),(251425,42857));
SELECT 'Gehaar', COUNT(*) FROM creature_queststarter WHERE id = 82256 AND quest = 35444;
SELECT 'Gehaar old variant', COUNT(*) FROM creature_queststarter WHERE id = 82256 AND quest = 35450;
SELECT 'Luari', COUNT(*) FROM creature_queststarter WHERE id = 81126 AND quest = 35450;
SELECT 'Drix', COUNT(*) FROM creature_queststarter WHERE id = 91072 AND quest = 37961;
SELECT 'Smallie', COUNT(*) FROM creature_queststarter WHERE id = 91589 AND quest = 38356;
SELECT 'original receivers', COUNT(*) FROM creature_questender
WHERE (id, quest) IN ((107498,42445),(109631,42857),(76200,35444),(76200,35450),(76200,35459),(91072,37961),(91589,38356));
SELECT 'parallel prerequisites', COUNT(*) FROM quest_template_addon WHERE ID IN (42445,42446) AND PrevQuestID = 42444;
SELECT 'old caravan prerequisite', COUNT(*) FROM quest_template_addon WHERE ID = 33786 AND PrevQuestID = 35450;
SELECT 'combined final step', COUNT(*) FROM conditions
WHERE SourceTypeOrReferenceId = 19 AND SourceGroup = 0 AND SourceEntry = 42447 AND SourceId = 0
AND ElseGroup = 0 AND ConditionTypeOrReference = 8 AND ConditionTarget = 0 AND NegativeCondition = 0
AND ConditionValue1 IN (42445,42446);
SELECT 'alternative caravan breadcrumbs', COUNT(*) FROM conditions
WHERE SourceTypeOrReferenceId = 19 AND SourceGroup = 0 AND SourceEntry = 33786 AND SourceId = 0
AND ConditionTypeOrReference = 8 AND ConditionTarget = 0 AND NegativeCondition = 0
AND (ElseGroup,ConditionValue1) IN ((0,35444),(1,35450),(2,35459));
SELECT 'unique Stormray states and 12-hour timers', COUNT(DISTINCT VariableID) FROM world_quest_update
WHERE Timer = 43200 AND EventID = 0 AND Value = 1
AND (QuestID,VariableID,AreaID) IN ((41275,10941,'8337'),(41614,11260,'7698 7847'),(41615,11261,'7541'));
SELECT 'Stormray pools with quest loot', COUNT(DISTINCT spawn.id)
FROM gameobject spawn JOIN gameobject_template object ON object.entry = spawn.id AND object.type = 25
JOIN gameobject_loot_template loot ON loot.Entry = object.Data1 AND loot.Item = 134571 AND loot.QuestRequired = 1
WHERE spawn.map = 1220 AND spawn.zoneId = 7541 AND spawn.spawnMask <> 0
AND (spawn.id,spawn.areaId,spawn.PhaseId) IN ((247587,8337,'5609'),(254055,7847,'5601'),(254056,7541,'5602'));
SELECT 'Stormray phase gates', COUNT(*) FROM conditions
WHERE SourceTypeOrReferenceId = 23 AND SourceGroup = 7541 AND SourceId = 0 AND ElseGroup = 0
AND ConditionTarget = 0 AND NegativeCondition = 0 AND ConditionTypeOrReference IN (9,60)
AND (SourceEntry,ConditionValue1) IN ((409,41275),(401,41614),(402,41615));
SELECT 'objective drops on placed creatures', COUNT(DISTINCT loot.Item)
FROM creature_loot_template loot JOIN creature_template actor ON actor.lootid = loot.Entry
JOIN creature spawn ON spawn.id = actor.entry AND spawn.spawnMask <> 0
JOIN quest_objectives objective ON objective.Type = 1 AND objective.ObjectID = loot.Item
WHERE loot.QuestRequired = 1 AND (loot.LootMode = 0 OR (loot.LootMode & 1) <> 0) AND loot.Chance > 0
AND (objective.QuestID,loot.Item,actor.entry,spawn.map) IN
((42445,137610,97516,1220),(42445,137611,97755,1220),(42857,138788,109045,1220),
 (37961,122567,83988,1116),(37961,122568,75815,1116),(37961,122569,86262,1116));
SELECT 'jukebox parts on placed chests', COUNT(DISTINCT loot.Item)
FROM gameobject_loot_template loot JOIN gameobject_template object ON object.type = 3 AND object.Data1 = loot.Entry
JOIN gameobject spawn ON spawn.id = object.entry AND spawn.map = 1116 AND spawn.spawnMask <> 0
JOIN quest_objectives objective ON objective.QuestID = 37961 AND objective.Type = 1 AND objective.ObjectID = loot.Item
WHERE loot.QuestRequired = 1 AND (loot.LootMode = 0 OR (loot.LootMode & 1) <> 0)
AND (object.entry,loot.Item) IN ((240568,122565),(240575,122566));
'@

$sql = 'START TRANSACTION READ ONLY;'
if (!$VerifyLive) {
    $filters = [ordered]@{
        gameobject_queststarter = 'quest IN (42445,42857)'
        creature_queststarter = 'quest IN (35444,35450,37961,38356)'
        quest_template_addon = 'ID IN (33786,42445,42446)'
        conditions = '(SourceTypeOrReferenceId=19 AND SourceEntry IN (33786,42447)) OR (SourceTypeOrReferenceId=23 AND SourceGroup=7541 AND SourceEntry IN (401,402,409))'
    }
    $shadow = foreach ($table in $filters.Keys) {
        "CREATE TEMPORARY TABLE saved_$table LIKE $table;"
        "INSERT INTO saved_$table SELECT * FROM $table WHERE $($filters[$table]);"
        "CREATE TEMPORARY TABLE $table LIKE saved_$table;"
        "INSERT INTO $table SELECT * FROM saved_$table;"
    }
    $baseline = @'
DELETE FROM gameobject_queststarter WHERE (id,quest) IN ((250536,42445),(251425,42857));
DELETE FROM creature_queststarter WHERE (id,quest) IN ((82256,35444),(91072,37961));
INSERT IGNORE INTO creature_queststarter (id,quest) VALUES (82256,35450);
UPDATE quest_template_addon SET PrevQuestID = IF(ID=33786,35450,0) WHERE ID IN (33786,42445,42446);
DELETE FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN (33786,42447)
AND (SourceEntry,ConditionValue1) IN ((33786,35444),(33786,35450),(33786,35459),(42447,42445),(42447,42446));
'@
    $migrations = foreach ($name in @(
        '2026_12_06_03_broken_isles_object_quest_offers.sql',
        '2026_12_06_04_southern_wilds_breadcrumb.sql',
        '2026_12_06_05_horde_bringing_the_bass_offer.sql'
    )) {
        Get-Content -LiteralPath (Join-Path $MigrationDirectory $name) -Raw
    }
    $sql = $shadow + $sql + $baseline + $checks + $migrations + $checks + $migrations
}
$sql = ($sql + $checks + 'ROLLBACK;') -join [Environment]::NewLine

$line = Get-Content -LiteralPath $ConfigFile | Where-Object { $_ -match '^WorldDatabaseInfo\s*=' }
$connection = $line.Split('"')[1].Split(';')
$oldPassword = $env:MYSQL_PWD
try {
    $env:MYSQL_PWD = $connection[3]
    $arguments = @('--no-defaults','--batch','--skip-column-names',"--host=$($connection[0])",
        "--port=$($connection[1])","--user=$($connection[2])","--database=$($connection[4])")
    $rows = $sql | & $Client @arguments
    if ($LASTEXITCODE) { throw "Quest offer SQL exited $LASTEXITCODE" }
} finally {
    $env:MYSQL_PWD = $oldPassword
}
$expected = @('2','1','0','1','1','1','7','2','0','2','3','3','3','6','6','2')
if (!$VerifyLive) {
    $expected = @('0','0','1','1','0','1','7','0','1','0','0','3','3','6','6','2') + $expected + $expected
}
if ($rows.Count -ne $expected.Count) { throw "Expected $($expected.Count) checks, received $($rows.Count)" }
for ($i = 0; $i -lt $expected.Count; ++$i) {
    $label, $value = $rows[$i] -split [char]9
    if ($value -ne $expected[$i]) { throw "$label returned '$value' instead of '$($expected[$i])' at check $i" }
}
$rows

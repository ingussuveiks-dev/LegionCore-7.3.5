param(
    [string]$ConfigFile = "$PSScriptRoot/../../build-extractors/bin/Release/worldserver.conf",
    [string]$MySql = 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe',
    [switch]$VerifyLiveData
)

$ErrorActionPreference = 'Stop'
$migration = Get-Content -Raw -LiteralPath "$PSScriptRoot/../../sql/updates/world/2026_12_03_05_jade_forest_quest_loot.sql"
$connection = (Get-Content -LiteralPath $ConfigFile | Where-Object { $_ -match '^WorldDatabaseInfo\s*=' }).Split('"')[1].Split(';')
$checks = @'
SELECT t.entry, t.type, t.Data0, t.Data1, o.QuestID, o.ObjectID, o.Amount,
       q.ItemDrop1, q.ItemDropQuantity1, IFNULL(l.Chance,0), IFNULL(l.QuestRequired,0),
       IFNULL(l.LootMode,0), IFNULL(l.MinCount,0), IFNULL(l.MaxCount,0)
FROM gameobject_template t
JOIN quest_objectives o ON o.ObjectID=t.questItem1 AND o.Type=1
JOIN quest_template q ON q.ID=o.QuestID
LEFT JOIN gameobject_loot_template l ON l.Entry=t.Data1 AND l.Item=o.ObjectID AND l.Reference=0 AND l.Currency=0 AND l.GroupId=0
WHERE (t.entry=209825 AND o.QuestID=29756) OR (t.entry=209974 AND o.QuestID=30466)
ORDER BY t.entry;
SELECT id, COUNT(*) FROM gameobject WHERE map=870 AND zoneId=5785 AND id IN(209825,209974) GROUP BY id ORDER BY id;
SELECT id, COUNT(*) FROM (SELECT id, quest FROM creature_queststarter UNION ALL SELECT id, quest FROM creature_questender) q
WHERE (id=55614 AND quest=29756) OR (id=57108 AND quest=30466) GROUP BY id ORDER BY id;
SELECT entryorguid,id,event_type,event_flags,event_param1,action_type,action_param1 FROM smart_scripts
WHERE source_type=0 AND entryorguid IN (59296,59740) AND event_type=8 ORDER BY entryorguid,id;
SELECT Entry,Item,Chance,QuestRequired FROM gameobject_loot_template WHERE Entry=24301 AND Item=38326;
'@

function Invoke-WorldSql([string]$Sql) {
    $previousPassword = $env:MYSQL_PWD
    try {
        $env:MYSQL_PWD = $connection[3]
        $Sql | & $MySql --no-defaults --batch --skip-column-names --default-character-set=utf8mb4 `
            "--host=$($connection[0])" "--port=$($connection[1])" "--user=$($connection[2])" "--database=$($connection[4])"
        if ($LASTEXITCODE) { throw "World SQL exited with $LASTEXITCODE" }
    } finally {
        $env:MYSQL_PWD = $previousPassword
    }
}

$common = @(
    "209825`t26", "209974`t5", "55614`t2", "57108`t2",
    "59296`t0`t8`t1`t113949`t33`t59296", "59740`t0`t8`t1`t113949`t33`t59296",
    "24301`t38326`t100`t1"
)
$baseline = @(
    "209825`t50`t259`t40481`t29756`t75214`t10`t0`t0`t0`t0`t0`t0`t0",
    "209974`t3`t1714`t41426`t30466`t79884`t1`t0`t0`t0`t0`t0`t0`t0"
) + $common
$repaired = @(
    "209825`t50`t259`t40481`t29756`t75214`t10`t75214`t10`t100`t1`t1`t1`t1",
    "209974`t3`t1714`t41426`t30466`t79884`t1`t0`t0`t100`t1`t1`t1`t1"
) + $common
$expectedLive = if ($VerifyLiveData) { $repaired } else { $baseline }
$live = @(Invoke-WorldSql $checks)
if (($live -join "`n") -cne ($expectedLive -join "`n")) { throw 'Unexpected live Jade Forest quest or treasure data' }

$shadow = @(Invoke-WorldSql @"
CREATE TEMPORARY TABLE quest_fixture LIKE quest_template;
INSERT INTO quest_fixture SELECT * FROM quest_template WHERE ID IN(29756,30466);
CREATE TEMPORARY TABLE quest_template LIKE quest_fixture;
INSERT INTO quest_template SELECT * FROM quest_fixture;
UPDATE quest_template SET ItemDrop1=0,ItemDropQuantity1=0 WHERE ID=29756;
CREATE TEMPORARY TABLE loot_fixture LIKE gameobject_loot_template;
INSERT INTO loot_fixture SELECT * FROM gameobject_loot_template WHERE Entry IN(24301,40481,41426);
CREATE TEMPORARY TABLE gameobject_loot_template LIKE loot_fixture;
INSERT INTO gameobject_loot_template SELECT * FROM loot_fixture;
DELETE FROM gameobject_loot_template WHERE (Entry=40481 AND Item=75214) OR (Entry=41426 AND Item=79884);
$checks
$migration
$checks
$migration
$checks
"@)
$expected = $baseline + $repaired + $repaired
if (($shadow -join "`n") -cne ($expected -join "`n")) { throw 'Expected both missing routes to be restored with the same results on reapplication' }
'PASS: two missing Jade Forest treasure routes reproduced and repaired, with repeat application and original questgiver, spell-hit and nearby loot rows preserved.'
if ($VerifyLiveData) { 'PASS: both treasure routes are present in the deployed world data.' }

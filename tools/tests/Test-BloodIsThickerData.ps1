param(
    [string]$ConfigFile = "$PSScriptRoot/../../build-extractors/bin/Release/worldserver.conf",
    [string]$MySql = 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe',
    [string]$MigrationFile = "$PSScriptRoot/../../sql/updates/world/2026_12_03_06_blood_is_thicker.sql",
    [switch]$VerifyLiveData
)

$ErrorActionPreference = 'Stop'
$migration = Get-Content -Raw -LiteralPath $MigrationFile
$connection = (Get-Content -LiteralPath $ConfigFile | Where-Object { $_ -match '^WorldDatabaseInfo\s*=' }).Split('"')[1].Split(';')
$check = @'
SELECT t.entry,t.type,t.Data1,IFNULL(l.Chance,0),IFNULL(l.QuestRequired,0),IFNULL(l.MinCount,0),IFNULL(l.MaxCount,0)
FROM gameobject_template t LEFT JOIN gameobject_loot_template l ON l.Entry=t.Data1 AND l.Item=45905
WHERE t.entry=194479;
SELECT z.Entry,z.Item,z.Chance,z.QuestRequired FROM fishing_loot_template z WHERE z.Item=45905 ORDER BY z.Entry;
SELECT COUNT(*) FROM spell_script_names WHERE spell_id=63471 AND ScriptName='spell_spawn_blood_pool';
SELECT COUNT(*) FROM spell_script_names WHERE spell_id=46221 AND ScriptName='spell_gen_animal_blood';
SELECT entryorguid,target_type,target_param1 FROM smart_scripts
WHERE source_type=0 AND event_type=6 AND action_type=11 AND action_param1=46221 ORDER BY entryorguid;
SELECT ID,ObjectID,Amount FROM quest_objectives WHERE QuestID=13833 AND Type=1;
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

$live = @(Invoke-WorldSql $check)
$shape = @('^194479\t25\t27003\t', '^3537\t45905\t', '^4395\t45905\t', '^[01]$', '^1$',
    '^24613\t', '^24614\t', '^25482\t', '^25488\t', '^25743\t', '^\d+\t45905\t5$')
if ($live.Count -ne $shape.Count) { throw 'Unexpected blood-pool, fishing or death records' }
for ($index=0; $index -lt $shape.Count; ++$index) {
    if ($live[$index] -notmatch $shape[$index]) { throw "Unexpected Blood Is Thicker live row $index" }
}
$baseline = @($live)
$baseline[0] = "194479`t25`t27003`t0`t0`t0`t0"
$baseline[3] = '0'
$repaired = @($live)
$repaired[0] = "194479`t25`t27003`t100`t1`t1`t1"
$repaired[3] = '1'
for ($index=5; $index -le 9; ++$index) {
    $entry = $live[$index].Split("`t")[0]
    $baseline[$index] = "$entry`t7`t0"
    $repaired[$index] = "$entry`t130`t100"
}
$expectedLive = if ($VerifyLiveData) { $repaired } else { $baseline }
if (($live -join "`n") -cne ($expectedLive -join "`n")) { throw 'Live blood-pool route differs from the selected baseline or repair' }

$shadow = @(Invoke-WorldSql @"
CREATE TEMPORARY TABLE original_pool_loot LIKE gameobject_loot_template;
INSERT INTO original_pool_loot SELECT * FROM gameobject_loot_template WHERE Entry IN (194479,27003);
CREATE TEMPORARY TABLE gameobject_loot_template LIKE original_pool_loot;
INSERT INTO gameobject_loot_template SELECT * FROM original_pool_loot;
DELETE FROM gameobject_loot_template WHERE Entry=27003 AND Item=45905;
CREATE TEMPORARY TABLE original_blood_spells LIKE spell_script_names;
INSERT INTO original_blood_spells SELECT * FROM spell_script_names WHERE spell_id IN (46221,63471);
CREATE TEMPORARY TABLE spell_script_names LIKE original_blood_spells;
INSERT INTO spell_script_names SELECT * FROM original_blood_spells;
DELETE FROM spell_script_names WHERE spell_id=63471 AND ScriptName='spell_spawn_blood_pool';
CREATE TEMPORARY TABLE original_blood_casts LIKE smart_scripts;
INSERT INTO original_blood_casts SELECT * FROM smart_scripts WHERE source_type=0 AND event_type=6 AND action_type=11 AND action_param1=46221;
CREATE TEMPORARY TABLE smart_scripts LIKE original_blood_casts;
INSERT INTO smart_scripts SELECT * FROM original_blood_casts;
UPDATE smart_scripts SET target_type=7,target_param1=0 WHERE entryorguid IN (24613,24614,25482,25488,25743);
$check
$migration
$check
$migration
$check
"@)
$expected = $baseline + $repaired + $repaired
if (($shadow -join "`n") -cne ($expected -join "`n")) { throw 'Expected repaired fishing-hole loot and owner-resolving death casts on both migration passes' }
'PASS: the original missing treasure route is reproduced, both migration passes preserve ordinary fishing, and live data matches the selected stage.'

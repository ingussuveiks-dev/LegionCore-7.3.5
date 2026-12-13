param(
    [string]$Mysql = 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe'
)

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$runtime = Join-Path $repo 'build-extractors/bin/Release'
$settings = [IO.File]::ReadAllText((Join-Path $runtime 'worldserver.conf'))
$world = [regex]::Match($settings, '(?m)^WorldDatabaseInfo\s*=\s*"127\.0\.0\.1;3306;([^;\r\n]+);([^;\r\n]*);legion_world"')
if (!$world.Success) {
    throw 'The canonical local Legion world connection is required'
}

$query = @'
START TRANSACTION READ ONLY;
WITH flights AS (
    SELECT 2 AS MenuOption, 0 AS ActionId, 164244 AS Spell, 81488 AS Credit, 34676 AS Quest, 0 AS Branch
    UNION ALL SELECT 2, 0, 164244, 81488, 37183, 1
    UNION ALL SELECT 3, 2, 164269, 81525, 34674, 0
    UNION ALL SELECT 3, 2, 164269, 81525, 37184, 1
)
SELECT 'flight', f.Quest, COUNT(*)
FROM flights f
JOIN gossip_menu_option option_row ON option_row.MenuID = 16597 AND option_row.OptionID = f.MenuOption
JOIN quest_objectives objective ON objective.QuestID = f.Quest AND objective.ObjectID = f.Credit
    AND objective.Type = 0 AND objective.Amount = 1 AND (objective.Flags & 4) <> 0
JOIN smart_scripts action_row ON action_row.entryorguid = 81103 AND action_row.source_type = 0 AND action_row.id = f.ActionId
    AND action_row.event_type = 62 AND action_row.event_param1 = 16597 AND action_row.event_param2 = f.MenuOption
    AND action_row.action_type = 85 AND action_row.action_param1 = f.Spell AND action_row.target_type = 7
JOIN conditions menu_gate ON menu_gate.SourceTypeOrReferenceId = 15 AND menu_gate.SourceGroup = 16597
    AND menu_gate.SourceEntry = f.MenuOption AND menu_gate.ElseGroup = f.Branch AND menu_gate.ConditionValue1 = f.Quest
    AND menu_gate.ConditionTypeOrReference = 28 AND menu_gate.ConditionTarget = 0 AND menu_gate.NegativeCondition = 0
JOIN conditions action_gate ON action_gate.SourceTypeOrReferenceId = 22 AND action_gate.SourceGroup = f.ActionId + 1
    AND action_gate.SourceEntry = 81103 AND action_gate.SourceId = 0 AND action_gate.ElseGroup = f.Branch
    AND action_gate.ConditionTypeOrReference = 28 AND action_gate.ConditionTarget = 0
    AND action_gate.ConditionValue1 = f.Quest AND action_gate.NegativeCondition = 0
GROUP BY f.Quest
ORDER BY f.Quest;
SELECT 'origin', spawn.map, spawn.guid
FROM creature spawn JOIN creature_template template_row ON template_row.entry = spawn.id
WHERE spawn.id = 81103 AND template_row.gossip_menu_id = 16597 AND (template_row.npcflag & 8192) <> 0
ORDER BY spawn.map;
ROLLBACK;
'@

$defaults = [IO.Path]::GetTempFileName()
try {
    [IO.File]::WriteAllLines($defaults, @(
        '[client]', 'host=127.0.0.1', 'port=3306', 'database=legion_world',
        "user=$($world.Groups[1].Value)", "password=$($world.Groups[2].Value)"
    ))
    $result = @($query | & $Mysql "--defaults-extra-file=$defaults" --batch --skip-column-names --connect-timeout=3)
    if ($LASTEXITCODE) {
        throw 'Could not verify the live Lunarfall data'
    }
}
finally {
    Remove-Item -LiteralPath $defaults
}

$expected = @(
    "flight`t34674`t1", "flight`t34676`t1", "flight`t37183`t1", "flight`t37184`t1",
    "origin`t1158`t351743", "origin`t1159`t261401", "origin`t1331`t261090"
)
if ($result.Count -ne $expected.Count -or (Compare-Object $result $expected)) {
    throw "Lunarfall's live menu, action, objective or placement data did not match"
}
Write-Output 'PASS all four Lunarfall quest-flight data paths and the three original Dungar placements'

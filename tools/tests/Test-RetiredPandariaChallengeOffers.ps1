param(
    [string]$ConfigFile = "$PSScriptRoot/../../build-extractors/bin/Release/worldserver.conf",
    [string]$MySql = 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe',
    [switch]$VerifyLiveData
)

$ErrorActionPreference = 'Stop'
$migration = Get-Content -Raw -LiteralPath "$PSScriptRoot/../../sql/updates/world/2026_12_03_13_retired_pandaria_challenge_offers.sql"
$setting = Get-Content -LiteralPath $ConfigFile | Where-Object { $_ -match '^WorldDatabaseInfo\s*=' }
$dbHost, $dbPort, $dbUser, $dbPassword, $dbSchema = $setting.Split('"')[1].Split(';')
$checks = @'
SELECT COUNT(*) FROM creature_queststarter WHERE quest IN (31519,31520,31522,31523,31524,31525,31526,31527,31528,31998,32000,32001,32002,32003,32004,32005,32006,32007);
SELECT COUNT(*) FROM creature_queststarter WHERE quest IN (32837,32839,32841,32843,32845,32847,32849,32851,32853,32855,32857,32859);
SELECT COUNT(*) FROM creature_questender WHERE quest IN (31519,31520,31522,31523,31524,31525,31526,31527,31528,31998,32000,32001,32002,32003,32004,32005,32006,32007);
SELECT COUNT(*) FROM creature_questender WHERE quest IN (32837,32839,32841,32843,32845,32847,32849,32851,32853,32855,32857,32859);
SELECT COUNT(*) FROM quest_objectives WHERE QuestID IN (31519,31520,31522,31523,31524,31525,31526,31527,31528,31998,32000,32001,32002,32003,32004,32005,32006,32007,32837,32839,32841,32843,32845,32847,32849,32851,32853,32855,32857,32859);
SELECT COUNT(*) FROM creature_queststarter WHERE (id,quest) IN ((60578,31355),(58646,30254));
'@

function Invoke-WorldSql([string]$sql) {
    $previousPassword = $env:MYSQL_PWD
    try {
        $env:MYSQL_PWD = $dbPassword
        $sql | & $MySql --no-defaults --batch --skip-column-names --default-character-set=utf8mb4 `
            "--host=$dbHost" "--port=$dbPort" "--user=$dbUser" "--database=$dbSchema"
        if ($LASTEXITCODE) { throw "World SQL exited with $LASTEXITCODE" }
    } finally { $env:MYSQL_PWD = $previousPassword }
}

$baseline = @('18','24','18','24','30','2')
$repaired = @('0','0','18','24','30','2')
$actual = @(Invoke-WorldSql "START TRANSACTION READ ONLY;`n$checks`nROLLBACK;")
$expected = if ($VerifyLiveData) { $repaired } else { $baseline }
if (($actual -join ',') -cne ($expected -join ',')) { throw "Unexpected challenge data: $($actual -join ',')" }

$actual = @(Invoke-WorldSql @"
CREATE TEMPORARY TABLE quest_starters_fixture SELECT * FROM creature_queststarter
WHERE id IN (63994,64028,70751,70752,60578,58646);
CREATE TEMPORARY TABLE creature_queststarter LIKE quest_starters_fixture;
INSERT INTO creature_queststarter SELECT * FROM quest_starters_fixture;
$checks
$migration
$checks
$migration
$checks
"@)
$expected = $expected + $repaired + $repaired
if (($actual -join ',') -cne ($expected -join ',')) { throw "Challenge migration changed an unrelated offer or historical receiver: $($actual -join ',')" }
'PASS Pandaria Challenge Mode and pre-Legion Brawler quest offers, historical objectives and turn-ins, retained dungeon and farm offers, repeat migration'

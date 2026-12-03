param(
    [string]$ConfigFile = "$PSScriptRoot/../../build-extractors/bin/Release/worldserver.conf",
    [string]$MySql = 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe',
    [switch]$VerifyLiveData
)

$ErrorActionPreference = 'Stop'
$migration = Get-Content -Raw -LiteralPath "$PSScriptRoot/../../sql/updates/world/2026_12_03_04_suspicious_villager_reset_link.sql"
$connection = (Get-Content -LiteralPath $ConfigFile | Where-Object { $_ -match '^WorldDatabaseInfo\s*=' }).Split('"')[1].Split(';')
$scope = '(entryorguid=120144 AND source_type=0) OR (entryorguid=12014400 AND source_type=9)'
$query = "SELECT * FROM smart_scripts WHERE $scope ORDER BY source_type,entryorguid,id;"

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

$live = @(Invoke-WorldSql $query)
if ($live.Count -ne 8) { throw 'Expected six creature events and two timed-list actions' }
$expectedLiveLink = if ($VerifyLiveData) { 0 } else { 2 }
if ($live[1] -notmatch "^120144`t0`t1`t$expectedLiveLink`t`t25`t0`t100`t0`t0`t0`t0`t0`t0`t42`t1`t0`t") {
    throw "Expected RESET to set the 1 HP floor with link=$expectedLiveLink"
}
$unchangedActions = @(
    '^120144\t0\t2\t3\t\t2\t0\t100\t0\t0\t1\t0\t0\t0\t2\t35\t',
    '^120144\t0\t3\t4\t\t61\t0\t100\t0\t0\t0\t0\t0\t0\t80\t12014400\t',
    '^120144\t0\t4\t0\t\t61\t0\t100\t0\t0\t0\t0\t0\t0\t1\t1\t',
    '^120144\t0\t5\t0\t\t11\t0\t100\t0\t0\t0\t0\t0\t0\t2\t14\t',
    '^12014400\t9\t0\t0\t\t0\t0\t100\t0\t0\t0\t0\t0\t0\t33\t120144(?:\t0){5}\t18\t15\t',
    '^12014400\t9\t1\t0\t\t0\t0\t100\t0\t0\t0\t0\t0\t0\t41\t5500\t'
)
for ($index = 0; $index -lt $unchangedActions.Count; ++$index) {
    if ($live[$index + 2] -notmatch $unchangedActions[$index]) {
        throw "Unexpected original combat action at row $($index + 2)"
    }
}

# Copy the rows before a session-local table shadows smart_scripts.
$postMigration = @(Invoke-WorldSql @"
CREATE TEMPORARY TABLE villager_fixture LIKE smart_scripts;
INSERT INTO villager_fixture SELECT * FROM smart_scripts WHERE $scope;
CREATE TEMPORARY TABLE smart_scripts LIKE villager_fixture;
INSERT INTO smart_scripts SELECT * FROM villager_fixture;
UPDATE smart_scripts SET link=2 WHERE entryorguid=120144 AND source_type=0 AND id=1;
$migration
SELECT ROW_COUNT();
$query
$migration
SELECT ROW_COUNT();
$query
"@)
$expected = @($live)
$expected[1] = $expected[1] -replace '^120144\t0\t1\t2\t', "120144`t0`t1`t0`t"
if ($postMigration.Count -ne 18 -or $postMigration[0] -ne '1' -or $postMigration[9] -ne '0' -or
    ($postMigration[1..8] -join "`n") -cne ($expected -join "`n") -or
    ($postMigration[10..17] -join "`n") -cne ($expected -join "`n")) {
    throw 'Migration must repair exactly the RESET edge and leave the surrender chain intact on repeat'
}
'PASS: invalid RESET link repaired in shadow data, surrender and timed actions unchanged, second application writes zero rows.'
if ($VerifyLiveData) { 'PASS: the deployed RESET row has link=0 and the original combat chain is present.' }

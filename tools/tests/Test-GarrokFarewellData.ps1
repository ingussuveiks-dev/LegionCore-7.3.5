param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/garrok-farewell-data")

$ErrorActionPreference = 'Stop'
$repository = (Resolve-Path "$PSScriptRoot/../..").Path
$evidence = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $evidence -Test {
    @"
START TRANSACTION READ ONLY;
SELECT entry,AIName,ScriptName FROM creature_template WHERE entry=80547;
SELECT id,event_param1,action_type,action_param1,action_param2,target_type
FROM smart_scripts WHERE entryorguid=8054700 AND source_type=9 AND id BETWEEN 2 AND 4 ORDER BY id;
SELECT COUNT(*),MIN(id),MAX(id),SUM(action_type=41 AND action_param1=1000)
FROM smart_scripts WHERE entryorguid=8054700 AND source_type=9;
SELECT ObjectID,Amount,Flags FROM quest_objectives WHERE QuestID=34941 ORDER BY StorageIndex;
ROLLBACK;
"@ | Set-Content -LiteralPath "$evidence/readback.sql"

    $connection = ((Get-Content "$repository/build-extractors/bin/Release/worldserver.conf" |
        Where-Object { $_ -match '^WorldDatabaseInfo\s*=' }).Split('"')[1]).Split(';')
    $previousPassword = $env:MYSQL_PWD
    try {
        $env:MYSQL_PWD = $connection[3]
        $exitCode = & "$PSScriptRoot/Invoke-NativeSqlFiles.ps1" `
            -Executable 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe' `
            -Arguments @("--host=$($connection[0])", "--port=$($connection[1])", "--user=$($connection[2])",
                "--database=$($connection[4])", '--batch', '--skip-column-names') `
            -InputFile "$evidence/readback.sql" -OutputFile "$evidence/readback.tsv" -ErrorFile "$evidence/readback.stderr"
        if ($exitCode -or (Get-Item -LiteralPath "$evidence/readback.stderr").Length) {
            throw 'Garrok farewell readback failed'
        }
    }
    finally { $env:MYSQL_PWD = $previousPassword }

    $expected = @(
        ('80547 SmartAI npc_wod_garrok_farewell' -replace ' ', "`t"),
        ('2 8000 1 1 0 1' -replace ' ', "`t"),
        ('3 0 45 7 1 1' -replace ' ', "`t"),
        ('4 8000 85 162650 0 23' -replace ' ', "`t"),
        ('15 0 14 1' -replace ' ', "`t"),
        ('80540 1 0' -replace ' ', "`t"),
        ('80658 1 28' -replace ' ', "`t")
    )
    if (((Get-Content -LiteralPath "$evidence/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'Garrok binding, witness cue, next scene action or quest objectives differ'
    }
    'PASS Garrok second farewell cue, remaining scene and original optional objective'
}

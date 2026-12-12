param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/dark-side-terrace-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$evidence = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $evidence -Test {
    @'
START TRANSACTION READ ONLY;
SELECT QuestID,ObjectID,Amount FROM quest_objectives
WHERE QuestID IN (34054,35093) ORDER BY QuestID,ObjectID;
SELECT entry,phaseId FROM phase_definitions WHERE zoneId=6719 AND entry IN (35,36) ORDER BY entry;
SELECT event_type,action_type,action_param1 FROM smart_scripts
WHERE entryorguid=76290 AND source_type=0 AND id=0;
SELECT SourceTypeOrReferenceId,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,NegativeCondition
FROM conditions
WHERE (SourceTypeOrReferenceId=22 AND SourceGroup=1 AND SourceEntry=76290 AND SourceId=0)
   OR (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry IN (35,36) AND SourceId=0)
ORDER BY SourceTypeOrReferenceId,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionValue1;
ROLLBACK;
'@ | Set-Content -LiteralPath "$evidence/readback.sql"

    $connection = ((Get-Content "$repo/build-extractors/bin/Release/worldserver.conf" |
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
            throw 'The Dark Side of the Moon readback failed'
        }
    }
    finally { $env:MYSQL_PWD = $previousPassword }

    $expected = @(
        '34054 73313 1', '34054 74632 1', '35093 73313 1', '35093 74632 1',
        '35 4994', '36 4996', '10 80 7629000',
        '22 76290 0 9 0 34054 0',
        '22 76290 1 9 0 35093 0', '22 76290 1 14 0 34054 0',
        '23 35 0 8 0 34054 1', '23 35 0 14 0 34054 1',
        '23 35 1 8 0 35093 1', '23 35 1 14 0 34054 0', '23 35 1 14 0 35093 1',
        '23 36 0 14 0 34054 1',
        '23 36 1 14 0 34054 0', '23 36 1 28 0 35093 0'
    ) -replace ' ', "`t"

    if (((Get-Content -LiteralPath "$evidence/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'Terrace objectives, SmartAI entry or exact quest phase branches differ'
    }
    'PASS The Dark Side of the Moon terrace entry and reward branches'
}

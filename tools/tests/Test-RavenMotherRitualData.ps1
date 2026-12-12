param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/raven-mother-ritual-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$evidence = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $evidence -Test {
    @'
START TRANSACTION READ ONLY;
SELECT entryorguid,id,link,event_type,event_param1,action_type,action_param1,target_type
FROM smart_scripts WHERE (entryorguid=83649 AND source_type=0 AND id IN(11,18,19))
OR (entryorguid=7785701 AND source_type=9 AND id=8) ORDER BY entryorguid,source_type,id;
SELECT spell,area,quest_start,quest_start_status,autocast
FROM spell_area WHERE spell IN (172375,172791,173469) ORDER BY spell,area;
SELECT SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionTarget,
ConditionValue1,ConditionValue2,NegativeCondition FROM conditions
WHERE (SourceTypeOrReferenceId=22 AND SourceId=0 AND SourceEntry=80481 AND SourceGroup=2)
OR (SourceTypeOrReferenceId=13 AND SourceEntry IN (167447,173483))
ORDER BY SourceTypeOrReferenceId,SourceEntry,SourceGroup,ConditionTypeOrReference;
SELECT spell_trigger,spell_effect,type FROM spell_linked_spell WHERE spell_trigger=173002 AND spell_effect=167581;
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
            throw 'Call of the Raven Mother readback failed'
        }
    }
    finally { $env:MYSQL_PWD = $previousPassword }

    $expected = @(
        '83649 11 0 61 0 28 172375 23', '83649 18 19 60 359000 28 172791 23',
        '83649 19 11 61 0 28 173469 23', '7785701 8 0 0 0 28 172375 7',
        '172375 6722 35009 10 0', '172791 6722 35009 10 0', '173469 6722 35009 10 0',
        '13 1 167447 31 0 3 83649 0', '13 1 173483 31 0 3 83649 0', '22 2 80481 1 0 172375 0 1',
        '173002 167581 0'
    ) -replace ' ', "`t"

    if (((Get-Content -LiteralPath "$evidence/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'Ritual controller cleanup or original reagent and completion links differ'
    }
    'PASS ritual timeout, active-attempt guard, reagent targets, and completion link'
}

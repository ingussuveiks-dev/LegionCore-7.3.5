param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/the-eldest-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$evidence = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $evidence -Test {
    @'
START TRANSACTION READ ONLY;
SELECT 'controller', COUNT(*) FROM creature
WHERE guid=385175 AND id=231007 AND map=1116 AND phaseId='3374 3378';
SELECT 'nearby', COUNT(*) FROM conditions
WHERE SourceTypeOrReferenceId=22 AND SourceEntry=231007 AND SourceId=0 AND SourceGroup IN (1,2)
  AND ElseGroup=0 AND ConditionTypeOrReference=29 AND ConditionTarget=1
  AND ConditionValue1 IN (70863,74069) AND ConditionValue2=100 AND NegativeCondition=0;
SELECT 'intro', COUNT(*) FROM smart_scripts
WHERE entryorguid=7094100 AND source_type=9 AND target_type=19 AND target_param1=70863
  AND ((id=4 AND action_type=19 AND action_param1=256)
    OR (id=5 AND action_type=45 AND action_param1=3 AND action_param2=3));
SELECT 'reset-and-death', COUNT(*) FROM smart_scripts
WHERE entryorguid=70863 AND source_type=0
  AND ((id=6 AND event_type=25 AND action_type=18 AND action_param1=33024 AND target_type=1)
    OR (id=5 AND event_type=6 AND action_type=33 AND action_param1=74006 AND target_type=24));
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
            throw 'The Eldest SmartAI readback failed'
        }
    }
    finally { $env:MYSQL_PWD = $previousPassword }

    $expected = @("controller`t1", "nearby`t4", "intro`t2", "reset-and-death`t2")
    if (((Get-Content -LiteralPath "$evidence/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'The Eldest controller, immunity, attack, reset or death data differs'
    }
    'PASS The Eldest controller phases, confrontation, reset and death actions'
}

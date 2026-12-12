param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/pul-bladespire-flight-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$evidence = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $evidence -Test {
    & "$repo/tools/research/Read-BoostSpellEffects.ps1" -SpellIDs 150340 `
        -OutputPath "$evidence/spells.json" | Out-Null
    $effects = (Get-Content -LiteralPath "$evidence/spells.json" -Raw | ConvertFrom-Json).Effects
    $flight = @($effects | Where-Object { $_.EffectIndex -eq 0 })
    $credit = @($effects | Where-Object { $_.EffectIndex -eq 1 })
    if ($flight.Count -ne 1 -or $flight[0].Effect -ne 123 -or $flight[0].EffectMiscValues[0] -ne 4038 -or
        $credit.Count -ne 1 -or $credit[0].Effect -ne 90 -or $credit[0].EffectMiscValues[0] -ne 24378) {
        throw 'Pul native taxi or credit effect differs'
    }

    @'
START TRANSACTION READ ONLY;
SELECT c.guid,c.id,c.map,s.event_param1,s.event_param2,s.action_param1
FROM creature c JOIN smart_scripts s ON s.entryorguid=c.id AND s.source_type=0 AND s.event_type=62
WHERE c.guid=346578 AND s.event_param1=16276 AND s.event_param2=1 AND s.action_type=85;
SELECT ConditionValue1,ConditionTypeOrReference,NegativeCondition FROM conditions
WHERE SourceTypeOrReferenceId=15 AND SourceGroup=16276 AND SourceEntry=1;
SELECT QuestID,ObjectID,Type,Amount,Flags FROM quest_objectives WHERE ObjectID=24378;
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
            throw 'Pul quest-flight readback failed'
        }
    }
    finally { $env:MYSQL_PWD = $previousPassword }

    $expected = @('346578 76782 1116 16276 1 150340', '33473 9 0', '33473 24378 0 1 0') -replace ' ', "`t"
    if (((Get-Content -LiteralPath "$evidence/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'Pul placement, quest choice or required credit differs'
    }
    'PASS Pul native taxi, quest admission and required objective'
}

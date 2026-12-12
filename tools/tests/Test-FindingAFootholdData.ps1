param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/finding-a-foothold-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$evidence = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $evidence -Test {
    & "$repo/tools/research/Read-BoostSpellEffects.ps1" -SpellIDs 178783 `
        -OutputPath "$evidence/spells.json" | Out-Null
    $effects = (Get-Content -LiteralPath "$evidence/spells.json" -Raw | ConvertFrom-Json).Effects
    $complete = @($effects | Where-Object { $_.EffectIndex -eq 0 })
    if ($complete.Count -ne 1 -or $complete[0].Effect -ne 16 -or $complete[0].EffectMiscValues[0] -ne 34582) {
        throw 'Velen completion spell no longer identifies quest 34582'
    }

    @'
START TRANSACTION READ ONLY;
SELECT ID,SpecialFlags & 2 FROM quest_template_addon WHERE ID=34582;
SELECT ObjectID,Type,Amount,Flags FROM quest_objectives WHERE QuestID=34582;
SELECT id,event_type,event_param1,event_param2,action_type,action_param1,target_type
FROM smart_scripts WHERE entryorguid=79635 AND source_type=0 AND id IN(2,3) ORDER BY id;
SELECT COUNT(*) FROM smart_scripts WHERE action_type=15 AND action_param1=34582;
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
            throw 'Velen escort readback failed'
        }
    }
    finally { $env:MYSQL_PWD = $previousPassword }

    $expected = @('34582 2', '79697 0 1 0', '2 40 3 79635 33 79697 23',
        '3 40 3 79635 85 178783 23', '0') -replace ' ', "`t"
    if (((Get-Content -LiteralPath "$evidence/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'Velen escort credit, exploration flag or completion order differs'
    }
    'PASS Velen escort credit and native completion order'
}

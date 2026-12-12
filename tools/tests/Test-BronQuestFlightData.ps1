param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/bron-quest-flight-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$evidence = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $evidence -Test {
    & "$repo/tools/research/Read-BoostSpellEffects.ps1" -SpellIDs 164201,164317 `
        -OutputPath "$evidence/spells.json" | Out-Null
    $effects = (Get-Content -LiteralPath "$evidence/spells.json" -Raw | ConvertFrom-Json).Effects
    $routes = @(
        @{ Quest = 34681; Option = 1; Spell = 164201; Path = 4263; Credit = 81426 },
        @{ Quest = 34794; Option = 3; Spell = 164317; Path = 4270; Credit = 81563 }
    )
    $expected = foreach ($route in $routes) {
        $flight = @($effects | Where-Object { $_.SpellID -eq $route.Spell -and $_.EffectIndex -eq 0 })
        $credit = @($effects | Where-Object { $_.SpellID -eq $route.Spell -and $_.EffectIndex -eq 1 })
        if ($flight.Count -ne 1 -or $flight[0].Effect -ne 123 -or $flight[0].EffectMiscValues[0] -ne $route.Path -or
            $credit.Count -ne 1 -or $credit[0].Effect -ne 90 -or $credit[0].EffectMiscValues[0] -ne $route.Credit) {
            throw "Native taxi or milestone effect differs for $($route.Quest)"
        }
        $route.Quest,$route.Option,$route.Spell,$route.Credit -join "`t"
    }

    @"
START TRANSACTION READ ONLY;
SELECT q.QuestID, s.event_param2, s.action_param1, q.ObjectID
FROM quest_objectives q
JOIN conditions c ON c.SourceTypeOrReferenceId = 15 AND c.SourceGroup = 42010
 AND c.ConditionTypeOrReference = 28 AND c.ConditionValue1 = q.QuestID AND c.NegativeCondition = 0
JOIN smart_scripts s ON s.entryorguid = 79407 AND s.source_type = 0 AND s.event_type = 62
 AND s.event_param1 = c.SourceGroup AND s.event_param2 = c.SourceEntry AND s.action_type = 85 AND s.target_type = 7
WHERE q.QuestID IN (34681,34794) AND q.Type = 0 AND q.Amount = 1 AND q.Flags & 4
ORDER BY q.QuestID;
ROLLBACK;
"@ | Set-Content -LiteralPath "$evidence/readback.sql"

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
            throw 'Bron quest-flight readback failed'
        }
    }
    finally { $env:MYSQL_PWD = $previousPassword }

    if (((Get-Content -LiteralPath "$evidence/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'Bron gossip, taxi spells or optional quest objectives differ'
    }
    'PASS Bron gossip choices, native taxi effects and optional milestones'
}

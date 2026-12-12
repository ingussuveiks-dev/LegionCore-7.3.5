param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/when-all-is-aligned-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$evidence = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $evidence -Test {
    @'
START TRANSACTION READ ONLY;
SELECT 'attack-raven', COUNT(*) FROM creature_template
WHERE entry=82890 AND VehicleId=3716 AND AIName='SmartAI' AND ScriptName='npc_aligned_kaalu';
SELECT 'launch', COUNT(*) FROM npc_spellclick_spells WHERE npc_entry=86254 AND spell_id=174121 AND cast_flags=1;
SELECT 'projectile', COUNT(*) FROM creature_template_spell WHERE entry=82890 AND spell=166772;
SELECT 'objective', COUNT(*) FROM quest_objectives WHERE QuestID=35704 AND ObjectID=82806 AND Type=0 AND Amount=80 AND Flags=0;
SELECT 'return', COUNT(*) FROM smart_scripts WHERE entryorguid=8702301 AND source_type=9 AND target_type=23
  AND ((id=2 AND action_type=85 AND action_param1=175178)
    OR (id=3 AND action_type=62 AND action_param1=1116 AND ABS(target_x+491.53)<0.02
      AND ABS(target_y-1862.29)<0.02 AND ABS(target_z-43.2343)<0.02));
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
            throw 'When All Is Aligned data readback failed'
        }
    }
    finally { $env:MYSQL_PWD = $previousPassword }

    $expected = @("attack-raven`t1", "launch`t1", "projectile`t1", "objective`t1", "return`t2")
    if (((Get-Content -LiteralPath "$evidence/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'When All Is Aligned vehicle, objective, or return data differs'
    }
    'PASS When All Is Aligned uses the original launch, projectile, count, and return'
}

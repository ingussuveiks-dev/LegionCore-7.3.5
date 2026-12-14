param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/righteous-march-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$evidence = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $evidence -Test {
    @'
START TRANSACTION READ ONLY;
SELECT 'giver', COUNT(*) FROM creature WHERE guid=357510 AND id=75145 AND map=1116 AND phaseId='5010';
SELECT 'gossip', COUNT(*) FROM smart_scripts
WHERE entryorguid=7514500 AND source_type=9 AND id=0 AND action_type=85 AND action_param1=149625;
SELECT 'scene', COUNT(*) FROM spell_scene
WHERE MiscValue=720 AND SceneScriptPackageID=898 AND PlaybackFlags=21 AND ScriptName='scene_righteous_march_flight';
SELECT 'scripts', COUNT(*) FROM spell_script_names
WHERE spell_id=149625 AND ScriptName IN ('RighteousMarch::flight_spell','RighteousMarch::flight_aura');
SELECT 'timed-credit', COUNT(*) FROM smart_scripts
WHERE entryorguid=7514500 AND source_type=9 AND action_type=33 AND action_param1=72458;
SELECT 'aura-removal', COUNT(*) FROM spell_linked_spell WHERE spell_trigger=-149625 AND spell_effect=165484;
SELECT 'landing', COUNT(*) FROM spell_target_position
WHERE id=165484 AND target_map=1277 AND ABS(target_position_x-997.31079)<0.02
  AND ABS(target_position_y+2913.59033)<0.02 AND ABS(target_position_z-99.335495)<0.02;
SELECT 'credit', COUNT(*) FROM quest_objectives WHERE QuestID=33255 AND ObjectID=72458 AND Amount=1;
SELECT 'receiver', COUNT(*) FROM creature_questender WHERE quest=33255 AND id=72413;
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
            throw 'The Righteous March data readback failed'
        }
    }
    finally { $env:MYSQL_PWD = $previousPassword }

    $expected = @("giver`t1", "gossip`t1", "scene`t1", "scripts`t2", "timed-credit`t0", "aura-removal`t0",
        "landing`t1", "credit`t1", "receiver`t1")
    if (((Get-Content -LiteralPath "$evidence/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'The Righteous March flight, landing or reward data differs'
    }
    'PASS The Righteous March uses the original Maraad scene, landing and Akama reward'
}

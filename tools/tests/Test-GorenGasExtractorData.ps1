param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/goren-gas-extractor-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$out = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $out -Test {
    @'
START TRANSACTION READ ONLY;
SELECT spell_id,ScriptName FROM spell_script_names WHERE spell_id=161775;
SELECT ConditionValue2 FROM conditions
WHERE SourceTypeOrReferenceId=13 AND SourceEntry=161775 AND SourceGroup=1
  AND ConditionTypeOrReference=31 AND ConditionValue1=3 AND NegativeCondition=0
ORDER BY ConditionValue2;
SELECT COUNT(*) FROM smart_scripts
WHERE source_type=0 AND entryorguid=80013 AND event_type=8 AND event_param1=161775 AND action_type=41;
SELECT QuestID,ObjectID,Amount FROM quest_objectives WHERE QuestID IN(34579,34624) ORDER BY QuestID;
ROLLBACK;
'@ | Set-Content -LiteralPath "$out/readback.sql"

    $connection = ((Get-Content "$repo/build-extractors/bin/Release/worldserver.conf" |
        Where-Object { $_ -match '^WorldDatabaseInfo\s*=' }).Split('"')[1]).Split(';')
    $prior = $env:MYSQL_PWD
    try {
        $env:MYSQL_PWD = $connection[3]
        $code = & "$PSScriptRoot/Invoke-NativeSqlFiles.ps1" `
            -Executable 'C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe' `
            -Arguments @("--host=$($connection[0])", "--port=$($connection[1])", "--user=$($connection[2])",
                "--database=$($connection[4])", '--batch', '--skip-column-names') `
            -InputFile "$out/readback.sql" -OutputFile "$out/readback.tsv" -ErrorFile "$out/readback.stderr"
        if ($code -or (Get-Item -LiteralPath "$out/readback.stderr").Length) { throw 'Gas Extractor readback failed' }
    }
    finally { $env:MYSQL_PWD = $prior }

    $expected = @("161775`tspell_item_goren_gas_extractor", '79190', '80013', '80345', '1',
        "34579`t80194`t6", "34624`t80194`t6")
    if (((Get-Content -LiteralPath "$out/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'Gas Extractor spell binding, supported creatures, corpse cleanup, or quest objectives differ'
    }
    'PASS Gas Extractor spell binding, three supported creatures, cleanup on 80013 and both six-sample objectives'
}

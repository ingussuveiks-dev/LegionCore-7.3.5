param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/nightmare-in-the-tomb-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$out = [IO.Path]::GetFullPath($OutputDirectory)
& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $out -Test {
    @'
START TRANSACTION READ ONLY;
SELECT MiscValue, SceneScriptPackageID, PlaybackFlags, CustomDuration FROM spell_scene WHERE MiscValue=457;
SELECT id, event_type, action_type, action_param1, action_param2, target_type
FROM smart_scripts WHERE entryorguid=76745 AND source_type=0 ORDER BY id;
SELECT SourceGroup, ConditionTypeOrReference, ConditionValue1, ConditionValue2, ConditionValue3, NegativeCondition
FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=76745 AND SourceId=0 AND SourceGroup IN (1,3)
ORDER BY SourceGroup, ConditionTypeOrReference;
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
        if ($code -or (Get-Item -LiteralPath "$out/readback.stderr").Length) { throw 'Tomb of Souls SQL readback failed' }
    }
    finally { $env:MYSQL_PWD = $prior }

    $expected = @("457`t720`t16`t0", "0`t10`t80`t7674500`t2`t1", "1`t6`t45`t1`t1`t19", "2`t26`t80`t7674500`t2`t1",
        "1`t9`t33530`t0`t0`t0", "1`t41`t33530`t75112`t1`t1", "3`t9`t33530`t0`t0`t0", "3`t41`t33530`t75112`t1`t1")
    if (((Get-Content -LiteralPath "$out/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'Tomb of Souls scene, quest gates, or Tagar events differ'
    }
    'PASS Tomb of Souls scene, both guarded Tagar admission events, and the original death signal'
}

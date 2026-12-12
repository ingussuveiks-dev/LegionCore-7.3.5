param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/frenzied-manafeeders-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$out = [IO.Path]::GetFullPath($OutputDirectory)
& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $out -Test {
    @'
START TRANSACTION READ ONLY;
SELECT id,event_type,link,action_type,action_param1 FROM smart_scripts WHERE entryorguid=78390 AND source_type=0 ORDER BY id;
SELECT ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3 FROM conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=158647 ORDER BY ConditionTarget,ConditionTypeOrReference;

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
        if ($code -or (Get-Item -LiteralPath "$out/readback.stderr").Length) { throw 'Manafeeder readback failed' }
    }
    finally { $env:MYSQL_PWD = $prior }

    $expected = @("0`t8`t1`t41`t20000", "1`t61`t2`t36`t78598", "2`t61`t0`t24`t0",
        "9`t0`t34400`t0`t0", "31`t1`t3`t78390`t0", "36`t1`t0`t0`t0", "38`t1`t35`t4`t0")
    if (((Get-Content -LiteralPath "$out/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'Manafeeder cast gates or transformation order differ'
    }
    'PASS Manafeeder crystal admission and one-time transformation and cleanup'
}

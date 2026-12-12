param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/chogall-sanctum-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$evidence = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $evidence -Test {
    @'
START TRANSACTION READ ONLY;
SELECT entryorguid,id,link,event_type,action_type,action_param1,action_param2,target_type
FROM smart_scripts
WHERE (entryorguid=81822 AND source_type=0)
   OR (entryorguid IN (8182200,8182201) AND source_type=9 AND id IN (5,6,9,10))
   OR (entryorguid=81989 AND source_type=0 AND id=3)
ORDER BY entryorguid,source_type,id;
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
            throw "Cho'gall SmartAI readback failed"
        }
    }
    finally { $env:MYSQL_PWD = $previousPassword }

    $expected = @(
        '81822 0 0 10 80 8182200 0 1', '81822 1 0 10 80 8182201 0 1',
        '81822 2 0 25 11 165059 0 1', '81822 3 6 61 92 1 165059 1',
        '81822 4 0 1 75 170163 0 1', '81822 6 0 61 28 165059 0 1',
        '81989 3 0 6 33 82053 0 24',
        '8182200 5 3 0 1 1 0 1', '8182200 6 0 0 53 0 81822 1',
        '8182200 9 0 0 12 85276 1 8', '8182200 10 0 0 45 6 6 19',
        '8182201 5 3 0 1 1 0 1', '8182201 6 0 0 53 0 81822 1',
        '8182201 9 0 0 12 85315 1 8', '8182201 10 0 0 45 6 6 19'
    ) -replace ' ', "`t"

    if (((Get-Content -LiteralPath "$evidence/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw "Cho'gall channel, faction walk or Decimatus death sequence differs"
    }
    "PASS Cho'gall channel ends before both original faction walks"
}

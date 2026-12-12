param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/chains-of-iron-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$out = [IO.Path]::GetFullPath($OutputDirectory)
& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $out -Test {
    @'
START TRANSACTION READ ONLY;
SELECT id, link, event_type, event_param1, action_type, action_param1, action_param2, target_type, target_param1, target_param2
FROM smart_scripts WHERE entryorguid=82118 AND source_type=0 AND id IN (2,7,13) ORDER BY id;
SELECT g.guid, g.id, g.map, t.type, t.Data0, l.Item, l.QuestRequired
FROM gameobject g JOIN gameobject_template t ON t.entry=g.id JOIN gameobject_loot_template l ON l.Entry=t.Data1
WHERE g.guid=141123 AND l.Item=112680;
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
        if ($code -or (Get-Item -LiteralPath "$out/readback.stderr").Length) { throw 'Chains of Iron SQL readback failed' }
    }
    finally { $env:MYSQL_PWD = $prior }

    $expected = @("2`t0`t40`t2`t86`t52391`t0`t1`t0`t0", "7`t13`t40`t5`t28`t52391`t0`t1`t0`t0",
        "13`t0`t61`t0`t45`t3`t3`t19`t81254`t100", "141123`t231775`t1116`t3`t1691`t112680`t1")
    if (((Get-Content -LiteralPath "$out/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'Nisha mount/release/jump order or the Heart of the Magnaron lock differs'
    }
    'PASS Nisha mounts Brak and releases her before the jump, with the original Heart of the Magnaron loot and lock'
}

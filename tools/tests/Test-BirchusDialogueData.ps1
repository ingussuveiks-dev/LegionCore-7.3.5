param([string]$OutputDirectory = "$PSScriptRoot/../../.codex/birchus-dialogue-data")

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$out = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $out -Test {
    @'
START TRANSACTION READ ONLY;
SELECT entry,gossip_menu_id,ScriptName FROM creature_template WHERE entry=81723;
SELECT MenuID,OptionID,OptionBroadcastTextID,ActionMenuID FROM gossip_menu_option
WHERE MenuID IN (16662,16664,16665) ORDER BY MenuID,OptionID;
SELECT QuestID,ObjectID,Amount FROM quest_objectives
WHERE QuestID IN (33685,36437) AND ObjectID=81723 ORDER BY QuestID;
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
        if ($code -or (Get-Item -LiteralPath "$out/readback.stderr").Length) { throw 'Birchus dialogue readback failed' }
    }
    finally { $env:MYSQL_PWD = $prior }

    $expected = @("81723`t16662`tnpc_birchus_ambassador", "16662`t0`t84054`t16664",
        "16664`t0`t84058`t16665", "16665`t0`t84060`t0", "33685`t81723`t1", "36437`t81723`t1")
    if (((Get-Content -LiteralPath "$out/readback.tsv") -join "`n") -cne ($expected -join "`n")) {
        throw 'Birchus script binding, dialogue pages or faction objectives differ'
    }
    'PASS Birchus initial page, two transitions, final response and faction objectives'
}

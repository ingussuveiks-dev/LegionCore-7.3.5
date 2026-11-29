#requires -Version 7.0
param([Parameter(Mandatory)][string]$OutputDirectory, [switch]$VerifyLiveData)

$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath("$PSScriptRoot/../..")
$output = [IO.Path]::GetFullPath($OutputDirectory)
$migrationName = '2026_11_29_18_mosshoof_courser_text.sql'
$migration = Get-Content -Raw -LiteralPath "$repo/sql/updates/world/$migrationName"

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory "$output/diagnostics" -Test {
    & "$PSScriptRoot/Invoke-WithTemporarySqlReader.ps1" -EvidenceDirectory "$output/reader" -Test {
        $sql = @'
CREATE TEMPORARY TABLE original_text LIKE creature_text;
CREATE TEMPORARY TABLE original_smart LIKE smart_scripts;
INSERT INTO original_smart SELECT * FROM smart_scripts WHERE entryorguid=8761 AND source_type=0;
CREATE TEMPORARY TABLE creature_text LIKE original_text;
CREATE TEMPORARY TABLE smart_scripts LIKE original_smart;
INSERT INTO smart_scripts SELECT * FROM original_smart;
'@
        function Snapshot([string]$label) {
            "SELECT '$label',GroupID,ID,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,Text FROM creature_text WHERE CreatureID=8761 ORDER BY GroupID,ID;`n"
        }
        function Combat([string]$label) {
            "SELECT '$label',id,link,event_type,event_flags,event_param1,event_param2,action_type,action_param1,target_type FROM smart_scripts WHERE entryorguid=8761 AND source_type=0 ORDER BY id;`n"
        }
        $sql += (Snapshot baseline) + (Combat before) + $migration + (Snapshot repaired) + $migration + (Snapshot repeat) + (Combat after)
        $sql += @'
DELETE FROM creature_text;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,comment)
VALUES (8761,0,3,'Custom test line',14,0,100,'Fixture only');
'@
        $sql += $migration + (Snapshot custom) + "DELETE FROM creature_text; UPDATE smart_scripts SET link=0 WHERE entryorguid=8761 AND source_type=0 AND id=0;`n"
        $sql += $migration + (Snapshot detached)
        if ($VerifyLiveData) {
            $sql += 'DROP TEMPORARY TABLE creature_text,smart_scripts;' + (Snapshot live) + (Combat 'live-combat')
            $sql += "SELECT 'migration',hash,state FROM updates WHERE name='$migrationName';"
        }
        $sql += "SELECT 'DONE';"
        [IO.File]::WriteAllText("$output/replay.sql", $sql)
        $config = "$repo/build-extractors/bin/Release/worldserver.conf"
        $settings = (Select-String -LiteralPath $config -Pattern '^WorldDatabaseInfo\s*=').Line.Split('"')[1].Split(';')
        $options = @('--protocol=TCP','--default-character-set=utf8mb4','--batch','--raw','--skip-column-names',
            "--host=$($settings[0])","--port=$($settings[1])","--database=$($settings[4])","--user=$env:CODEX_SQL_READER_USER")
        $previousPassword = $env:MYSQL_PWD
        try {
            $env:MYSQL_PWD = $env:CODEX_SQL_READER_PASSWORD
            $exitCode = & "$PSScriptRoot/Invoke-NativeSqlFiles.ps1" -Executable C:/wamp64/bin/mariadb/mariadb11.4.9/bin/mariadb.exe `
                -Arguments $options -InputFile "$output/replay.sql" -OutputFile "$output/replay.tsv" -ErrorFile "$output/replay.stderr"
        } finally {
            $env:MYSQL_PWD = $previousPassword
        }
        if ($exitCode -ne 0 -or (Get-Item -LiteralPath "$output/replay.stderr").Length) { throw 'Mosshoof MariaDB replay failed' }
        $actual = Get-Content -LiteralPath "$output/replay.tsv"
        if ($actual[-1] -cne 'DONE') { throw 'Incomplete Mosshoof replay' }
        function Rows([string]$label) {
            $prefix = "$label`t"
            $actual | Where-Object { $_.StartsWith($prefix, [StringComparison]::Ordinal) } | ForEach-Object { $_.Substring($prefix.Length) }
        }

        $emote = "0`t0`t16`t0`t100`t0`t0`t0`t10677`t"
        $originalCombat = @(Rows before)
        if ($originalCombat.Count -ne 4 -or $originalCombat[0] -cne "0`t1`t2`t1`t0`t60`t11`t8599`t1" -or
            $originalCombat[1] -cne "1`t0`t61`t1`t0`t0`t1`t0`t1") { throw 'Unexpected Mosshoof combat link' }
        if (@(Rows baseline).Count -or (@(Rows repaired) -join "`n") -cne $emote -or (@(Rows repeat) -join "`n") -cne $emote) {
            throw 'Missing baseline or exactly one native emote after each application'
        }
        $customLine = "0`t3`t14`t0`t100`t0`t0`t0`t0`tCustom test line"
        if ((@(Rows custom) -join "`n") -cne $customLine -or @(Rows detached).Count -or
            ((Rows after) -join "`n") -cne ($originalCombat -join "`n")) { throw 'Custom dialogue or SmartAI preservation failed' }
        if ($VerifyLiveData) {
            $sha1 = [Convert]::ToHexString([Security.Cryptography.SHA1]::HashData([Text.Encoding]::UTF8.GetBytes($migration.Replace("`r`n", "`n"))))
            if ((Rows migration) -cne "$sha1`tRELEASED" -or (@(Rows live) -join "`n") -cne $emote -or
                ((Rows 'live-combat') -join "`n") -cne ($originalCombat -join "`n")) { throw 'Installed Mosshoof data mismatch' }
        }
        'PASS Mosshoof missing baseline, native emote, idempotency, changed link, custom text and original combat'
    }
}

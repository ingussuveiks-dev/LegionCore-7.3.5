#requires -Version 7.0
param([Parameter(Mandatory)][string]$OutputDirectory, [switch]$VerifyLiveData)

$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath("$PSScriptRoot/../..")
$out = [IO.Path]::GetFullPath($OutputDirectory)
$migrationName = '2026_11_28_20_azshara_combat_dialogue.sql'
$migration = Get-Content -Raw -LiteralPath "$repo/sql/updates/world/$migrationName"

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory "$out/diagnostics" -Test {
    & "$PSScriptRoot/Invoke-WithTemporarySqlReader.ps1" -EvidenceDirectory "$out/reader" -Test {
        $setup = @'
CREATE TEMPORARY TABLE original_text_shape LIKE creature_text;
CREATE TEMPORARY TABLE original_smart_shape LIKE smart_scripts;
CREATE TEMPORARY TABLE creature_text LIKE original_text_shape;
CREATE TEMPORARY TABLE smart_scripts LIKE original_smart_shape;
INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_flags,event_param1,event_param2,
    event_param3,event_param4,action_type,action_param1,target_type,comment) VALUES
    (36147,0,3,4,2,1,0,30,0,0,11,8599,1,'Enrage'),
    (36147,0,4,0,61,1,0,0,0,0,1,0,1,'Emote'),
    (36384,0,0,1,9,0,5,30,15000,18000,11,68664,2,'Zapper shot'),
    (36384,0,1,0,61,0,0,0,0,0,1,0,1,'Zapper text'),
    (36385,0,0,1,9,0,0,30,15000,18000,11,68658,2,'Netgun shot'),
    (36385,0,1,0,61,0,0,0,0,0,1,0,1,'Netgun text');
'@
        function Snapshot([string]$label) {
            "SELECT '$label',CreatureID,GroupID,ID,Type,Language,Probability,Emote,Duration,Sound,BroadcastTextID,Text FROM creature_text WHERE CreatureID IN(36147,36384,36385) AND GroupID=0 ORDER BY CreatureID,ID;`n"
        }
        function Triggers([string]$label) {
            "SELECT '$label',entryorguid,id,link,event_type,event_flags,event_param1,event_param2,event_param3,event_param4,action_type,action_param1,target_type FROM smart_scripts WHERE entryorguid IN(36147,36384,36385) AND source_type=0 AND ((entryorguid=36147 AND id IN(3,4)) OR (entryorguid<>36147 AND id IN(0,1))) ORDER BY entryorguid,id,link;`n"
        }
        $sql = $setup + (Snapshot baseline) + (Triggers before) + $migration + (Snapshot repaired) + $migration +
            (Snapshot repeated) + (Triggers after)
        $sql += @'
DELETE FROM creature_text;
INSERT INTO creature_text (CreatureID,GroupID,ID,Text,Type,Language,Probability,comment)
VALUES (36384,0,7,'Custom test line',14,0,80,'Fixture only');
UPDATE smart_scripts SET link=0 WHERE entryorguid=36385 AND source_type=0 AND id=0;
'@
        $sql += $migration + (Snapshot custom)
        if ($VerifyLiveData) {
            $sql += 'DROP TEMPORARY TABLE creature_text, smart_scripts;' + (Snapshot live) + (Triggers 'live-triggers')
            $sql += "SELECT 'migration',hash,state FROM updates WHERE name='$migrationName';"
        }
        $sql += "SELECT 'DONE';"
        [IO.File]::WriteAllText("$out/replay.sql", $sql)
        $settings = (Select-String -LiteralPath "$repo/build-extractors/bin/Release/worldserver.conf" -Pattern '^WorldDatabaseInfo\s*=').Line.Split('"')[1].Split(';')
        $options = @('--protocol=TCP','--default-character-set=utf8mb4','--batch','--raw','--skip-column-names',
            "--host=$($settings[0])","--port=$($settings[1])","--database=$($settings[4])","--user=$env:CODEX_SQL_READER_USER")
        $old = $env:MYSQL_PWD
        try {
            $env:MYSQL_PWD = $env:CODEX_SQL_READER_PASSWORD
            $exitCode = & "$PSScriptRoot/Invoke-NativeSqlFiles.ps1" -Executable 'C:/wamp64/bin/mariadb/mariadb11.4.9/bin/mariadb.exe' `
                -Arguments $options -InputFile "$out/replay.sql" -OutputFile "$out/replay.tsv" -ErrorFile "$out/replay.stderr"
        } finally { $env:MYSQL_PWD = $old }
        if ($exitCode -ne 0 -or (Get-Item -LiteralPath "$out/replay.stderr").Length) { throw 'MariaDB dialogue replay failed' }
        $actual = Get-Content -LiteralPath "$out/replay.tsv"
        if ($actual[-1] -cne 'DONE') { throw 'Incomplete MariaDB dialogue replay' }
        function Rows([string]$label) {
            $prefix = "$label`t"
            $actual | Where-Object { $_.StartsWith($prefix, [StringComparison]::Ordinal) } | ForEach-Object { $_.Substring($prefix.Length) }
        }

        $hippogryph = "36147`t0`t0`t16`t0`t100`t0`t0`t0`t10677`t"
        $expected = @($hippogryph)
        foreach ($gnome in 36384,36385) {
            $variant = 0
            foreach ($broadcast in 60200,36367,36368) {
                $expected += "$gnome`t0`t$variant`t12`t0`t50`t0`t0`t0`t$broadcast`t"
                ++$variant
            }
        }
        if (@(Rows baseline).Count) { throw 'Expected the original missing groups' }
        foreach ($state in 'repaired','repeated') {
            if (((Rows $state) -join "`n") -cne ($expected -join "`n")) { throw "Dialogue mismatch after $state application" }
        }
        if (((Rows custom) -join "`n") -cne "$hippogryph`n36384`t0`t7`t14`t0`t80`t0`t0`t0`t0`tCustom test line") {
            throw 'The migration changed a populated group or an unrelated trigger'
        }
        $triggers = (Rows before) -join "`n"
        if (((Rows after) -join "`n") -cne $triggers) { throw 'The combat trigger rows changed' }

        if ($VerifyLiveData) {
            $hash = [Convert]::ToHexString([Security.Cryptography.SHA1]::HashData([Text.Encoding]::UTF8.GetBytes($migration.Replace("`r`n", "`n"))))
            if ((Rows migration) -cne "$hash`tRELEASED" -or ((Rows live) -join "`n") -cne ($expected -join "`n") -or
                ((Rows 'live-triggers') -join "`n") -cne $triggers) { throw 'Installed data differs from the checked migration' }
        }
        'PASS seven combat texts, original combat triggers, repeat migration and populated-group/changed-link guards'
    }
}

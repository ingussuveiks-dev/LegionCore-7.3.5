param(
    [string]$MigrationPath = "$PSScriptRoot/../../sql/updates/world/2026_12_16_07_draenor_offer_map_points.sql",
    [Parameter(Mandatory = $true)][string]$EvidenceDirectory,
    [switch]$VerifyLiveData
)

$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot/../..").Path
$runtime = "$repo/build-extractors/bin/Release"
$EvidenceDirectory = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($EvidenceDirectory)
$migration = [IO.File]::ReadAllText((Resolve-Path -LiteralPath $MigrationPath).Path)
$boundary = $migration.IndexOf('-- Keep populated sets', [StringComparison]::Ordinal)
if ($boundary -lt 0) { throw 'The verified marker plan is missing' }
$plan = $migration.Substring(0, $boundary).Replace('START TRANSACTION;', '')
$scope = @([regex]::Matches($plan, '(?m)^    \((\d+),') | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique)
if ($scope.Count -ne 26) { throw 'Unexpected quest scope in the marker plan' }
$ids = $scope -join ','

$compare = @'
SELECT 'verified_coordinates', COUNT(*) FROM draenor_offer_poi_plan e JOIN quest_poi_points p
 ON e.QuestID=p.QuestID AND e.Idx1=p.Idx1 AND p.Idx2=0 AND p.X=e.X AND p.Y=e.Y AND p.VerifiedBuild=e.VerifiedBuild;
SELECT 'verified_definitions', COUNT(*) FROM draenor_offer_poi_plan e JOIN quest_poi b
 ON e.QuestID=b.QuestID AND e.Idx1=b.Idx1 AND b.BlobIndex=e.BlobIndex AND b.ObjectiveIndex=32
 AND b.MapID=1116 AND b.WorldMapAreaId=e.WorldMapAreaId AND b.Floor=e.Floor AND b.WoDUnk1=e.SpawnTrackingID;
DROP TEMPORARY TABLE draenor_offer_poi_plan;
'@

if ($VerifyLiveData) {
    $sql = $plan + $compare
    $expected = @("verified_coordinates`t35", "verified_definitions`t35")
} else {
    $sql = @"
CREATE TEMPORARY TABLE before_defs LIKE quest_poi;
INSERT INTO before_defs SELECT * FROM quest_poi WHERE QuestID IN ($ids);
CREATE TEMPORARY TABLE before_points LIKE quest_poi_points;
INSERT INTO before_points SELECT * FROM quest_poi_points WHERE QuestID IN ($ids);
CREATE TEMPORARY TABLE quest_poi LIKE before_defs;
INSERT INTO quest_poi SELECT * FROM before_defs;
CREATE TEMPORARY TABLE quest_poi_points LIKE before_points;
INSERT INTO quest_poi_points SELECT * FROM before_points;
$plan
SELECT 'original_empty', COUNT(*) FROM draenor_offer_poi_plan e LEFT JOIN quest_poi_points p USING (QuestID, Idx1)
 WHERE p.QuestID IS NULL;
DROP TEMPORARY TABLE draenor_offer_poi_plan;
$migration
$plan
$compare
SELECT 'points_added', (SELECT COUNT(*) FROM quest_poi_points)-(SELECT COUNT(*) FROM before_points);
SELECT 'old_points_lost', COUNT(*) FROM before_points p LEFT JOIN quest_poi_points current
 ON p.QuestID=current.QuestID AND p.Idx1=current.Idx1 AND p.Idx2=current.Idx2
 AND p.X=current.X AND p.Y=current.Y AND p.VerifiedBuild<=>current.VerifiedBuild WHERE current.QuestID IS NULL;
SELECT 'definitions_delta', (SELECT COUNT(*) FROM quest_poi)-(SELECT COUNT(*) FROM before_defs);
$migration
SELECT 'repeat_delta', (SELECT COUNT(*) FROM quest_poi_points)-(SELECT COUNT(*) FROM before_points);
DELETE FROM quest_poi_points;
INSERT INTO quest_poi_points SELECT * FROM before_points;
INSERT INTO quest_poi_points VALUES (33135,2,1,123,456,0);
UPDATE quest_poi SET Floor=1 WHERE QuestID=33269 AND Idx1=2;
INSERT INTO quest_poi SELECT QuestID, BlobIndex+10, Idx1, ObjectiveIndex, QuestObjectiveID, QuestObjectID,
 MapID, WorldMapAreaId, Floor, Priority, Flags, WorldEffectID, PlayerConditionID, WoDUnk1, AlwaysAllowMergingBlobs, VerifiedBuild
 FROM before_defs WHERE QuestID=33484 AND Idx1=1;
$migration
SELECT 'custom_preserved', COUNT(*) FROM quest_poi_points WHERE QuestID=33135 AND Idx1=2 AND Idx2=1 AND X=123 AND Y=456;
SELECT 'changed_or_partial_preserved', COUNT(*) FROM quest_poi_points WHERE (QuestID,Idx1) IN ((33135,2),(33269,2),(33484,1));
SELECT 'unrelated_sibling_restored', COUNT(*) FROM quest_poi_points WHERE QuestID=33484 AND Idx1=2 AND X=6585 AND Y=5625;
SELECT 'guarded_delta', (SELECT COUNT(*) FROM quest_poi_points)-(SELECT COUNT(*) FROM before_points);
"@
    $expected = @("original_empty`t35", "verified_coordinates`t35", "verified_definitions`t35", "points_added`t35",
        "old_points_lost`t0", "definitions_delta`t0", "repeat_delta`t35", "custom_preserved`t1",
        "changed_or_partial_preserved`t1", "unrelated_sibling_restored`t1", "guarded_delta`t33")
}

$setting = [regex]::Match([IO.File]::ReadAllText("$runtime/worldserver.conf"), '(?m)^WorldDatabaseInfo\s*=\s*"([^"\r\n]+)"')
$parts = $setting.Groups[1].Value.Split(';')
if ($parts.Count -ne 5 -or $parts[0] -ne '127.0.0.1' -or $parts[1] -ne '3306' -or $parts[4] -ne 'legion_world') {
    throw 'Expected the canonical world database connection'
}
& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $EvidenceDirectory -Test {
    $client = [Diagnostics.ProcessStartInfo]::new('C:/wamp64/bin/mysql/mysql8.4.13.1/bin/mysql.exe')
    $client.UseShellExecute = $false
    $client.RedirectStandardInput = $true
    $client.RedirectStandardOutput = $true
    $client.RedirectStandardError = $true
    $client.Environment['MYSQL_PWD'] = $parts[3]
    foreach ($arg in '--no-defaults','--protocol=TCP','--batch','--raw','--skip-column-names','-h',$parts[0],'-P',$parts[1],'-u',$parts[2],$parts[4]) {
        $client.ArgumentList.Add($arg)
    }
    $process = [Diagnostics.Process]::Start($client)
    try {
        $stdout = $process.StandardOutput.ReadToEndAsync()
        $stderr = $process.StandardError.ReadToEndAsync()
        $process.StandardInput.Write($sql)
        $process.StandardInput.Close()
        $process.WaitForExit()
        $output = $stdout.GetAwaiter().GetResult()
        $errors = $stderr.GetAwaiter().GetResult()
        [IO.File]::WriteAllText("$EvidenceDirectory/sql-output.tsv", $output)
        [IO.File]::WriteAllText("$EvidenceDirectory/sql-error.log", $errors)
        if ($process.ExitCode -ne 0 -or $errors) { throw 'The marker query reported SQL diagnostics' }
        $results = $output -split '\r?\n'
        foreach ($result in $expected) {
            if ($result -cnotin $results) { throw "Missing marker evidence: $result" }
        }
        $output.TrimEnd()
    } finally { $process.Dispose() }
}

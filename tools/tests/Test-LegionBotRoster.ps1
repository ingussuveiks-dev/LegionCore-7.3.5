param(
    [switch]$Apply,
    [string]$Client = 'C:/wamp64/bin/mysql/mysql5.7.44/bin/mysql.exe',
    [string]$OutputDirectory = "$PSScriptRoot/../../build-extractors/runtime-test/playerbots-roster"
)
$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath("$PSScriptRoot/../..")
$runtime = "$repo/build-extractors/bin/Release"
$out = [IO.Path]::GetFullPath($OutputDirectory)

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $out -RuntimeDirectories @($runtime) -Test {
    function Require-Offline {
        if (Get-Process worldserver,bnetserver -ErrorAction SilentlyContinue) {
            throw 'Server is running. Roster changes require the Legion server to be offline.'
        }
    }

    function Read-Connection([string]$key) {
        $match = [regex]::Match($config, "(?m)^$key\s*=\s*`"([^`"]+)`"")
        $values = $match.Groups[1].Value.Split(';')
        if ($values.Count -ne 5 -or $values[1] -notmatch '^\d+$' -or $values[4] -notmatch '^\w+$') {
            throw "Invalid Legion database setting $key"
        }
        return $values
    }

    function Invoke-LegionSql([string[]]$connection, [string]$sql, [string]$name) {
        $start = [Diagnostics.ProcessStartInfo]::new($Client)
        $start.UseShellExecute = $false
        $start.CreateNoWindow = $true
        $start.RedirectStandardInput = $true
        $start.RedirectStandardOutput = $true
        $start.RedirectStandardError = $true
        $start.Environment['MYSQL_PWD'] = $connection[3]
        @('--no-defaults', '--protocol=TCP', '--batch', '--skip-column-names', '-h', $connection[0],
            '-P', $connection[1], '-u', $connection[2], $connection[4]) | ForEach-Object { $start.ArgumentList.Add($_) }
        $process = [Diagnostics.Process]::Start($start)
        try {
            $stdout = $process.StandardOutput.ReadToEndAsync()
            $stderr = $process.StandardError.ReadToEndAsync()
            $process.StandardInput.WriteLine($sql)
            $process.StandardInput.Close()
            $process.WaitForExit()
            $result = $stdout.GetAwaiter().GetResult()
            $errors = $stderr.GetAwaiter().GetResult()
            [IO.File]::WriteAllText("$out/$name.stdout", $result)
            [IO.File]::WriteAllText("$out/$name.stderr", $errors)
            [IO.File]::WriteAllText("$out/$name.exit", [string]$process.ExitCode)
            if ($process.ExitCode -or $errors) { throw "Native SQL check failed. See $out/$name.stderr" }
            return $result.Trim()
        }
        finally { $process.Dispose() }
    }

    Require-Offline
    $config = [IO.File]::ReadAllText("$runtime/worldserver.conf")
    $account = [regex]::Match($config, '(?m)^LegionBot\.AccountId\s*=\s*(\d+)').Groups[1].Value
    if (!$account -or [uint32]$account -eq 0) { throw 'LegionBot.AccountId is disabled' }
    $auth = Read-Connection 'LoginDatabaseInfo'
    $characters = Read-Connection 'CharacterDatabaseInfo'
    $world = Read-Connection 'WorldDatabaseInfo'
    if ($auth[4] -ne 'legion_auth' -or $characters[4] -ne 'legion_characters' -or
        $world[4] -ne 'legion_world' -or $auth[1] -ne $characters[1] -or $world[1] -ne $characters[1]) {
        throw 'The installed Legion schemas and connection settings did not match'
    }
    $owner = Invoke-LegionSql $auth "SELECT COUNT(*) FROM account WHERE id=$account AND username='LEGIONBOTAI';" 'account'
    if ($owner -ne '1') { throw 'The configured account is not LEGIONBOTAI' }

    $scope = "c.account=$account AND c.guid BETWEEN 910000 AND 910071 AND c.name REGEXP '^Legion(av|hv)[a-b][a-z]$'"
    $verify = @"
SELECT COUNT(*), COUNT(DISTINCT c.map,c.specialization), COUNT(DISTINCT c.class), SUM(c.online)
FROM characters c JOIN character_homebind h ON h.guid=c.guid WHERE $scope;
SELECT COUNT(*) FROM characters c WHERE $scope
AND NOT EXISTS (SELECT 1 FROM legion_world.playercreateinfo i WHERE i.race=c.race AND i.class=c.class);
SELECT COUNT(*) FROM characters c JOIN character_honor h ON h.Guid=c.guid
WHERE $scope AND (h.PrestigeLevel > 0 OR h.HonorLevel >= 46);
"@
    $expected = "72`t72`t12`t0`n0`n72"
    $source = [IO.File]::ReadAllText("$repo/sql/custom/legion_playerbot_roster.sql")
    $body = $source -replace '(?m)^START TRANSACTION;\s*', '' -replace '(?m)^COMMIT;\s*$', ''
    Require-Offline
    $trial = Invoke-LegionSql $characters "SET @legionbot_account=$account; START TRANSACTION;`n$body`n$body`n$verify`nROLLBACK;" 'rollback'
    if ($trial.Replace("`r`n", "`n") -cne $expected) { throw "Roster/native creation verification failed in $out/rollback.stdout" }

    if ($Apply) {
        Require-Offline
        [void](Invoke-LegionSql $characters "SET @legionbot_account=$account;`n$source" 'apply')
        $live = Invoke-LegionSql $characters $verify 'readback'
        if ($live.Replace("`r`n", "`n") -cne $expected) { throw "Roster readback failed in $out/readback.stdout" }
    }
    'PASS 72 unique race/class/specialization rows with homebinds, PvP talent unlocks, two replays and native creation-data validation'
}

param(
    [Parameter(Mandatory = $true)][string]$Client,
    [Parameter(Mandatory = $true)][ValidateRange(1, 65535)][int]$Port,
    [Parameter(Mandatory = $true)][string]$User
)

$ErrorActionPreference = 'Stop'
$source = Get-Content -Raw -LiteralPath "$PSScriptRoot/../../src/server/scripts/Custom/LegionBotAI.cpp"
$start = $source.IndexOf('std::set<std::string> ReadLegionBotSettingsColumns()')
$end = $source.IndexOf('bool CanChangeLegionBotSettings(')
if ($start -lt 0 -or $end -le $start) { throw 'Bot settings SQL source not found' }
$source = $source.Substring($start, $end - $start)

function Get-SourceSql([string]$start) {
    $pattern = '(?s)((?:"[^"]*"\s*)+)'
    $match = [regex]::Matches($source, $pattern) | Where-Object { $_.Groups[1].Value.StartsWith('"' + $start) }
    if (@($match).Count -ne 1) { throw "Expected one SQL statement beginning with $start" }
    ([regex]::Matches($match.Groups[1].Value, '"([^"]*)"') | ForEach-Object { $_.Groups[1].Value }) -join ''
}

$metadata = Get-SourceSql 'SELECT COLUMN_NAME FROM information_schema.COLUMNS '
$create = Get-SourceSql 'CREATE TABLE IF NOT EXISTS `character_legionbot_settings`'
$add = Get-SourceSql 'ALTER TABLE `character_legionbot_settings` ADD COLUMN '
$read = Get-SourceSql 'SELECT level_mode, fixed_level, player_tank, assist_mode, hold_position FROM character_legionbot_settings'
$write = Get-SourceSql 'INSERT INTO character_legionbot_settings (guid, level_mode, fixed_level, player_tank, assist_mode, hold_position)'

$schema = 'legionbot_schema_test_' + [Guid]::NewGuid().ToString('N').Substring(0, 10)
$connectionOptions = @('--no-defaults', '--protocol=TCP', '--host=127.0.0.1', "--port=$Port", "--user=$User",
    '--connect-timeout=5', '--batch', '--skip-column-names')
$table = 'character_legionbot_settings'
$extraColumns = @('player_tank', 'assist_mode', 'hold_position')

function Invoke-Sql([string]$sql, [switch]$WithoutSchema) {
    $options = $connectionOptions
    if (!$WithoutSchema) { $options += "--database=$schema" }
    $result = & $Client @options "--execute=$sql"
    if ($LASTEXITCODE -ne 0) { throw "SQL exited with $LASTEXITCODE" }
    $result
}

function Update-TestSchema {
    Invoke-Sql $create
    $columns = @(Invoke-Sql $metadata)
    foreach ($column in $extraColumns) {
        if ($column -notin $columns) { Invoke-Sql ($add.Replace('%s', $column)) }
    }

    $actual = @((Invoke-Sql $metadata) | Sort-Object)
    $expected = @(('guid', 'level_mode', 'fixed_level') + $extraColumns | Sort-Object)
    if (($actual -join ',') -ne ($expected -join ',')) { throw "Wrong columns in $schema" }
}

function Confirm-Settings([string]$expected) {
    $actual = Invoke-Sql ($read.Replace('%u', '1'))
    if ($actual -ne $expected) { throw "Expected settings [$expected], got [$actual]" }
}

function Save-TestSettings {
    $values = [System.Collections.Generic.Queue[string]]::new([string[]]@('1', '1', '60', '0', '2', '1'))
    $statement = [regex]::Replace($write, '%u', [Text.RegularExpressions.MatchEvaluator]{param($match) $values.Dequeue()})
    if ($values.Count -ne 0) { throw 'Settings SQL did not use all supplied values' }
    Invoke-Sql $statement
}

$version = Invoke-Sql 'SELECT VERSION()' -WithoutSchema
Invoke-Sql "CREATE DATABASE $schema" -WithoutSchema
try {
    Update-TestSchema
    Save-TestSettings
    Confirm-Settings (@('1', '60', '0', '2', '1') -join [char]9)
    Update-TestSchema
    Confirm-Settings (@('1', '60', '0', '2', '1') -join [char]9)

    # Each mask represents the extra columns already present in an existing installation.
    for ($mask = 0; $mask -lt 8; $mask++) {
        Invoke-Sql "DROP TABLE $table"
        $columns = @('guid INT UNSIGNED PRIMARY KEY', 'level_mode TINYINT UNSIGNED NOT NULL DEFAULT 0',
            'fixed_level TINYINT UNSIGNED NOT NULL DEFAULT 1')
        $names = @('guid', 'level_mode', 'fixed_level')
        $values = @('1', '2', '90')
        $expected = @('2', '90')
        for ($i = 0; $i -lt $extraColumns.Count; $i++) {
            $column = $extraColumns[$i]
            if ($mask -band (1 -shl $i)) {
                $columns += "$column TINYINT UNSIGNED NOT NULL DEFAULT 0"
                $names += $column
                $values += '1'
                $expected += '1'
            }
            else { $expected += '0' }
        }

        Invoke-Sql "CREATE TABLE $table ($($columns -join ', ')) ENGINE=InnoDB"
        Invoke-Sql "INSERT INTO $table ($($names -join ', ')) VALUES ($($values -join ', '))"
        Update-TestSchema
        Confirm-Settings ($expected -join [char]9)
        Save-TestSettings
        Update-TestSchema
        Confirm-Settings (@('1', '60', '0', '2', '1') -join [char]9)
    }
    "PASS $version - fresh table and all eight existing column combinations"
}
finally {
    Invoke-Sql "DROP DATABASE $schema" -WithoutSchema
}

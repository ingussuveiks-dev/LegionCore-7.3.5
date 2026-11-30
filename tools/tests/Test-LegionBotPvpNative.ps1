param(
    [Parameter(Mandatory)][ValidateSet('Queue','Combat','Objectives')][string]$Stage,
    [Parameter(Mandatory)][string]$OutputDirectory
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/ServerDiagnosticLines.ps1"
$repo = [IO.Path]::GetFullPath("$PSScriptRoot/../..")
$runtime = "$repo/build-extractors/bin/Release"
$out = [IO.Path]::GetFullPath($OutputDirectory)
if (Get-Process worldserver,bnetserver -ErrorAction SilentlyContinue) { throw 'Run the native fixture while the realm is offline.' }
New-Item -ItemType Directory -Path "$out/logs" -Force | Out-Null
$config = [IO.File]::ReadAllText("$runtime/worldserver.conf")
$config = [regex]::Replace($config, '(?m)^LogsDir\s*=[^\r\n]*', ('LogsDir = "' + "$out/logs".Replace('\','/') + '"'))
$privateConfig = "$out/worldserver.conf"
[IO.File]::WriteAllText($privateConfig, $config, [Text.UTF8Encoding]::new($false))
$previousConfig = $env:LEGION_DIALOGUE_CONFIG
$previousStage = $env:LEGION_BOT_PVP_TEST_STAGE
$previousCompiler = $env:CL
$previousCompilerTail = $env:_CL_
try {
    $env:LEGION_DIALOGUE_CONFIG = $privateConfig
    $env:LEGION_BOT_PVP_TEST_STAGE = $Stage
    $env:CL = "$previousCompiler /DNDEBUG /I`"$repo/src/server/scripts/Legion`" /I`"$repo/src/server/scripts/Legion/MawofSouls`""
    $env:_CL_ = "$previousCompilerTail /std:c++20"
    Push-Location -LiteralPath $runtime
    try {
        & "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory "$out/evidence" -RuntimeDirectories @($out) -Test {
            & "$repo/tools/research/Read-LegionLegendaryCatalog.ps1" -SourceFile '../tests/LegionBotPvpNative.cpp' `
                -ProbeName LegionBotPvpNative -BuildDirectory $out -OutputFile "$out/native.stdout"
            $stdout = Get-Content -LiteralPath "$out/native.stdout" -Raw
            $output = $stdout -split '\r?\n'
            $output | Where-Object { $_ -match '^PASS ' }
            if ($output -notcontains "PASS LegionBot PvP $Stage stage") { throw 'Expected native PvP result missing.' }
            if (@(Get-ServerDiagnosticLines $stdout | Where-Object { $_ }).Count) {
                throw "Unexpected native diagnostic output: $out/native.stdout"
            }
        }
    }
    finally { Pop-Location }
}
finally {
    $env:LEGION_DIALOGUE_CONFIG = $previousConfig
    $env:LEGION_BOT_PVP_TEST_STAGE = $previousStage
    $env:CL = $previousCompiler
    $env:_CL_ = $previousCompilerTail
    Remove-Item -LiteralPath $privateConfig
}

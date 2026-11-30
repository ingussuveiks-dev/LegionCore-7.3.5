param([string]$OutputDirectory = "$PSScriptRoot/../../build-extractors/runtime-test/playerbots-equipment-native")
$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath("$PSScriptRoot/../..")
$out = [IO.Path]::GetFullPath($OutputDirectory)
$runtime = "$repo/build-extractors/bin/Release"

& "$PSScriptRoot/Invoke-WithRuntimeDiagnostics.ps1" -EvidenceDirectory $out -Test {
    $projectDir = "$repo/build-extractors/src/server/worldserver"
    [xml]$project = Get-Content "$projectDir/worldserver.vcxproj"
    $release = $project.Project.ItemDefinitionGroup | Where-Object Condition -like '*Release|x64*' | Select-Object -First 1
    $includes = @($release.ClCompile.AdditionalIncludeDirectories.Split(';') | Where-Object { $_ -and $_ -notlike '%*' })
    $includes += @("$repo/src/server/scripts/Custom", "$repo/dep/g3dlite/include", "$repo/dep/recastnavigation/Detour/Include",
        'C:/local/boost_1_85_0', 'C:/wamp64/bin/mysql/mysql5.7.44/include', 'C:/Program Files/OpenSSL-Win64/include')
    $libraries = $release.Link.AdditionalDependencies.Split(';') | Where-Object { $_ -and $_ -notlike '%*' } | ForEach-Object {
        if ($_ -like '..*') { [IO.Path]::GetFullPath((Join-Path $projectDir $_)) } else { $_ }
    }
    $vs = & "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $args = @('/nologo', '/EHsc', '/std:c++20', '/MD', '/DNOMINMAX', '/DWIN32_LEAN_AND_MEAN', '/D_WIN32_WINNT=0x0601', '/DBOOST_ALL_NO_LIB')
    $args += $includes | ForEach-Object { '/I"' + $_ + '"' }
    $args += @("`"$PSScriptRoot/LegionBotEquipmentNative.cpp`"", "/Fe`"$out/test.exe`"", "/Fo`"$out/test.obj`"", '/link', '/INCREMENTAL:NO')
    $args += $libraries | ForEach-Object { '"' + $_ + '"' }
    $command = "@echo off`ncall `"$vs/VC/Auxiliary/Build/vcvars64.bat`" >nul`ncl $($args -join ' ')`nexit /b %errorlevel%`n"
    [IO.File]::WriteAllText("$out/build.cmd", $command)
    & "$out/build.cmd"
    if ($LASTEXITCODE) { throw "Equipment test compilation failed ($LASTEXITCODE)" }
    $previousPath = $env:PATH
    try {
        $env:PATH = "$runtime;$previousPath"
        & "$out/test.exe" "$runtime/dbc/enUS/"
        if ($LASTEXITCODE) { throw "Equipment regression failed ($LASTEXITCODE)" }
    }
    finally { $env:PATH = $previousPath }
}

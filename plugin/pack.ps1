# Procedural Combat Scars - builds the test zip in plugin\dist (install it with Vortex)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$ver = '0.9.16'
$stage = "$root\dist\stage"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force "$stage\SKSE\Plugins", "$stage\Shaders\PCS", "$stage\Source\extern" | Out-Null
Copy-Item "$root\build\windows\x64\release\ProceduralCombatScars.dll", "$root\data\SKSE\Plugins\ProceduralCombatScars.ini", "$root\data\SKSE\Plugins\ProceduralCombatScars_Care.ini" "$stage\SKSE\Plugins\"
Copy-Item "$root\shaders\PCS\Scars.hlsli", "$root\shaders\PCS\Bake_vs.cso", "$root\shaders\PCS\Bake_ps.cso", "$root\shaders\PCS\Bake_slope.cso" "$stage\Shaders\PCS\"
Copy-Item -Recurse "$root\src", "$root\shaders", "$root\tools" "$stage\Source\"
Copy-Item "$root\xmake.lua", "$root\build.cmd" "$stage\Source\"
Copy-Item -Recurse "$root\..\extern\SKSEMenuFramework", "$root\..\extern\CoreImpactFramework" "$stage\Source\extern\"
Copy-Item "$root\data\ProceduralCombatScars_DISTR.ini" "$stage\"
Copy-Item "$root\LICENSE.txt", "$root\THIRD_PARTY.txt", "$root\LISEZMOI_TEST.md" "$stage\"
$zip = "$root\dist\ProceduralCombatScars_$ver.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path "$stage\*" -DestinationPath $zip
Remove-Item -Recurse -Force $stage
Get-Item $zip | Select-Object FullName, Length

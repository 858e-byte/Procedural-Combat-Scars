# Procedural Combat Scars - builds the test zip in plugin\dist (install it with Vortex) (Grudgeborn test build: with the API)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$ver = '0.9.25'
$stage = "$root\dist\stage"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force "$stage\SKSE\Plugins", "$stage\Shaders\PCS" | Out-Null
Copy-Item "$root\build\windows\x64\release\ProceduralCombatScars.dll", "$root\data\SKSE\Plugins\ProceduralCombatScars.ini", "$root\data\SKSE\Plugins\ProceduralCombatScars_Care.ini" "$stage\SKSE\Plugins\"
Copy-Item "$root\shaders\PCS\Scars.hlsli", "$root\shaders\PCS\Bake_vs.cso", "$root\shaders\PCS\Bake_ps.cso", "$root\shaders\PCS\Bake_slope.cso" "$stage\Shaders\PCS\"
# 16/12 (0.9.22): no source in the zip: it is on the git repository (SOURCE.txt says where)
Copy-Item "$root\data\ProceduralCombatScars_DISTR.ini" "$stage\"
Copy-Item "$root\LICENSE.txt", "$root\THIRD_PARTY.txt", "$root\SOURCE.txt" "$stage\"  # 16/12: the test plan stays on this machine
Copy-Item "$root\README_GRUDGEBORN.txt", "$root\src\CombatScarsAPI.h" "$stage\"  # the API's header and what to check
$zip = "$root\dist\ProceduralCombatScars_${ver}_grudgeborn.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path "$stage\*" -DestinationPath $zip
Remove-Item -Recurse -Force $stage
Get-Item $zip | Select-Object FullName, Length

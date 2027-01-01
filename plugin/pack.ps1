# Procedural Combat Scars - builds the test zip in plugin\dist (install it with Vortex)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$ver = [regex]::Match((Get-Content (Join-Path $PSScriptRoot 'xmake.lua') -Raw), 'set_version\("([0-9.]+)"\)').Groups[1].Value  # the DLL's own
if (-not $ver) { throw 'no version in xmake.lua' }
$stage = "$root\dist\stage"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force "$stage\SKSE\Plugins", "$stage\Shaders\PCS" | Out-Null
Copy-Item "$root\build\windows\x64\release\ProceduralCombatScars.dll", "$root\data\SKSE\Plugins\ProceduralCombatScars.ini", "$root\data\SKSE\Plugins\ProceduralCombatScars_Care.ini", "$root\data\SKSE\Plugins\ProceduralCombatScars_TRANSLATE_ME.txt" "$stage\SKSE\Plugins\"
Copy-Item "$root\shaders\PCS\Scars.hlsli", "$root\shaders\PCS\Bake_vs.cso", "$root\shaders\PCS\Bake_ps.cso", "$root\shaders\PCS\Bake_aside.cso", "$root\shaders\PCS\Bake_slope.cso" "$stage\Shaders\PCS\"
New-Item -ItemType Directory -Force "$stage\Shaders\ShaderBridge\Packs" | Out-Null
Copy-Item "$root\data\Shaders\ShaderBridge\Packs\ProceduralCombatScars.json" "$stage\Shaders\ShaderBridge\Packs\"  # 0.9.62: keeps t29 ours when the mod Shader Bridge hands out the slots
Copy-Item -Recurse "$root\data\SKSE\Plugins\SkyrimNet" "$stage\SKSE\Plugins\"  # 0.9.63: what SkyrimNet tells its characters of the wounds (by mixi66); read by SkyrimNet only
# 16/12 (0.9.22): no source in the zip: it is on the git repository (SOURCE.txt says where)
Copy-Item "$root\data\ProceduralCombatScars_DISTR.ini" "$stage\"
Copy-Item -Recurse "$root\data\meshes", "$root\data\textures" "$stage\"  # 0.9.37: our roll of bandage (models\make_roll.py)
Copy-Item "$root\LICENSE.txt", "$root\THIRD_PARTY.txt", "$root\SOURCE.txt" "$stage\"  # 16/12: the test plan stays on this machine
# nothing of the PC it was built on goes out: its user, its name, its folders, an address
$private = @($env:USERNAME, $env:COMPUTERNAME, $env:USERPROFILE, (Split-Path $root -Parent), '@gmail.') | Where-Object { $_ }
foreach ($f in Get-ChildItem -Recurse -File $stage) {
	$bytes = [IO.File]::ReadAllBytes($f.FullName)
	$text = [Text.Encoding]::GetEncoding(28591).GetString($bytes) -replace "`0", ''  # wide characters too
	foreach ($p in $private) {
		if ($text.IndexOf($p, [StringComparison]::OrdinalIgnoreCase) -ge 0) { throw "private information in $($f.Name): no zip made" }
	}
}
$zip = "$root\dist\ProceduralCombatScars_$ver.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path "$stage\*" -DestinationPath $zip
Remove-Item -Recurse -Force $stage
Get-Item $zip | Select-Object FullName, Length

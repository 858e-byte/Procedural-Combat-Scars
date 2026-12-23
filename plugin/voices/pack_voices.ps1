# Procedural Combat Scars - Voices: the optional add-on's zip (install with a mod manager, next to Procedural Combat Scars)
# Needs: gen run (dotnet run -c Release in gen), then the voices in out\ProceduralCombatScars - Voices\ProceduralCombatScars - Voices.bsa
# (0.9.38: one archive for both plugins; each sound is stored once, the voice types that borrow it point at it).
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$ver = (Select-String -Path "$root\..\xmake.lua" -Pattern 'set_version\("([^"]+)"\)').Matches[0].Groups[1].Value
$name = 'ProceduralCombatScars - Voices'
$src = "$root\out\$name"
$plugins = @(Get-ChildItem "$src\*.esp")
if ($plugins.Count -eq 0) { throw "no plugin: run gen first" }
# an archive older than the plugins: a line with a topic and no sound would be said in silence, with no text either
if (-not (Test-Path "$src\$name.bsa")) { throw "no voice archive yet: make the voices first" }
$lines = @(Get-Content "$root\lines.tsv" -Encoding UTF8 | Where-Object { $_ -and $_[0] -ne '#' }).Count
if (($plugins | Measure-Object LastWriteTime -Maximum).Maximum -gt (Get-Item "$src\$name.bsa").LastWriteTime) { throw "the plugins are newer than the voices: make the voices again" }
$stage = "$root\out\stage"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force $stage | Out-Null
Copy-Item $plugins.FullName $stage
Copy-Item "$src\$name.bsa" $stage
Copy-Item -Recurse "$src\SEQ" $stage
Copy-Item "$root\..\LICENSE.txt" $stage
@"
Procedural Combat Scars - Voices $ver (optional)

The $lines remarks people make about your wounds, voiced in English: lips move, the game's subtitles show.
Needs Procedural Combat Scars $ver or later. Without this add-on the same remarks show as text.
$($plugins.Count) light plugins (no master) and one archive. 4 base voices; enemies in a fight have 2 of their own, and Orcs, Khajiit and Argonians that of their race; the other voice types borrow the nearest one.
Replaces the older Voices add-on. From 0.9.27: remove that one first (its loose files are not needed any more).
Source: https://github.com/858e-byte/Procedural-Combat-Scars (plugin\voices).
"@ | Out-File "$stage\$name - README.txt" -Encoding utf8
$zip = "$root\..\dist\ProceduralCombatScars_Voices_$ver.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path "$stage\*" -DestinationPath $zip
Remove-Item -Recurse -Force $stage
Get-Item $zip | Select-Object FullName, Length

# Procedural Combat Scars - Voices: the optional add-on's zip (install with a mod manager, next to Procedural Combat Scars)
# Needs: gen run (dotnet run -c Release in gen), then the voices made into out\ProceduralCombatScars - Voices\Sound\Voice.
# Without voices it stops: the lines would be said with no sound.
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$ver = (Select-String -Path "$root\..\xmake.lua" -Pattern 'set_version\("([^"]+)"\)').Matches[0].Groups[1].Value
$name = 'ProceduralCombatScars - Voices'
$src = "$root\out\$name"
if (-not (Test-Path "$src\$name.esp")) { throw "no plugin: run gen first" }
$fuz = @(Get-ChildItem "$src\Sound\Voice" -Recurse -Filter *.fuz -ErrorAction SilentlyContinue)
if ($fuz.Count -eq 0) { throw "no voice files yet: make the voices first" }
$stage = "$root\out\stage"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force $stage | Out-Null
Copy-Item "$src\$name.esp" $stage
Copy-Item -Recurse "$src\SEQ" $stage
Copy-Item -Recurse "$src\Sound" $stage
Copy-Item "$root\..\LICENSE.txt" $stage
@"
Procedural Combat Scars - Voices $ver (optional)

The remarks people make about your wounds, voiced: their own voice type speaks, lips move, the game's subtitles show.
Needs Procedural Combat Scars $ver or later. Without this add-on the same remarks show as text.
One ESL plugin (no master), $($fuz.Count) voice files. 4 base voices; the other voice types borrow the nearest one.
Source: https://github.com/858e-byte/Procedural-Combat-Scars (plugin\voices).
"@ | Out-File "$stage\$name - README.txt" -Encoding utf8
$zip = "$root\..\dist\ProceduralCombatScars_Voices_$ver.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path "$stage\*" -DestinationPath $zip
Remove-Item -Recurse -Force $stage
Get-Item $zip | Select-Object FullName, Length

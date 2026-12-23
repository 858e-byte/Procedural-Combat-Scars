# Procedural Combat Scars - compiles the painting shader (shaders\PCS\Bake.hlsl) once, here: the game never does
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$fxc = 'C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\fxc.exe'
Set-Location "$root\shaders"
# 0.9.45: at once: two of them take a minute each
$all = foreach ($p in @(('vs_5_0', 'vs'), ('ps_5_0', 'ps'), ('ps_5_0', 'aside'), ('ps_5_0', 'slope'))) {
	Start-Process $fxc "/nologo /O3 /T $($p[0]) /E $($p[1]) /I . /Fo PCS\Bake_$($p[1]).cso PCS\Bake.hlsl" -NoNewWindow -PassThru | ForEach-Object { $null = $_.Handle; $_ }
}
$all | ForEach-Object { $_.WaitForExit() }
if ($all | Where-Object { $_.ExitCode -ne 0 }) { exit 1 }

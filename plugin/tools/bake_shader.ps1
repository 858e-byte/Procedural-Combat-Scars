# Procedural Combat Scars - compiles the painting shader (shaders\PCS\Bake.hlsl) once, here: the game never does
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$fxc = 'C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\fxc.exe'
Set-Location "$root\shaders"
& $fxc /nologo /O3 /T vs_5_0 /E vs /I . /Fo PCS\Bake_vs.cso PCS\Bake.hlsl; if ($LASTEXITCODE) { exit 1 }
& $fxc /nologo /O3 /T ps_5_0 /E ps /I . /Fo PCS\Bake_ps.cso PCS\Bake.hlsl; if ($LASTEXITCODE) { exit 1 }
& $fxc /nologo /O3 /T ps_5_0 /E slope /I . /Fo PCS\Bake_slope.cso PCS\Bake.hlsl; if ($LASTEXITCODE) { exit 1 }

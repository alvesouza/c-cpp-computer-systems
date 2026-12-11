# Build and run every L16 check program (Windows, MSYS2 MinGW-w64 gcc 15).
# Usage: powershell -File run.ps1 [-Out <dir for executables>]
param([string]$Out = "$env:TEMP\L16-check")
$env:PATH = "D:\Programas\msys64\mingw64\bin;" + $env:PATH
New-Item -ItemType Directory -Force $Out | Out-Null
Set-Location $PSScriptRoot
$builds = @(
  @("pp5_3_calls",  "-O0"),
  @("pp5_9_merge",  "-O2"),
  @("pp5_10_copy",  "-O1"),
  @("hw5_17_memset","-O2 -fno-tree-loop-distribute-patterns -fno-tree-vectorize"),
  @("cpe_bounds",   "-O1"),
  @("hp4_14_deps",  "-O2"),
  @("dot_avx2",     "-O2 -fno-tree-vectorize -mavx2 -mfma")
)
foreach ($b in $builds) {
  $name = $b[0]; $flags = $b[1] -split ' '
  Write-Output "=== $name ($($b[1]))"
  & gcc -std=c17 @flags -Wall -Wextra "$name.c" -o "$Out\$name.exe"
  if ($LASTEXITCODE -ne 0) { Write-Output "BUILD FAILED"; continue }
  & "$Out\$name.exe"
  Write-Output "exit code $LASTEXITCODE"
}

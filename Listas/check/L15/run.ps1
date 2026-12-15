# Build and run every L15 check program (Windows, MSYS2 MinGW-w64 g++ 15).
# Usage: powershell -File run.ps1 [-Out <dir for executables>]
param([string]$Out = "$env:TEMP\L15-check")
$env:PATH = "D:\Programas\msys64\mingw64\bin;" + $env:PATH
New-Item -ItemType Directory -Force $Out | Out-Null
Set-Location $PSScriptRoot
foreach ($name in @("aba", "message_passing", "peterson", "spinlock", "false_sharing", "spsc_queue", "pool_stack")) {
  Write-Output "=== $name (-std=c++20 -O2 -pthread)"
  & g++ -std=c++20 -O2 -Wall -Wextra -pthread "$name.cpp" -o "$Out\$name.exe"
  if ($LASTEXITCODE -ne 0) { Write-Output "BUILD FAILED"; continue }
  & "$Out\$name.exe"
  Write-Output "exit code $LASTEXITCODE"
}

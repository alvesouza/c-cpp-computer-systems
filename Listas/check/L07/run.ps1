# L07 checks: builds and runs every experiment quoted in the L07 answer key (Windows, MSYS2 gcc 15).
# Usage (PowerShell, from anywhere):  powershell -File Listas/check/L07/run.ps1
# 7.10 (archive order) is brute-forced separately by p710/run710.py (about 4 minutes).
$env:PATH = "D:\Programas\msys64\mingw64\bin;" + $env:PATH
Set-Location $PSScriptRoot
$w = "-std=c17", "-Wall", "-Wextra"

Write-Output "== 7.1 / 7.6 symbol tables (nm), default (-fno-common) and -fcommon"
Push-Location p71
foreach ($f in "-fno-common", "-fcommon") {
    gcc -Og -c $f swap.c -o swap.o;   Write-Output "swap.o $f";  nm swap.o  | Select-String " [DdBbCcTtU] (buf|bufp0|bufp1|swap)$"
    gcc -Og -c $f swap6.c -o swap6.o; Write-Output "swap6.o $f"; nm swap6.o | Select-String " [DdBbCcTtU] (buf|bufp0|bufp1|swap|incr|count\.\d+)$"
}
Remove-Item *.o
Pop-Location

Write-Output "== 7.2 / 7.8 linking the module pairs"
foreach ($p in "p72", "p78") { foreach ($c in "A", "B", "C") { foreach ($f in "-fno-common", "-fcommon") {
    $o = gcc -w $f -o "$p/$c.exe" "$p/${c}1.c" "$p/${c}2.c" 2>&1 | Out-String
    $r = if ($LASTEXITCODE -eq 0) { "LINKED" } else { "LINK ERROR: " + ([regex]::Match($o, "multiple definition of .\w+.")).Value }
    Write-Output "$p $c $f : $r"
} } }
Remove-Item p72/*.exe, p78/*.exe -ErrorAction SilentlyContinue

Write-Output "== 7.7 foo5.c + bar5.c"
gcc -Wall -Og -o p77/t.exe p77/foo5.c p77/bar5.c 2>&1 | Select-String "multiple definition"
gcc -Wall -Og -fcommon -o p77/t.exe p77/foo5.c p77/bar5.c; Write-Output "-fcommon, original bar5.c:"; ./p77/t.exe
gcc -Wall -Og -o p77/t.exe p77/foo5.c p77/bar5_fixed.c;    Write-Output "default, fixed bar5.c:";   ./p77/t.exe
gcc -Wall -Og -fcommon -o p77/t.exe p77/foo5.c p77/bar5_fixed.c; Write-Output "-fcommon, fixed bar5.c:"; ./p77/t.exe
Remove-Item p77/t.exe

Write-Output "== 7.9 foo6.c + bar6.c"
gcc -Og -o p79/t.exe p79/foo6.c p79/bar6.c 2>&1 | Select-String "multiple definition"
foreach ($o in "-Og", "-O0") {
    gcc $o -fcommon -o p79/t.exe p79/foo6.c p79/bar6.c; Write-Output "-fcommon $o prints:"; ./p79/t.exe
    objdump -d p79/t.exe | Select-String -Context 0, 1 "<main>:"
}
Remove-Item p79/t.exe

Write-Output "== 7.11 .bss takes no file space"
gcc @w -O0 -o p711/bss0.exe p711/bss.c; gcc @w -O0 -DINIT -o p711/bss1.exe p711/bss.c
Write-Output ("file size, zero-initialised: " + (Get-Item p711/bss0.exe).Length + " bytes; one non-zero byte: " + (Get-Item p711/bss1.exe).Length + " bytes")
objdump -h p711/bss0.exe | Select-String -Context 0, 1 " \.bss "
Remove-Item p711/*.exe

Write-Output "== Original Q10: interposition"
Push-Location interpose
gcc @w -o plain.exe prog.c; Write-Output "plain:"; ./plain.exe
gcc @w -c mymalloc_ct.c; gcc @w -I. -o ct.exe prog_ct.c mymalloc_ct.o; Write-Output "compile-time:"; ./ct.exe
gcc @w -c mymalloc_lt.c prog.c; gcc "-Wl,--wrap,malloc" "-Wl,--wrap,free" -o lt.exe prog.o mymalloc_lt.o; Write-Output "link-time:"; ./lt.exe; Write-Output "link-time, 3 command-line arguments:"; ./lt.exe a bb ccc
Remove-Item *.o, *.exe
Pop-Location

Write-Output "== Original Q11: C++ and the linker"
Push-Location cxx
gcc -std=c17 -c add.c
g++ -std=c++20 -c main.cpp; Write-Output "main.o references:"; nm main.o | Select-String "add"
g++ -o m.exe main.o add.o 2>&1 | Select-String "undefined reference"
Write-Output "add.o defines:"; nm add.o | Select-String " T add"
g++ -std=c++20 -c main_fixed.cpp; Write-Output "main_fixed.o references:"; nm main_fixed.o | Select-String "add"
g++ -o m.exe main_fixed.o add.o; ./m.exe
foreach ($o in "-O0", "-O2") {
    g++ -std=c++20 $o -c a.cpp b.cpp odr_main.cpp
    g++ -o ab.exe odr_main.o a.o b.o; g++ -o ba.exe odr_main.o b.o a.o
    Write-Output ("$o  link a.o b.o: " + (./ab.exe) + "   link b.o a.o: " + (./ba.exe))
}
g++ -std=c++20 -O0 -c a.cpp; Write-Output "a.o at -O0:"; nm a.o | Select-String "version"
Remove-Item *.o, *.exe
Pop-Location

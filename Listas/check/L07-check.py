"""L07 answer-key numbers (CS:APP 3e ch. 7). Run: python Listas/check/L07-check.py

Program experiments (nm, link errors, interposition counts) are in Listas/check/L07/run.ps1,
whose observed output is saved in Listas/check/L07/run-output.txt; 7.10 is brute-forced by
Listas/check/L07/p710/run710.py.
"""
import struct


def reloc_pc32(addr_s, offset, addr_sym, addend):
    """CS:APP Fig. 7.10, R_X86_64_PC32 branch: returns (refaddr, 32-bit value stored)."""
    refaddr = addr_s + offset
    return refaddr, (addr_sym + addend - refaddr) & 0xFFFFFFFF


def le_bytes(v):
    return " ".join(f"{b:02x}" for b in struct.pack("<I", v))


# Practice 7.4 (Fig. 7.12(a), line 5): call at 0x4004de, ref at 0x4004df, sum at 0x4004e8
ref, val = reloc_pc32(0x4004D0, 0xF, 0x4004E8, -4)
assert (ref, val) == (0x4004DF, 0x5) and le_bytes(val) == "05 00 00 00"
assert 0x4004E3 + val == 0x4004E8                      # PC after call + offset = target

# Practice 7.5: .text of m.o at 0x4004d0, swap at 0x4004e8
assert reloc_pc32(0x4004D0, 0xA, 0x4004E8, -4) == (0x4004DA, 0xA)

# HW 7.12 A and B
ref_a, val_a = reloc_pc32(0x4004E0, 0xA, 0x4004F8, -4)
assert (ref_a, val_a) == (0x4004EA, 0xA) and le_bytes(val_a) == "0a 00 00 00"
assert ref_a + 4 + val_a == 0x4004F8                   # next instruction + offset = swap
ref_b, val_b = reloc_pc32(0x4004D0, 0xA, 0x400500, -4)
assert (ref_b, val_b) == (0x4004DA, 0x22) and le_bytes(val_b) == "22 00 00 00"
assert ref_b + 4 + val_b == 0x400500

# HW 7.11: memsz - filesz of the data segment in Fig. 7.14
assert 0x230 - 0x228 == 8

# HW 7.7: the values foo5.c should print, and what the double -0.0 writes over x and y
assert (15213, 15212) == (0x3B6D, 0x3B6C)
lo, hi = struct.unpack("<II", struct.pack("<d", -0.0))
assert (lo, hi) == (0x0, 0x80000000)                   # x (low address) = 0, y = 0x80000000

# HW 7.9: first byte of main = first opcode byte (0x48 REX.W of sub $imm,%rsp; 0x55 push %rbp)
assert bytes.fromhex("4883ec28")[0] == 0x48 and bytes.fromhex("55")[0] == 0x55

# Original Q10: MinGW CRT copies argv with 1 + argc mallocs (crtexe.c duplicate_ppstrings)
prog_mallocs = 3
for argc_extra, observed in ((0, 5), (3, 8)):
    assert prog_mallocs + 1 + (1 + argc_extra) == observed

print("L07: all checks passed")

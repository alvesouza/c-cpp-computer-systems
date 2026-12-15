"""Generate the lazy-vs-eager binding experiment.

Usage: python bind/gen.py N OUTDIR
Writes OUTDIR/libmany.c (N exported functions f0..f{N-1}), OUTDIR/call_all.c (calls every one once)
and OUTDIR/call_one.c (calls f0 only). Each caller prints a checksum so the calls cannot be removed.
"""
import pathlib
import sys

n, out = int(sys.argv[1]), pathlib.Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
decls = "".join(f"int f{i}(int);\n" for i in range(n))
(out / "libmany.c").write_text("".join(f"int f{i}(int x) {{ return x + {i}; }}\n" for i in range(n)))
calls = "".join(f"    s += f{i}(1);\n" for i in range(n))
main = '#include <stdio.h>\n{decls}int main(void)\n{{\n    long s = 0;\n{calls}    printf("%ld\\n", s);\n    return 0;\n}}\n'
(out / "call_all.c").write_text(main.format(decls=decls, calls=calls))
# call_one references all N functions (so eager binding must resolve all N at load) but, run with no
# arguments, calls only f0 (so lazy binding resolves one). The argc test keeps the other calls alive.
(out / "call_one.c").write_text(
    '#include <stdio.h>\n' + decls + 'int main(int argc, char **argv)\n{\n    long s = 0;\n    (void)argv;\n'
    '    if (argc > 1) {\n' + calls.replace("    s +=", "        s +=") + '    } else {\n        s += f0(1);\n    }\n'
    '    printf("%ld\\n", s);\n    return 0;\n}\n')
# expected checksums: call_all = sum(1 + i) = n + n(n-1)/2, call_one = 1
print(f"call_all expects {n + n * (n - 1) // 2}, call_one expects 1")

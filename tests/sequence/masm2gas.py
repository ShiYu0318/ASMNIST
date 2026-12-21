"""Translate the restricted MASM subset used by src/asm/ctc.asm to GNU as (Intel syntax),
so the exact instruction stream can be executed natively on 32-bit Linux for testing."""
import re, sys
out = ['.intel_syntax noprefix']
for raw in open(sys.argv[1]):
    line = raw.split(';', 1)[0].rstrip()
    if not line.strip():
        continue
    t = line.strip()
    m = re.match(r'PUBLIC\s+(.*)', t)
    if m:
        for n in [x.strip() for x in m.group(1).split(',')]:
            out += [f'.globl {n}', f'.globl {n.lstrip("_")}', f'.set {n.lstrip("_")}, {n}']
        continue
    if t == '.data': out.append('.data'); continue
    if t == '.code': out.append('.text'); continue
    m = re.match(r'(\w+)\s+REAL8\s+(\S+)$', t)
    if m: out.append(f'{m.group(1)}: .double {m.group(2)}'); continue
    m = re.match(r'(\w+)\s*=\s*(\S+)$', t)
    if m: out.append(f'.set {m.group(1)}, {m.group(2)}'); continue
    m = re.match(r'(\w+)\s+PROC\b', t)
    if m: out.append(f'{m.group(1)}:'); continue
    if re.match(r'\w+\s+ENDP$', t): continue
    out.append(line)
open(sys.argv[2], 'w').write('\n'.join(out) + '\n')

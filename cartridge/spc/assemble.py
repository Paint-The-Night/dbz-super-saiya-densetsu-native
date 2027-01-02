"""Translate the driver's SPC700 instructions to ca65 byte/word expressions.

ca65 handles labels, expressions, data tables, assertions and linking. Bang
selects absolute addressing even for the SPC's low memory and I/O ports.
No input other than the driver's assembly source is used.
"""
from pathlib import Path
import re
import sys

# Opcode followed by addressing form. d = direct page, i = immediate,
# w = absolute word, r = relative target. All other operands are literal.
FORMS = """
84 adc a,d | 85 adc a,w | 88 adc a,#i | 95 adc a,w+x | 96 adc a,w+y | 97 adc a,[d]+y | 98 adc d,#i
7a addw ya,d
24 and a,d | 25 and a,w | 28 and a,#i | 35 and a,w+x | 38 and d,#i
0b asl d | 1c asl a
13 bbc d.0,r | 33 bbc d.1,r | f3 bbc d.7,r
e3 bbs d.7,r
90 bcc r
b0 bcs r
f0 beq r
30 bmi r
d0 bne r
10 bpl r
2f bra r
3f call w
b2 clr1 d.5 | f2 clr1 d.7
60 clrc
20 clrp
5e cmp y,w | 64 cmp a,d | 65 cmp a,w | 68 cmp a,#i | 69 cmp d,d | 75 cmp a,w+x | 7e cmp y,d | ad cmp y,#i | c8 cmp x,#i
6e dbnz d,r | fe dbnz y,r
1d dec x | 8b dec d | 9c dec a | dc dec y
9e div ya,x
44 eor a,d | 45 eor a,w | 48 eor a,#i
3d inc x | ab inc d | bb inc d+x | bc inc a | fc inc y
3a incw d
1f jmp [w+x] | 5f jmp w
4b lsr d | 5c lsr a
5d mov x,a | 7d mov a,x | 8d mov y,#i | 8f mov d,#i | af mov (x)+,a | bd mov sp,x | c4 mov d,a | c5 mov w,a | c9 mov w,x | cb mov d,y | cc mov w,y | cd mov x,#i | d4 mov d+x,a | d5 mov w+x,a | d6 mov w+y,a | d7 mov [d]+y,a | d8 mov d,x | dd mov a,y | e4 mov a,d | e5 mov a,w | e6 mov a,(x) | e7 mov a,[d+x] | e8 mov a,#i | e9 mov x,w | eb mov y,d | ec mov y,w | f4 mov a,d+x | f5 mov a,w+x | f6 mov a,w+y | f7 mov a,[d]+y | f8 mov x,d | fb mov y,d+x | fd mov y,a
ba movw ya,d | da movw d,ya
cf mul ya
ed notc
04 or a,d | 05 or a,w | 08 or a,#i | 09 or d,d | 15 or a,w+x
ae pop a | ce pop x | ee pop y
2d push a | 4d push x | 6d push y
6f ret
2b rol d
6b ror d | 6c ror w | 7c ror a
a4 sbc a,d | a5 sbc a,w | a8 sbc a,#i | b5 sbc a,w+x | b6 sbc a,w+y
a2 set1 d.5 | e2 set1 d.7
80 setc
40 setp
9a subw ya,d
4e tclr1 w
0e tset1 w
9f xcn a
"""


def addressing_modes():
    modes = {}
    for entry in re.split(r'[|\n]', FORMS.strip()):
        code, name, *args = entry.split()
        form = ''.join(args)
        pattern = ''
        for char in form:
            if char in 'diwr':
                if char == 'w':
                    pattern += '!'
                pattern += r'(\$[0-9a-f]+|(?!(?:a|x|y|ya|sp)\b)[A-Za-z_]\w*)'
            else:
                pattern += re.escape(char)
        modes.setdefault(name, []).append((re.compile(pattern), code, form))
    return modes


MODES = addressing_modes()


def encode(line):
    name, _, operands = line.partition(' ')
    for pattern, code, form in MODES.get(name, []):
        match = pattern.fullmatch(operands.replace(' ', ''))
        if not match:
            continue
        result = ['    .byte $' + code]
        fields = list(zip(re.findall('[diwr]', form), match.groups()))
        # Memory-to-memory instructions store the source before the destination.
        if form in ('d,d', 'd,#i'):
            fields.reverse()
        for kind, value in fields:
            if kind == 'r':
                delta = f'({value} - (* + 1))'
                result.append(f'    .assert {delta} >= -128 && {delta} <= 127, error, "branch to {value} out of range"')
                result.append(f'    .byte <{delta}')
            elif kind == 'w':
                result.append('    .word ' + value)
            else:
                result.append('    .byte ' + value)
        return result
    raise ValueError(f'unsupported SPC700 instruction: {line}')


def translate(source):
    for n, raw in enumerate(source.splitlines(), 1):
        line = raw.partition(';')[0].strip()
        if not line:
            continue
        if line.startswith('.') or line.endswith(':') or '=' in line:
            yield line
        else:
            try:
                yield from encode(line)
            except ValueError as exc:
                raise ValueError(f'line {n}: {exc}') from exc


if __name__ == '__main__':
    source, destination = map(Path, sys.argv[1:])
    program = '\n'.join(translate(source.read_text(encoding='utf-8')))
    # The two directories are two pages apart. The different sizes of the
    # command tables also move the reserved-voice mask and pitch filters.
    with destination.open('w', encoding='utf-8') as out:
        for bank, directory, effects, reserved in [('A',0x4e,0x193c,0x1960),
                                                   ('B',0x4c,0x1930,0x1994)]:
            print(f'.segment "SPC_{bank}"\n.scope Bank{bank}', file=out)
            print(f'directory = {directory}\neffects = {effects}\nreserved = {reserved}', file=out)
            print(program, file=out)
            print('.endscope', file=out)

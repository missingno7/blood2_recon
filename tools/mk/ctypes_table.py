"""Type table of the engine headers for matchkit (from ai_decomp b2run.py)."""
import re
from pathlib import Path
HERE = Path(__file__).resolve().parents[2]
KINDS = {'char': 's8', 'signed char': 's8', 'unsigned char': 'u8', 'short': 's16', 'unsigned short': 'u16', 'int': 's32', 'long': 's32', 'unsigned int': 'u32',
         'unsigned long': 'u32', 'unsigned': 'u32', '__int8': 's8', '__int16': 's16', '__int32': 's32'}
def types():
    """{name: s8..u32 for an integer typedef, None for any other type that the headers declare}"""
    out, alias = {}, {}
    for f in (HERE/'recon').rglob('*.h'):
        t = f.read_bytes().decode('latin1')
        for m in re.finditer(r'typedef\s+([^;{}()]*?)\b(\w+)\s*;|\b(?:class|struct|enum|union)\s+(\w+)', t):
            if m[3]:
                out.setdefault(m[3], None)
            else:
                base = ' '.join(m[1].split())
                out[m[2]] = KINDS.get(base)
                alias[m[2]] = base
        for m in re.finditer(r'(?m)^\s*#\s*define\s+(\w+)\s+((?:unsigned |signed )?(?:char|short|int|long)|unsigned|float|double)\s*$', t):
            out[m[1]] = KINDS.get(m[2])
    for n, k in (('BYTE', 'u8'), ('WORD', 'u16'), ('DWORD', 'u32'), ('BOOL', 's32'), ('LONG', 's32'), ('UINT', 'u32'), ('ULONG', 'u32'), ('USHORT', 'u16'), ('UCHAR', 'u8'),
                 ('HRESULT', 's32'), ('bool', 'u8'), ('HWND', None), ('HANDLE', None), ('LPVOID', None), ('LPSTR', None), ('LPCSTR', None), ('RECT', None), ('POINT', None), ('GUID', None)):
        out[n] = k
    for _ in range(3):                                                 # typedef DWORD DDWORD;
        for n, base in alias.items():
            if out.get(n) is None and out.get(base):
                out[n] = out[base]
    return out

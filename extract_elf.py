import struct, sys
iso_path, out_path = sys.argv[1], sys.argv[2]
iso = open(iso_path, 'rb')
iso.seek(16 * 2048)
pvd = iso.read(2048)
rlba = struct.unpack('<I', pvd[158:162])[0]
rsz  = struct.unpack('<I', pvd[166:170])[0]

def fe(l, s, n):
    iso.seek(l * 2048)
    d = iso.read(s)
    i = 0
    while i < len(d):
        rl = d[i]
        if rl == 0:
            i = ((i // 2048) + 1) * 2048
            continue
        ename = d[i+33:i+33+d[i+32]].decode('ascii', errors='ignore').split(';')[0]
        if ename.upper() == n.upper():
            return struct.unpack('<I', d[i+2:i+6])[0], struct.unpack('<I', d[i+10:i+14])[0]
        i += rl
    return None

g = fe(rlba, rsz, 'PSP_GAME')
s = fe(g[0], g[1], 'SYSDIR') if g else None
if not s:
    print('ERR: SYSDIR not found')
    sys.exit(1)

for c in ('BOOT.BIN', 'EBOOT.BIN'):
    r = fe(s[0], s[1], c)
    if r and r[1] > 1024:
        iso.seek(r[0] * 2048)
        b = iso.read(r[1])
        if b[:4] == b'\x7fELF':
            open(out_path, 'wb').write(b)
            print('Extracted unencrypted ELF:', c, len(b), 'bytes ->', out_path)
            sys.exit(0)
        elif c == 'EBOOT.BIN':
            open(out_path, 'wb').write(b)
            print('WARN: EBOOT.BIN is encrypted (~PSP); decrypt with PPSSPP first.')
            sys.exit(2)

print('ERR: No BOOT.BIN or EBOOT.BIN found')
sys.exit(1)

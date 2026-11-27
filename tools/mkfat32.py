import argparse
import os
import math

p = argparse.ArgumentParser()
p.add_argument('-Root', dest='root', required=True)
p.add_argument('-Output', dest='output', required=True)
p.add_argument('-FSLba', dest='fslba', type=int, default=64)
a = p.parse_args()

bps = 512
spc = 1
reserved = 4
fat_count = 2
fat_sectors = 8
total_sectors = 1024
root_cluster = 2
data_sector = reserved + fat_count * fat_sectors
fat_entries = fat_sectors * bps // 4


def w16(b, o, v):
    b[o] = v & 0xFF
    b[o + 1] = (v >> 8) & 0xFF


def w32(b, o, v):
    b[o] = v & 0xFF
    b[o + 1] = (v >> 8) & 0xFF
    b[o + 2] = (v >> 16) & 0xFF
    b[o + 3] = (v >> 24) & 0xFF


def put(b, o, s):
    b[o:o + len(s)] = s.encode('ascii')


def name83(name):
    if name == '.':
        return '.          '
    if name == '..':
        return '..         '
    parts = name.split('.')
    base = parts[0].upper().ljust(8)[:8]
    ext = '   '
    if len(parts) > 1:
        ext = parts[1].upper().ljust(3)[:3]
    return base + ext


def dirent(name, attr, cluster, size):
    e = bytearray(32)
    put(e, 0, name83(name))
    e[11] = attr
    w16(e, 20, cluster >> 16)
    w16(e, 26, cluster & 0xFFFF)
    w32(e, 28, size)
    return e


nodes = [
    {'path': '/', 'kind': 'dir', 'name': '', 'src': None, 'cluster': 2, 'parent': 2},
    {'path': '/BIN', 'kind': 'dir', 'name': 'BIN', 'src': None, 'cluster': 3, 'parent': 2},
    {'path': '/USER', 'kind': 'dir', 'name': 'USER', 'src': None, 'cluster': 4, 'parent': 2},
    {'path': '/BIN/DRIVERS', 'kind': 'dir', 'name': 'DRIVERS', 'src': None, 'cluster': 5, 'parent': 3},
    {'path': '/BIN/CONSOLE.ELF', 'kind': 'file', 'name': 'CONSOLE.ELF', 'src': 'BIN/CONSOLE.ELF', 'cluster': 6, 'parent': 3},
    {'path': '/BIN/HELLO.ELF', 'kind': 'file', 'name': 'HELLO.ELF', 'src': 'BIN/HELLO.ELF', 'cluster': 7, 'parent': 3},
    {'path': '/BIN/RUN.BIN', 'kind': 'file', 'name': 'RUN.BIN', 'src': 'BIN/RUN.BIN', 'cluster': 8, 'parent': 3},
    {'path': '/BIN/DRIVERS/KBD.ELF', 'kind': 'file', 'name': 'KBD.ELF', 'src': 'BIN/DRIVERS/KBD.ELF', 'cluster': 9, 'parent': 5},
    {'path': '/BIN/DRIVERS/VIDEO.ELF', 'kind': 'file', 'name': 'VIDEO.ELF', 'src': 'BIN/DRIVERS/VIDEO.ELF', 'cluster': 10, 'parent': 5},
    {'path': '/BIN/DRIVERS/TIMER.BIN', 'kind': 'file', 'name': 'TIMER.BIN', 'src': 'BIN/DRIVERS/TIMER.BIN', 'cluster': 11, 'parent': 5},
    {'path': '/BIN/DRIVERS/NET.BIN', 'kind': 'file', 'name': 'NET.BIN', 'src': 'BIN/DRIVERS/NET.BIN', 'cluster': 12, 'parent': 5},
    {'path': '/USER/README.TXT', 'kind': 'file', 'name': 'README.TXT', 'src': 'USER/README.TXT', 'cluster': 13, 'parent': 4},
    {'path': '/KERNEL.ELF', 'kind': 'file', 'name': 'KERNEL.ELF', 'src': 'KERNEL.ELF', 'cluster': 14, 'parent': 2},
]

next_free = 32
for n in nodes:
    if n['kind'] != 'file':
        n['clusters'] = [n['cluster']]
        continue
    src = os.path.join(a.root, n['src'].replace('\\', '/'))
    if not os.path.isfile(src):
        raise SystemExit('missing payload: ' + src)
    with open(src, 'rb') as f:
        data = f.read()
    n['data'] = data
    need = max(1, math.ceil(len(data) / bps))
    chain = [n['cluster']]
    for _ in range(1, need):
        chain.append(next_free)
        next_free += 1
    n['clusters'] = chain

if next_free >= fat_entries:
    raise SystemExit('FAT too small')

fat = [0] * fat_entries
fat[0] = 0x0FFFFFF8
fat[1] = 0x0FFFFFFF
for n in nodes:
    c = n['clusters']
    for i, cluster in enumerate(c):
        fat[cluster] = c[i + 1] if i < len(c) - 1 else 0x0FFFFFFF

fat_bytes = bytearray(fat_sectors * bps)
for i, v in enumerate(fat):
    w32(fat_bytes, i * 4, v)

boot = bytearray(512)
boot[0] = 0xEB
boot[1] = 0x58
boot[2] = 0x90
put(boot, 3, 'OS      ')
w16(boot, 11, bps)
boot[13] = spc
w16(boot, 14, reserved)
boot[16] = fat_count
w16(boot, 17, 0)
w16(boot, 19, 0)
boot[21] = 0xF8
w16(boot, 22, 0)
w16(boot, 24, 63)
w16(boot, 26, 255)
w32(boot, 28, a.fslba)
w32(boot, 32, total_sectors)
w32(boot, 36, fat_sectors)
w16(boot, 40, 0)
w32(boot, 44, root_cluster)
w16(boot, 48, 1)
w16(boot, 50, 6)
boot[52] = 0x29
w32(boot, 53, 0x12345678)
put(boot, 57, 'OS          ')
put(boot, 66, 'FAT32   ')
boot[510] = 0x55
boot[511] = 0xAA

fsinfo = bytearray(512)
w32(fsinfo, 0, 0x41615252)
w32(fsinfo, 0x1E0, 0x61417272)
w32(fsinfo, 0x1E4, 0xFFFFFFFF)
w32(fsinfo, 0x1E8, root_cluster)
fsinfo[510] = 0x55
fsinfo[511] = 0xAA

clusters = {}
for n in nodes:
    payload = bytearray(bps * len(n['clusters']))
    if n['kind'] == 'dir':
        me = dirent('.', 0x10, n['cluster'], 0)
        parent = n['cluster'] if n['path'] == '/' else n['parent']
        parent_name = '.' if n['path'] == '/' else '..'
        parent_entry = dirent(parent_name, 0x10, parent, 0)
        payload[0:32] = me
        payload[32:64] = parent_entry
        slot = 2
        for child in nodes:
            if child['parent'] != n['cluster'] or child['path'] == '/':
                continue
            attr = 0x10 if child['kind'] == 'dir' else 0x20
            size = 0 if child['kind'] == 'dir' else len(child['data'])
            e = dirent(child['name'], attr, child['cluster'], size)
            payload[slot * 32:(slot + 1) * 32] = e
            slot += 1
    else:
        for i, cluster in enumerate(n['clusters']):
            part = bytearray(bps)
            start = i * bps
            length = min(bps, len(n['data']) - start)
            if length > 0:
                part[0:length] = n['data'][start:start + length]
            clusters[cluster] = part
    if n['kind'] == 'dir':
        clusters[n['cluster']] = payload

img = bytearray(total_sectors * bps)
img[0:512] = boot
img[bps:bps * 2] = fsinfo
img[bps * 6:bps * 7] = boot
img[bps * reserved:bps * (reserved + fat_sectors)] = fat_bytes
img[bps * (reserved + fat_sectors):bps * (reserved + 2 * fat_sectors)] = fat_bytes
for cluster, data in clusters.items():
    sector = data_sector + (cluster - 2) * spc
    img[sector * bps:sector * bps + len(data)] = data

with open(a.output, 'wb') as f:
    f.write(img)

print('FAT32 image: %s (%d bytes, %d sectors, clusters 2..%d)' % (a.output, len(img), total_sectors, next_free - 1))

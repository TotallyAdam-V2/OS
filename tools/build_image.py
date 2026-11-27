import argparse

p = argparse.ArgumentParser()
p.add_argument('-Boot0', dest='boot0', required=True)
p.add_argument('-Stage2', dest='stage2', required=True)
p.add_argument('-FileSystem', dest='filesystem', required=True)
p.add_argument('-Output', dest='output', required=True)
p.add_argument('-FSLba', dest='fslba', type=int, default=160)
p.add_argument('-Stage2Sectors', dest='stage2sectors', type=int, default=16)
a = p.parse_args()

with open(a.boot0, 'rb') as f:
    boot = f.read()
with open(a.stage2, 'rb') as f:
    stage = f.read()
with open(a.filesystem, 'rb') as f:
    fs = f.read()

if len(boot) != 512:
    raise SystemExit('boot sector must be 512 bytes, got %d' % len(boot))
if len(stage) > a.stage2sectors * 512:
    raise SystemExit('stage 2 is %d bytes, limit is %d' % (len(stage), a.stage2sectors * 512))

img = bytearray(a.fslba * 512 + len(fs))
img[0:512] = boot
img[512:512 + len(stage)] = stage
img[a.fslba * 512:a.fslba * 512 + len(fs)] = fs

with open(a.output, 'wb') as f:
    f.write(img)

print('OS image: %s (%d bytes; stage 2 %d bytes)' % (a.output, len(img), len(stage)))

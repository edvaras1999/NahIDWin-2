# -*- coding: utf-8 -*-
"""Gera SoftTargetInstinct.esp (4 efeitos de shader) e as texturas, sem Creation Kit.
   Uso: python tools/make_instinct_esp.py  ->  dist/Data/SoftTargetInstinct.esp + Textures
   Formas 0x800..0x803: 0 verde (neutros/essenciais), 1 laranja (muito loot), 2 vermelho (inimigos), 3 branco (cadaveres).
   Tecnica e dados de base dos shaders adaptados do Better Looting (licenca MIT) / Highlight Objects."""
import os, struct

BASE_DATA = bytes.fromhex(
    '4e0000000500000001000000030000001f1f1f000000000000000000000000000000003f0000403f'
    'cdcccc3d00000000000000000000c03fd4af37000000000000000000000000000000000000000000'
    '0000803f0000803f0000000002000000050000000100000004000000020000000000803ecdcccc3d'
    '00000000000048420000a0410000c04000000000000000000000000000000000000000c000000000'
    '000080c00000c0c0000040c00000004000001041000000000000803f24242400ffffff0086868600'
    '000000000000803e00000000000000003333b33e0000803f0000000000000000000034430000a041'
    '0000204100000000000000000000204100007f430000000000000000ffffff000000000002000000'
    '02000000cdcccc3dcdcccc3d0000803f0000803f0000803f0000803f00000000ffffff00a3a3a300'
    '0000803f0000803f0000803f000000000000003f0000c03f0000803f000000000000000000000000'
    '0000000000000000000000000000000000000000000000004e000000000040400000004000000000'
)
COLORS = [('Green', (0, 255, 102)), ('Orange', (255, 140, 0)), ('Red', (255, 40, 40)), ('White', (255, 255, 255))]

def dds(w, h, c565, pal=False):
    data = struct.pack('<HHI', c565, c565, 0) * ((w // 4) * (h // 4))
    return (b'DDS ' + struct.pack('<7I', 124, 0x81007, h, w, len(data), 0, 0) + b'\x00' * 44 +
            struct.pack('<2I4s5I', 32, 4, b'DXT1', 0, 0, 0, 0, 0) + struct.pack('<5I', 0x1000, 0, 0, 0, 0)) + data

def c565(r, g, b): return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
def sub(tag, data=b''): return tag.encode() + struct.pack('<H', len(data)) + data
def z(s): return s.encode('latin1') + b'\x00'
def rec(tag, fid, subs):
    body = b''.join(subs)
    return tag.encode() + struct.pack('<IIIIHH', len(body), 0, fid, 0, 43, 0) + body

def shader_data(rgb):
    d = bytearray(BASE_DATA); r, g, b = rgb
    d[0x10:0x14] = bytes((r, g, b, 255))
    struct.pack_into('<f', d, 0x20, 0.01)
    struct.pack_into('<f', d, 0x34, 1.0)
    d[0x38:0x3C] = bytes((r, g, b, 255))
    struct.pack_into('<f', d, 0x3C, 0.1)
    struct.pack_into('<f', d, 0x40, 60.0)      # fica com alfa total ate acabar a duracao dada ao tocar
    struct.pack_into('<f', d, 0x44, 0.3)
    struct.pack_into('<f', d, 0x48, 0.0)
    struct.pack_into('<f', d, 0x54, 1.0)
    struct.pack_into('<f', d, 0x58, 1.0)
    for off in (0x10C, 0x138, 0x13C): d[off:off + 3] = bytes((r, g, b))
    return bytes(d)

OWN = 0x01000000
efsh = []
for i, (name, rgb) in enumerate(COLORS):
    efsh.append(rec('EFSH', OWN | (0x800 + i), [
        sub('EDID', z('SoftTargetInstinct_FX_' + name)),
        sub('ICON', u'Effects\\Gradients\\SoftTargetInstinct_Fill.dds'.encode('latin1') + b'\x00'),
        sub('ICO2', b'\x00'), sub('NAM7', b'\x00'),
        sub('NAM8', (u'Effects\\Gradients\\SoftTargetInstinct_%s.dds' % name).encode('latin1') + b'\x00'),
        sub('NAM9', b'\x00'), sub('DATA', shader_data(rgb))]))
body = b''.join(efsh)
grup = b'GRUP' + struct.pack('<I', len(body) + 24) + b'EFSH' + struct.pack('<IHHHH', 0, 0, 0, 0, 0) + body
tes4 = rec('TES4', 0, [sub('HEDR', struct.pack('<fII', 1.7, 1 + len(efsh) + 1, 0x800 + len(efsh))),
                       sub('CNAM', z('SoftTarget LE')), sub('MAST', z('Skyrim.esm')),
                       sub('DATA', struct.pack('<Q', 0)), sub('INTV', struct.pack('<I', 1))])
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'dist', 'Data')
tex = os.path.join(root, 'Textures', 'Effects', 'Gradients')
os.makedirs(tex, exist_ok=True)
with open(os.path.join(root, 'SoftTargetInstinct.esp'), 'wb') as f: f.write(tes4 + grup)
for name, rgb in COLORS:
    with open(os.path.join(tex, 'SoftTargetInstinct_%s.dds' % name), 'wb') as f: f.write(dds(256, 4, c565(*rgb)))
with open(os.path.join(tex, 'SoftTargetInstinct_Fill.dds'), 'wb') as f: f.write(dds(4, 4, c565(255, 255, 255)))
print('SoftTargetInstinct.esp: %d shaders' % len(efsh))

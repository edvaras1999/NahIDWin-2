"""
verify_hkb_offsets.py - Leitor RTTI somente-leitura para TESV.exe 1.9.32.0 (x86).
Extrai os enderecos reais de vtable de hkbClipGenerator, BShkbAnimationGraph
e MovementTweenerAgentAnimationDriven sem modificar nenhum ficheiro do jogo.

Uso:
  python verify_hkb_offsets.py "C:\Program Files (x86)\Steam\steamapps\common\Skyrim Legendary\TESV.exe"
"""
import struct, sys

TARGETS = [
    b".?AVhkbClipGenerator@@\x00",
    b".?AVBShkbAnimationGraph@@\x00",
    b".?AVMovementTweenerAgentAnimationDriven@@\x00",
]

def main():
    path = sys.argv[1] if len(sys.argv) > 1 else r"C:\Program Files (x86)\Steam\steamapps\common\Skyrim Legendary\TESV.exe"
    with open(path, "rb") as f:
        data = f.read()

    pe_off = struct.unpack_from("<I", data, 0x3C)[0]
    num_sec = struct.unpack_from("<H", data, pe_off + 6)[0]
    opt_sz = struct.unpack_from("<H", data, pe_off + 20)[0]
    image_base = struct.unpack_from("<I", data, pe_off + 24 + 28)[0]

    secs = []
    sec_off = pe_off + 24 + opt_sz
    for _ in range(num_sec):
        name = data[sec_off:sec_off+8].rstrip(b"\x00").decode("ascii", "ignore")
        vsize, vaddr, rsize, raddr = struct.unpack_from("<IIII", data, sec_off + 8)
        secs.append((name, vaddr, vsize, raddr, rsize))
        sec_off += 40

    def off_to_va(off):
        for _, va, _, ra, rs in secs:
            if ra <= off < ra + rs:
                return image_base + va + (off - ra)
        return None

    def va_to_off(va):
        rva = va - image_base
        for _, sva, vs, ra, rs in secs:
            if sva <= rva < sva + max(vs, rs):
                return ra + (rva - sva)
        return None

    print(f"TESV.exe: {len(data)} bytes | ImageBase={hex(image_base)}")
    for target in TARGETS:
        pos = data.find(target)
        if pos < 0:
            print(f"NOT FOUND: {target!r}")
            continue
        td_va = off_to_va(pos - 8)
        print(f"\n{target.decode('ascii', 'ignore')}: TypeDescriptor VA = {hex(td_va)}")
        needle = struct.pack("<I", td_va)
        start = 0
        while True:
            idx = data.find(needle, start)
            if idx < 0:
                break
            start = idx + 4
            col_off = idx - 12
            if col_off < 0:
                continue
            sig, offset, cdOffset, pTD, _ = struct.unpack_from("<IIIII", data, col_off)
            if sig == 0 and offset < 0x1000 and cdOffset == 0 and pTD == td_va:
                col_va = off_to_va(col_off)
                v_idx = data.find(struct.pack("<I", col_va))
                if v_idx >= 0:
                    vt_va = off_to_va(v_idx + 4)
                    slots = [struct.unpack_from("<I", data, v_idx + 4 + s * 4)[0] for s in range(8)]
                    print(f"  COL={hex(col_va)} (off={hex(offset)}) -> vtable={hex(vt_va)}")
                    print("  slots[0..7]:", [hex(s) for s in slots])
                    for slot_i in (3, 5):
                        s_off = va_to_off(slots[slot_i])
                        if s_off is not None:
                            print(f"  slot[{slot_i}] bytes: {data[s_off:s_off+24].hex()}")

if __name__ == "__main__":
    main()

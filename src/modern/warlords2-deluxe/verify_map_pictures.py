"""Compare palette resources and army graphics with original Deluxe DOS instructions."""
import argparse
import ctypes as ct
from pathlib import Path
import struct
import tempfile

from PIL import Image
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_DS, UC_X86_REG_SP

from verify_map_display import ARMY, BLIT, FILL, Painter
from verify_originals import BYTES, DATA, EDITIONS, I16, Original, STACK, U8


class Picture(ct.Structure):
    _fields_ = [("pixels", BYTES), ("width", I16), ("height", I16)]


class Pictures(ct.Structure):
    _fields_ = [("pictures", Picture * 167), ("palette", U8 * 1024)]


def location(game, name):
    segment, offset = game.entries[name]
    return segment * 16 + offset


def far_call(game, site):
    opcode, offset, segment = struct.unpack("<BHH", game.cpu.mem_read(site, 5))
    assert opcode == 0x9a
    return segment * 16 + offset


def near_call(game, site):
    opcode, displacement = struct.unpack("<Bh", game.cpu.mem_read(site, 3))
    assert opcode == 0xe8
    return site + 3 + displacement


def word(cpu, site):
    return struct.unpack("<H", cpu.mem_read(site, 2))[0]


def arguments(cpu, count):
    start = STACK + cpu.reg_read(UC_X86_REG_SP) + 4
    return struct.unpack("<" + "h" * count, cpu.mem_read(start, 2 * count))


def compare_palettes(d, lib, install):
    cpu = d.cpu
    base = location(d, "xSetPal")
    group = cpu.reg_read(UC_X86_REG_DS) * 16
    resource = far_call(d, base + 0x13)
    palette = near_call(d, base + 0x2b)
    device = far_call(d, palette + 0x0d)
    assert cpu.mem_read(resource + 0xa, 2) == b"\x66\xa1"
    directory_pointer = group + word(cpu, resource + 0xc)
    attributes = group + word(cpu, base + 0x3b)
    data = (install/"DATA/W2.FGI").read_bytes()
    start = data.index(b"PALT.RES\0") + 128
    category, group_id, inner, length = struct.unpack_from("<HHII", data, start)
    assert category == 10 and group_id == 1
    chunk = data[start+inner:start+inner+length]
    # Set up the resource manager's in-memory master directory with this chunk
    # already resident. The original scans it, locates the ID and copies the record.
    master = bytearray(204)
    struct.pack_into("<HBBH", master, 4, 1, 1, 0, 10)
    struct.pack_into("<HHII", master, 96, 10, 1, 108, len(chunk))
    master[108 + 80] = 1
    struct.pack_into("<HH", master, 108 + 90, 0x1000, DATA >> 4)
    cpu.mem_write(DATA, bytes(master))
    cpu.mem_write(DATA + 0x1000, chunk)
    cpu.mem_write(directory_pointer, struct.pack("<HH", 0, DATA >> 4))
    recorded = []
    def write_dac(cpu, *_):
        first, count, off, seg = arguments(cpu, 4)
        assert (first, count) == (0, 256)
        recorded.append(bytes(cpu.mem_read((seg & 65535)*16 + (off & 65535), 768)))
    cpu.mem_write(device, b"\xcb")
    cpu.hook_add(UC_HOOK_CODE, write_dac, begin=device, end=device)
    fn = lib.w2d_loadGamePalette
    fn.argtypes, fn.restype = [ct.c_char_p, I16, BYTES], I16
    initial = bytes((i*3+17) & 255 for i in range(1024))
    out = (U8 * 1024).from_buffer_copy(initial)
    cpu.mem_write(attributes, initial[768:])
    colors = initial[:768]
    for resource_id in (0, 3, 1, 2, -1, 4, 1):
        recorded.clear()
        result = d.run("xSetPal", resource_id)[0]
        assert result == fn(str(install).encode(), resource_id, out)
        if 1 <= resource_id <= 3:
            assert result == 0 and len(recorded) == 1
            colors = recorded[0]
        else:
            assert result == 25 and not recorded
        assert bytes(out) == colors + cpu.mem_read(attributes, 256)
    # The native file reader must leave the old palette intact on a short record.
    with tempfile.TemporaryDirectory() as temp:
        folder = Path(temp)/"DATA"
        folder.mkdir()
        (folder/"W2.FGI").write_bytes(data[:start + len(chunk) - 10])
        before = bytes(out)
        assert fn(temp.encode(), 3, out) == 25 and bytes(out) == before


def compare_armies(d, lib, install):
    cpu = d.cpu
    game = location(d, "drawMapArmyStack")
    assert near_call(d, location(d, "drawMapDisplay") + 0x688) == game
    assert struct.unpack("<4h", cpu.mem_read(cpu.reg_read(UC_X86_REG_DS)*16 + word(cpu, game + 0x206), 8)) == (29,38,47,56)
    fn = lib.w2d_drawMapArmyStack
    fn.argtypes, fn.restype = [ct.POINTER(Painter)] + [I16]*6, None
    lib.w2d_mapPicturePainter.argtypes = [ct.POINTER(Pictures)]
    lib.w2d_mapPicturePainter.restype = Painter
    installed = []
    pics = Pictures()
    for side in range(9):
        with Image.open(install/f"ARMY/ERYTHEA/ERYTHEA{side}.PCX") as sheet:
            raw = sheet.tobytes()
        source = (U8*len(raw)).from_buffer_copy(raw)
        installed.append(raw)
        pics.pictures[122+side] = Picture(source,512,64)
    before = bytes((i*23+41) & 255 for i in range(360*40))
    strip = (U8*len(before))()
    pics.pictures[146] = Picture(strip,360,40)
    raster = lib.w2d_mapPicturePainter(ct.byref(pics))
    expected, actual = [], []
    def record(kind):
        return lambda _, *a: actual.append((kind,a))
    painter = Painter(None, BLIT(), BLIT(record("blit")), FILL(record("line")), ARMY())
    color = 0
    source_id = 0
    bank_src, bank_dst = DATA + 0x100, DATA + 0x9000
    def service(cpu, _, size, op):
        nonlocal color
        if op == "color":
            color, = arguments(cpu,1)
        elif op == "screen-line":
            x,y,length = arguments(cpu,3)
            expected.append(("line",(0,x,y,x,y+length-1,color)))
        elif op == "line":
            dest,x,y,x2,y2 = arguments(cpu,5)
            expected.append(("line",(dest,x,y,x2,y2,color)))
            assert x == x2
            if 0 <= x < 360:
                for at in range(max(y,0), min(y2+1,40)):
                    cpu.mem_write(bank_dst+360*at+x,bytes([color]))
        elif op == "screen-blit":
            pic,sx,sy,w,h,x,y = arguments(cpu,7)
            expected.append(("blit",(pic,sx,sy,w,h,0,x,y)))
        elif op == "descriptor":
            pic,off,seg = arguments(cpu,3)
            descriptor = bytearray(38)
            struct.pack_into("<HH", descriptor, 24, 360 if pic == 146 else 512, 40 if pic == 146 else 64)
            struct.pack_into("<H", descriptor, 30, pic)
            cpu.mem_write((seg & 65535)*16 + (off & 65535), bytes(descriptor))
        elif op == "map-banks":
            assert arguments(cpu,2) == (source_id,146)
        elif op == "pointer":
            handle, = arguments(cpu,1)
            cpu.reg_write(UC_X86_REG_AX, 0x9000 if handle == 146 else 0x100)
            cpu.reg_write(UC_X86_REG_DX, DATA >> 4)
        elif op == "masked":
            src,ss,sx,sy,w,h,dest,ds,x,y,sw,dw = arguments(cpu,12)
            assert (src, ss & 65535, dest & 65535, ds & 65535, sw, dw) == (0x100,DATA>>4,0x9000,DATA>>4,512,360)
            expected.append(("blit",(source_id,sx,sy,w,h,146,x,y)))
    for delta,op in ((0x3f,"color"),(0x54,"screen-line"),(0xbc,"line"),(0x151,"screen-blit"),
                     (0x168,"descriptor"),(0x186,"map-banks"),(0x191,"pointer"),(0x1a0,"pointer"),(0x1da,"masked")):
        target = far_call(d,game+delta)
        if op != "masked": cpu.mem_write(target,b"\xcb")
        cpu.hook_add(UC_HOOK_CODE,service,op,begin=target,end=target)
    tested = 0
    for dest in (0,146):
        for unit in range(30):
            for count in (1,2,3,4,5,6,7,8,9,31):
                side = (count + unit) % 10
                if side == 9: side = 15
                source_id = 122 + (8 if side == 15 else side)
                x = (0,1,8)[(count+unit) % 3]
                actual.clear()
                expected.clear()
                if dest:
                    cpu.mem_write(bank_src, installed[source_id-122])
                    cpu.mem_write(bank_dst,before)
                    ct.memmove(strip,before,len(before))
                d.run("drawMapArmyStack",dest,side,unit,count,x,0)
                fn(ct.byref(painter),dest,side,unit,count,x,0)
                assert expected == actual, (dest,side,unit,count,expected,actual)
                if dest:
                    fn(ct.byref(raster),dest,side,unit,count,x,0)
                    assert bytes(strip) == cpu.mem_read(bank_dst,len(before)), (side,unit,count,x)
                tested += 1
    return tested


def compare_city_sheets(d, lib, install):
    cpu = d.cpu
    entry = location(d, "rebuildCityPictures")
    ds = cpu.reg_read(UC_X86_REG_DS)*16
    terrain_name = ds + word(cpu, entry + 0xa)
    city_name = ds + word(cpu, entry + 0x7c)
    cpu.mem_write(terrain_name, b"grass\0")
    default = (install/"TERRAIN/GRASS/CITYNAME.DAT").read_bytes()[:8]
    commands = []
    def service(cpu, _, size, op):
        if op == "open":
            _, off, seg, mode = arguments(cpu,4)
            addr = (seg & 65535)*16 + (off & 65535)
            name = bytes(cpu.mem_read(addr,32)).split(b"\0",1)[0].lower()
            assert name == b"grass\\cityname.dat" and mode & 65535 == 0x8001, name
            cpu.reg_write(UC_X86_REG_AX, 12)
        elif op == "read":
            handle, off, seg, length = arguments(cpu,4)
            assert handle == 12 and length == 8
            cpu.mem_write((seg & 65535)*16 + (off & 65535), default.ljust(8, b"\0"))
            cpu.reg_write(UC_X86_REG_AX, len(default))
        elif op == "close":
            assert arguments(cpu,1) == (12,)
        else:
            commands.append((op,arguments(cpu,8)))
    for delta,op in ((0x25,"open"),(0x40,"read"),(0x4b,"close"),(0xb5,"copy"),
                     (0x156,"masked"),(0x372,"copy")):
        where = near_call(d,entry+delta) if delta == 0xb5 else far_call(d,entry+delta)
        cpu.mem_write(where,b"\xcb")
        cpu.hook_add(UC_HOOK_CODE,service,op,begin=where,end=where)
    load = lib.w2d_loadMapPictures
    load.argtypes = [ct.POINTER(Pictures)] + [ct.c_char_p]*4
    lib.w2d_freeMapPictures.argtypes = [ct.POINTER(Pictures)]
    rebuild = lib.w2d_rebuildCityPictures
    rebuild.argtypes = [ct.POINTER(Pictures)] + [ct.c_char_p]*3
    def load_pixels(path):
        with Image.open(path) as image:
            return Image.frombytes("L",image.size,image.tobytes())
    for city in ("ERYTHEA","BANNER"):
        bank = Pictures()
        assert load(ct.byref(bank),str(install).encode(),b"ERYTHEA",b"GRASS",b"ERYTHEA")
        try:
            sheets = {}
            ids = list(range(132,146))
            for i in ids:
                name = f"SCEN{i-132:02}.PCX" if i < 144 else f"ROAD{i-144}.PCX"
                sheets[i] = load_pixels(install/"TERRAIN/GRASS"/name)
            for i in range(3):
                sheets[164+i] = load_pixels(install/"CITY"/city/f"{city}{i}.PCX")
            cpu.mem_write(city_name,city.lower().encode()+b"\0")
            commands.clear()
            d.run("rebuildCityPictures")
            assert len(commands) == (0 if city == "ERYTHEA" else 94), (city,len(commands))
            for kind,(src,x,y,w,h,dest,dx,dy) in commands:
                block = sheets[src].crop((x,y,x+w,y+h))
                sheets[dest].paste(block,(dx,dy),block.point(lambda c: 255 if c else 0) if kind=="masked" else None)
            assert rebuild(ct.byref(bank),str(install).encode(),b"GRASS",city.encode())
            for i in ids:
                pic = bank.pictures[i]
                assert ct.string_at(pic.pixels, pic.width*pic.height) == sheets[i].tobytes(), (city,i)
        finally:
            lib.w2d_freeMapPictures(ct.byref(bank))


def check_catalog(lib, install):
    from verify_new_scenario import Scenario
    catalog = next((install/"DATA"/name).read_bytes() for name in ("DEMOSCEN.DAT","SCENARIO.ALL","SCENARIO.DAT")
                   if (install/"DATA"/name).is_file())
    assert len(catalog) % 84 == 0
    lib.w2d_openScenario.argtypes = [ct.c_char_p, ct.c_char_p, ct.POINTER(Scenario)]
    lib.w2d_freeScenario.argtypes = [ct.POINTER(Scenario)]
    sets = set()
    for at in range(0,len(catalog),84):
        prefix = catalog[at+60:at+68].split(b"\0",1)[0].strip()
        scenario, bank = Scenario(), Pictures()
        root = str(install).encode()
        assert lib.w2d_openScenario(root,prefix,ct.byref(scenario)), prefix
        try:
            assert lib.w2d_loadMapPictures(ct.byref(bank),root,scenario.prefix,scenario.terrain,scenario.army_set), prefix
            sets.add((scenario.terrain,scenario.army_set))
            with Image.open(install/"ARMY"/scenario.army_set.decode()/(scenario.army_set.decode()+"0.PCX")) as sheet:
                assert ct.string_at(bank.pictures[122].pixels,512*64) == sheet.tobytes(), prefix
        finally:
            lib.w2d_freeMapPictures(ct.byref(bank))
            lib.w2d_freeScenario(ct.byref(scenario))
    print(f"{len(catalog)//84} scenarios opened the map art; {len(sets)} terrain and army set combinations.",flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for field in ("library","research","install"): parser.add_argument(field,type=Path)
    parser.add_argument("--edition", choices=EDITIONS)
    args = parser.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    for version in [args.edition] if args.edition else EDITIONS:
        install = args.research/"w2demo" if version.endswith("demo") else args.install
        game = Original(args.research,version)
        compare_palettes(game,lib,install)
        count = compare_armies(game,lib,install)
        compare_city_sheets(Original(args.research,version,checksum_and_fade_services=False),lib,install)
        if version in ("2.2.4", "2.2.5-demo"):
            check_catalog(lib,install)
        print(f"{version}: all three installed palettes and missing IDs matched; {count} army stacks matched, including {count//2} complete offscreen strips.",flush=True)


if __name__ == "__main__":
    main()

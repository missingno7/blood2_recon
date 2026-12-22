"""Take the pictures of Client.exe from your own copy of the game.

  python scripts/link/pictures.py [Client.exe]      default: assets/b2.1/Client.exe

The icon, the cursor, four bitmaps and the start picture are artwork of the original game, so the repository does not contain them.
This writes them to scripts/link/client, where client.rc expects them; build_all.py leaves them out when they are missing."""
import struct, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = HERE / 'client'
NAMES = ['128.ico', '26567.bmp', '30977.cur', '30994.bmp', '30995.bmp', '30996.bmp', 'splash.pcx']
CURSOR, BITMAP, ICON, GROUP_CURSOR, GROUP_ICON, START_PICTURE = 1, 2, 3, 12, 14, 12345


def resources(data):
    """{(type, name): bytes} of a PE file; types and names are numbers or strings."""
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    sections, optional = struct.unpack_from('<H', data, pe + 6)[0], struct.unpack_from('<H', data, pe + 20)[0]
    base = struct.unpack_from('<I', data, pe + 24 + 96 + 16)[0]
    table = [struct.unpack_from('<4I', data, pe + 24 + optional + 40 * i + 8) for i in range(sections)]

    def offset(rva):
        return next(rva - va + raw for size, va, rawsize, raw in table if va <= rva < va + max(size, rawsize))
    root = offset(base)

    def walk(at, path):
        named, numbered = struct.unpack_from('<2H', data, root + at + 12)
        for i in range(named + numbered):
            name, child = struct.unpack_from('<2I', data, root + at + 16 + 8 * i)
            if name >> 31:
                start = root + (name & 0x7fffffff)
                name = data[start + 2:start + 2 + 2 * struct.unpack_from('<H', data, start)[0]].decode('utf-16le')
            if child >> 31:
                yield from walk(child & 0x7fffffff, path + (name,))
            else:
                rva, size = struct.unpack_from('<2I', data, root + child)
                yield (path + (name,))[:2], data[offset(rva):offset(rva) + size]
    return dict(walk(0, ()))


def bitmap(dib):
    header, bits, colors = struct.unpack_from('<I', dib)[0], struct.unpack_from('<H', dib, 14)[0], struct.unpack_from('<I', dib, 32)[0]
    palette = 4 * (colors or (1 << bits if bits <= 8 else 0))
    return struct.pack('<2sIHHI', b'BM', 14 + len(dib), 0, 0, 14 + header + palette) + dib


def group(found, kind, single, name):
    """An .ico or .cur file from its group and its single images."""
    data = found[kind, name]
    count = struct.unpack_from('<H', data, 4)[0]
    head, images, at = data[:6], b'', 6 + 16 * count
    for i in range(count):
        entry, size, number = struct.unpack_from('<8sIH', data, 6 + 14 * i)
        image = found[single, number]
        if single == CURSOR:                    # the hot spot stands before the image; the file keeps it in the directory
            width, height = struct.unpack_from('<2H', entry)
            entry, image = struct.pack('<4B', width & 255, height // 2 & 255, 0, 0) + image[:4], image[4:]
        head += entry + struct.pack('<2I', len(image), at + len(images))
        images += image
    return head + images


def pictures(data):
    found = resources(data)
    out = {'128.ico': group(found, GROUP_ICON, ICON, 128), '30977.cur': group(found, GROUP_CURSOR, CURSOR, 30977), 'splash.pcx': found[START_PICTURE, 140]}
    out.update({'%d.bmp' % n: bitmap(found[BITMAP, n]) for n in (26567, 30994, 30995, 30996)})
    return out


def main(argv):
    source = Path(argv[0]) if argv else HERE.parents[1] / 'assets/b2.1/Client.exe'
    if not source.is_file():
        raise SystemExit('Not found: %s' % source)
    OUT.mkdir(exist_ok=True)
    try:
        found = pictures(source.read_bytes())
    except (KeyError, struct.error) as error:
        raise SystemExit('This is not Client.exe 2.1: %s' % error)
    for name, data in found.items():
        (OUT / name).write_bytes(data)
    print('%d pictures written to %s' % (len(NAMES), OUT))


if __name__ == '__main__':
    main(sys.argv[1:])

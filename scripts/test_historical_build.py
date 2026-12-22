import struct
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace

from historical_build import compare_images, without_linker_build, map_libraries, resource_payloads
from pecompare import Image


def minimal_image(stamp=0, checksum=0, extra=b''):
    """A PE32 header with no sections or data directories."""
    data = bytearray(512)
    data[:2] = b'MZ'
    struct.pack_into('<I', data, 60, 128)
    struct.pack_into('<4sHHIIIHH', data, 128, b'PE\0\0', 0x14c, 0, stamp, 0, 0, 224, 2)
    struct.pack_into('<H', data, 152, 0x10b)
    struct.pack_into('<I', data, 152 + 64, checksum)
    return data + extra


class HistoricalBuildTests(unittest.TestCase):
    def test_compare_accounts_for_timestamps_checksum_and_overlay(self):
        with TemporaryDirectory() as directory:
            path = Path(directory) / 'test.dll'

            def image(*args, **kwargs):
                path.write_bytes(minimal_image(*args, **kwargs))
                return Image(path)

            original = image()
            self.assertEqual(compare_images(original, image())['result'], 'exact')
            self.assertEqual(compare_images(original, image(1))['metadata_differences'], ['coff_timestamp'])
            self.assertEqual(compare_images(original, image(checksum=1))['result'],
                             'equal except timestamps and checksum')
            self.assertEqual(compare_images(original, image(extra=b'\0'))['result'], 'different')

    def test_only_the_linker_build_number_may_differ(self):
        def file(build, objects=5, key=0x1234, pad=0, last=b'code', stack=0x100000):
            words = [0x536e6144, 0, 0, 0, 0, objects, 2 << 16 | build, 1]
            data = bytearray(minimal_image()[:128])
            data += b''.join(struct.pack('<I', w ^ key) for w in words) + b'Rich' + struct.pack('<I', key) + bytes(8 + pad)
            struct.pack_into('<I', data, 60, len(data))
            head = bytearray(minimal_image()[128:])
            struct.pack_into('<I', head, 24 + 60, 1024)
            struct.pack_into('<I', head, 24 + 72, stack)
            return bytes((data + head).ljust(1024, b'\0') + last)

        same = without_linker_build(file(7287))
        self.assertEqual(same[1], 7287)
        self.assertEqual(same[0], without_linker_build(file(7303, key=0x9999, pad=8))[0])
        for changed in (dict(objects=6), dict(last=b'codf'), dict(stack=0x200000)):
            self.assertNotEqual(same[0], without_linker_build(file(7303, **changed))[0])

    def test_resource_languages_are_distinct(self):
        def branch(entries, resource_id):
            return SimpleNamespace(id=resource_id, name=None, directory=SimpleNamespace(entries=entries))

        leaves = [SimpleNamespace(id=language, name=None, data=SimpleNamespace(
            struct=SimpleNamespace(OffsetToData=i, Size=1, CodePage=0)))
            for i, language in enumerate((1033, 1031))]
        top = branch([branch([branch(leaves, 130)], 5)], 0)
        image = SimpleNamespace(pe=SimpleNamespace(DIRECTORY_ENTRY_RESOURCE=top.directory),
                                get=lambda rva, size: b'ab'[rva:rva + size])
        self.assertEqual(resource_payloads(image), {'[5, 130, 1033]': (b'a', 0),
                                                    '[5, 130, 1031]': (b'b', 0)})

    def test_map_archive_owners(self):
        with TemporaryDirectory() as directory:
            path = Path(directory) / 'test.map'
            path.write_text(' 0001:00000200 _foo 10001200 f LIBCMT:crt.obj\n'
                            ' 0001:00000210 _bar 10001210 f Init.obj\n')
            self.assertEqual(map_libraries(path), {'libcmt.lib'})

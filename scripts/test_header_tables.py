"""The header tables in recon/knowledge must describe the source as it is now."""
import csv, functools, re, unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TABLES = ROOT / 'recon' / 'knowledge'


@functools.lru_cache(maxsize=None)
def names(path):
    """All identifiers in one file, or None when it does not exist."""
    p = ROOT / path
    return frozenset(re.findall(r'\w+', p.read_text(encoding='latin-1'))) if p.is_file() else None


def rows(table):
    lines = [l for l in (TABLES / table).read_text(encoding='utf-8').splitlines() if not l.startswith('#')]
    return list(csv.DictReader(lines, delimiter='\t', quoting=csv.QUOTE_NONE))


class HeaderTables(unittest.TestCase):
    def test_every_owner_header_declares_its_name(self):
        wrong = [(r['name'], p) for r in rows('headers/owners.tsv') for p in r['owner'].split(', ')
                 if r['name'].split('::')[-1] not in (names(p) or ())]
        self.assertEqual(wrong, [])

    def test_every_local_declaration_names_a_source_file(self):
        self.assertEqual(sorted({r['unit'] for r in rows('headers/local_declarations.tsv') if names(r['unit']) is None}), [])

    def test_every_context_switch_is_still_used(self):
        used = set()
        for p in [*(ROOT / 'src').rglob('*'), *(ROOT / 'recon/manifests').glob('*.json')]:
            if p.suffix in ('.h', '.cpp', '.c', '.json'):
                used |= names(p.relative_to(ROOT).as_posix())
        self.assertEqual([r['switch'] for r in rows('headers/context_switches.tsv') if r['switch'] not in used], [])

    def test_origin_table_lists_every_source_file(self):
        listed = {r['file'] for r in rows('licensing/source_origins.tsv')}
        actual = {p.relative_to(ROOT).as_posix() for p in (ROOT / 'src').rglob('*') if p.is_file()}
        self.assertEqual(listed ^ {f for f in actual if not f.startswith('src/game/')}, set())


if __name__ == '__main__':
    unittest.main()

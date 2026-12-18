"""Check the game defaults and overrides with no game data or installed app."""
from contextlib import redirect_stdout
from io import StringIO
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

GAME = Path(__file__).resolve().parent
ROOT = GAME.parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / 'nxnative/dm/mac')]
import pack_app
import switch2mac


class LauncherTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.work = Path(tmp.name)
        (self.work / 'title.txt').write_text('0400C3F00006E000')
        (self.work / 'build/patched').mkdir(parents=True)
        env = patch.dict(os.environ, {k: v for k, v in os.environ.items() if not k.startswith('DM_')}, clear=True)
        env.start()
        self.addCleanup(env.stop)
        listing = self.work / 'launcher.json'
        subprocess.run([sys.executable, GAME / 'launcher.py', ROOT / 'nxnative', self.work / 'build/patched', listing],
                       check=True, stdout=subprocess.DEVNULL)
        self.rows = json.loads(listing.read_text())['settings']
        self.defaults = {r['env']: r['default'] for r in self.rows}

    def raw(self, *args):
        buf = StringIO()
        with patch.object(switch2mac, 'py', return_value=sys.executable), redirect_stdout(buf):
            switch2mac.run_game(SimpleNamespace(work=self.work, print=True, vars=args))
        return dict(pair.split('=', 1) for pair in buf.getvalue().split() if pair.startswith('DM_') and '=' in pair)

    def test_recommendations(self):
        self.assertEqual(len(self.rows), len(self.defaults))
        expected = dict(DM_FULLSCREEN='1', DM_NVN_NX2_SCENERY='1', DM_NVN_NX2_RANGE_SIZE='1',
                        DM_MEM_MAP_LIMIT='1', DM_NVN_PKG_WALL='1', DM_NVN_PKG_EVICT='4',
                        DM_SPARSE_CHUNK_MB='8', DM_SPARSE_DRAIN='1', DM_SPARSE_RT='1',
                        DM_NVN_SDX_CACHE='1', DM_NVN_CBUF_CACHE='1', DM_NVN_ENC_THREAD='1',
                        DM_NVN_TBDR='1', DM_NVN_SKIP_FS='83ea368cd702b9de,b655102c70882fe9',
                        DM_PRESENT_UPSCALE='metalfx', DM_PRESENT_LATENCY_BY_SCREEN='1', DM_FULLSCREEN_STYLE='auto',
                        DM_PAD_HOLD='1', DM_PAD_COMPACT='1', DM_RUMBLE='1', DM_RUMBLE_GAIN='3.0', DM_RUMBLE_FLOOR='0.25')
        self.assertEqual(self.defaults['DM_JOYCON_SPLIT'], '0')
        fixed = {line.split('=', 1)[0] for line in (GAME / 'env.txt').read_text().splitlines() if '=' in line}
        self.assertTrue(fixed.isdisjoint(self.defaults))
        for row in self.rows:
            key = row['env']
            if key in expected:
                self.assertEqual(row['default'], expected.pop(key))
                text = dict(row['options'])[row['default']] if row['kind'] == 'choice' else row['label'] + row['note']
                self.assertIn('(recommended)', text, key)
        self.assertFalse(expected)

    def test_launch_paths(self):
        raw = self.raw()
        self.assertEqual(raw['DM_NVN_TBDR_OFF'], 'store')
        self.assertEqual(raw['DM_FPS'], '60')
        for key in ('DM_NVN_ASYNC_SUBMIT', 'DM_NVN_SKIP_CS'):
            self.assertNotIn(key, raw)
        rules = pack_app.settings_rules(self.rows)
        self.assertEqual({r['env']: r['default'] for r in rules}, self.defaults)
        for rule in rules:
            self.assertEqual(raw[rule['env']], rule['default'])
            if 'values' in rule:
                self.assertIn(rule['default'], rule['values'])
                self.assertGreater(len(set(rule['values'])), 1)
            else:
                self.assertTrue(rule['min'] <= float(rule['default']) <= rule['max'])

    def test_groups(self):
        basic = [r['env'] for r in self.rows if r['level'] == 'basic']
        self.assertEqual(basic, ['DM_FULLSCREEN', 'DM_OVERLAY', 'DM_NVN_SKIP_FS',
                                 'DM_JOYCON_SPLIT', 'DM_RUMBLE', 'DM_RUMBLE_GAIN'])
        testing = {r['env']: r['default'] for r in self.rows if r['level'] == 'testing'}
        self.assertEqual(testing, dict(DM_NVN_MEM_LIFE='0', DM_TEST_PLAYERS='0', DM_FOCUS_IGNORE='0'))
        self.assertEqual({r['section'] for r in self.rows}, {'Play', 'Controls'})
        self.assertEqual(self.raw('DM_FULLSCREEN=0')['DM_FULLSCREEN'], '0')

    def test_overrides(self):
        os.environ['DM_NVN_PKG_EVICT'] = '60'
        os.environ['DM_NVN_CBUF_CACHE'] = '1'
        other = {r['env']: r['off'] for r in self.rows if r['kind'] == 'toggle'}
        other.update(DM_JOYCON_SPLIT='1', DM_PRESENT_UPSCALE='off', DM_RUMBLE_FLOOR='0')
        raw = self.raw(*(f'{k}={v}' for k, v in other.items()))
        self.assertEqual(raw['DM_NVN_PKG_EVICT'], '60')
        self.assertEqual({k: raw[k] for k in other}, other)
        self.assertNotIn('DM_SPARSE_RT', self.raw('DM_LAUNCHER_DEFAULTS=0'))
        self.assertFalse((self.work / 'run/ctl.txt').exists())


if __name__ == '__main__':
    unittest.main()

#!/usr/bin/env python3
"""Проверка единообразия платформ: одна и та же игра на x86-64 (нативная сборка, gamecli) и на
wasm32 (Node.js) при одинаковых seed и клавишах даёт идентичные хэши памяти на каждом такте.
Без Node.js или build/game.wasm тест пропускается."""
import os
import random
import re
import shutil
import subprocess
import unittest

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
GAMECLI = os.path.join(ROOT, 'build', 'gamecli')
SCRIPT = os.path.join(ROOT, 'game', 'pong.lua')
WASM = os.path.join(ROOT, 'build', 'game.wasm')
RUN = os.path.join(ROOT, 'tests', 'wasm_run.js')
NODE = shutil.which('node')


def native(seed, keys):
    p = subprocess.run([GAMECLI, SCRIPT, '--seed', str(seed), '--trace', '--keys', ','.join(map(str, keys))],
                       capture_output=True, text=True, timeout=60)
    return re.findall(r'hash=([0-9a-f]{8})', p.stdout), p.stdout


def wasm(seed, keys):
    p = subprocess.run([NODE, RUN, WASM, str(seed), ','.join(map(str, keys))], capture_output=True, text=True, timeout=60)
    assert p.returncode == 0, p.stdout + p.stderr
    lines = p.stdout.split('\n')
    return [l for l in lines if re.fullmatch(r'[0-9a-f]{8}', l)], lines


@unittest.skipUnless(NODE and os.path.exists(WASM) and os.path.exists(GAMECLI), 'нужны node, build/game.wasm и build/gamecli')
class CrossPlatform(unittest.TestCase):
    def test_hashes_match_on_every_tick(self):
        rng = random.Random(2025)
        for _ in range(25):
            seed = rng.randint(1, 2 ** 31 - 1)
            keys = [rng.choice([0, 0, 1, 2, 5]) for _ in range(rng.randint(10, 800))]
            a, _ = native(seed, keys)
            b, _ = wasm(seed, keys)
            self.assertEqual(len(a), len(keys) + 1)
            self.assertEqual(a, b, 'seed=%d' % seed)

    def test_long_game_reaches_game_over_identically(self):
        keys = [0] * 4000
        a, text = native(5, keys)
        b, lines = wasm(5, keys)
        self.assertEqual(a, b)
        last = [l for l in text.splitlines() if l.startswith('state=')][-1]
        self.assertRegex(last, r'state=[12] ', 'партия должна закончиться')

    def test_wasm_reports_screen_size(self):
        _, lines = wasm(1, [])
        self.assertIn('w=40 h=20', '\n'.join(lines))


def run_wasm_file(path, seed, keys):
    return subprocess.run([NODE, RUN, path, str(seed), ','.join(map(str, keys))], capture_output=True, text=True, timeout=60)


@unittest.skipUnless(NODE, 'нужен node')
class WasmErrors(unittest.TestCase):
    """В wasm-сборке ошибки Lua фатальны: выполнение останавливается, сообщение доступно окружению."""

    def test_runtime_error_traps_with_message(self):
        path = os.path.join(ROOT, 'build', 'test_runtime_error.wasm')
        if not os.path.exists(path):
            self.skipTest('нет ' + path)
        ok = run_wasm_file(path, 1, [0, 0])                       # до ошибки всё работает
        self.assertEqual(ok.returncode, 0, ok.stdout + ok.stderr)
        bad = run_wasm_file(path, 1, [0, 0, 0, 0])
        self.assertEqual(bad.returncode, 3)
        self.assertIn('trap message=', bad.stdout)
        self.assertIn('error_here', bad.stdout)                   # текст ошибки Lua дошёл до окружения

    def test_infinite_loop_is_stopped(self):
        path = os.path.join(ROOT, 'build', 'test_infinite_loop.wasm')
        if not os.path.exists(path):
            self.skipTest('нет ' + path)
        bad = run_wasm_file(path, 1, [0])
        self.assertEqual(bad.returncode, 3)
        self.assertIn('лимит инструкций', bad.stdout)


if __name__ == '__main__':
    unittest.main(verbosity=1)

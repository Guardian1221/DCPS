#!/usr/bin/env python3
"""Интеграционные и property-based тесты игры: настоящий скрипт game/pong.lua выполняется хостом
(build/gamecli), кадры разбираются и проверяются на инварианты игры.

Property-based часть: генератор случайных последовательностей клавиш (с фиксированными
начальными значениями, поэтому тесты воспроизводимы) и набор свойств, которые обязаны
выполняться на каждом кадре любой партии. Библиотека hypothesis не нужна."""
import os
import random
import re
import subprocess
import sys
import unittest

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')

GAMECLI = os.path.join(ROOT, 'build', 'gamecli')
SCRIPT = os.path.join(ROOT, 'game', 'pong.lua')
W, H, PH, LX, RX, WIN = 40, 20, 5, 2, 37, 5
UP, DOWN, FIRE = 1, 2, 5
CH = {' ': 0, '#': 1, '|': 2, 'O': 3, ':': 4}
STATUS = re.compile(r'state=(\d+) score=(\d+) score2=(\d+) delay=(\d+) hash=([0-9a-f]{8})')

class Frame:
    def __init__(self, lines, status):
        self.cells = [[CH[c] for c in line] for line in lines]
        m = STATUS.fullmatch(status)
        self.state, self.score, self.score2, self.delay = (int(m.group(i)) for i in range(1, 5))
        self.hash = m.group(5)

    def find(self, code):
        return [(x, y) for y in range(H) for x in range(W) if self.cells[y][x] == code]

    @property
    def ball(self):
        return self.find(3)[0]

    def paddle(self, col):
        ys = [y for y in range(H) if self.cells[y][col] == 2]
        return ys


def parse(text):
    lines = text.splitlines()
    frames, i = [], 0
    while i + H < len(lines) and STATUS.fullmatch(lines[i + H]):
        frames.append(Frame(lines[i:i + H], lines[i + H]))
        i += H + 1
    return frames


def play(keys, seed=1):
    p = subprocess.run([GAMECLI, SCRIPT, '--seed', str(seed), '--trace', '--keys', ','.join(map(str, keys))],
                       capture_output=True, text=True, timeout=60)
    assert 'error=' not in p.stdout, p.stdout[-200:]
    return parse(p.stdout)


class Interactive:
    """Партия, в которой клавиши выбираются по текущему кадру (бот)."""
    def __init__(self, seed):
        self.p = subprocess.Popen([GAMECLI, SCRIPT, '--seed', str(seed), '--interactive'],
                                  stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        self.frame = self.read()

    def read(self):
        lines = [self.p.stdout.readline().rstrip('\n') for _ in range(H + 1)]
        return Frame(lines[:H], lines[H])

    def press(self, key):
        self.p.stdin.write('%d\n' % key)
        self.p.stdin.flush()
        self.frame = self.read()
        return self.frame

    def close(self):
        self.p.stdin.close()
        self.p.wait(timeout=10)
        self.p.stdout.close()


def check_invariants(t, f, prev=None):
    # границы и сетка
    for x in range(W):
        t.assertEqual((f.cells[0][x], f.cells[H - 1][x]), (1, 1))
    t.assertEqual(len(f.find(3)), 1, 'должен быть ровно один мяч')
    bx, by = f.ball
    t.assertTrue(1 <= bx <= W - 2 and 1 <= by <= H - 2, 'мяч внутри поля: %s' % ((bx, by),))
    # ракетки: PH клеток подряд в своих столбцах, внутри поля
    for col in (LX, RX):
        ys = f.paddle(col)
        t.assertEqual(ys, list(range(ys[0], ys[0] + PH)), 'ракетка непрерывна')
        t.assertTrue(ys[0] >= 1 and ys[-1] <= H - 2)
    t.assertEqual(len(f.find(2)), 2 * PH)
    # счёт и состояние согласованы
    t.assertTrue(0 <= f.score <= WIN and 0 <= f.score2 <= WIN)
    if f.state == 0:
        t.assertTrue(f.score < WIN and f.score2 < WIN)
    elif f.state == 2:
        t.assertEqual(f.score, WIN)
    elif f.state == 1:
        t.assertEqual(f.score2, WIN)
    else:
        t.fail('недопустимое состояние %d' % f.state)
    if prev is not None and f.state == 0 and prev.state == 0:
        t.assertTrue(f.score >= prev.score and f.score2 >= prev.score2, 'счёт не убывает')
        t.assertLessEqual((f.score - prev.score) + (f.score2 - prev.score2), 1, 'не больше одного очка за такт')
        # ракетка игрока сдвигается не более чем на 1, ракетка компьютера тоже
        t.assertLessEqual(abs(f.paddle(LX)[0] - prev.paddle(LX)[0]), 1)
        t.assertLessEqual(abs(f.paddle(RX)[0] - prev.paddle(RX)[0]), 1)
        # мяч смещается не более чем на 1 клетку по каждой оси, кроме подачи после очка
        if (f.score, f.score2) == (prev.score, prev.score2):
            t.assertLessEqual(abs(f.ball[0] - prev.ball[0]), 1)
            t.assertLessEqual(abs(f.ball[1] - prev.ball[1]), 1)


class Scenarios(unittest.TestCase):
    def test_initial_frame(self):
        f = play([], seed=3)[0]
        check_invariants(self, f)
        self.assertEqual((f.state, f.score, f.score2, f.delay), (0, 0, 0, 60))
        self.assertEqual(f.paddle(LX), list(range(7, 12)))        # по центру
        self.assertEqual(f.paddle(RX), list(range(7, 12)))
        self.assertEqual(f.ball[0], W // 2)

    def test_same_seed_same_game_different_seed_differs(self):
        keys = [UP, DOWN, 0] * 40
        a, b, c = (play(keys, s) for s in (7, 7, 8))
        self.assertEqual([f.hash for f in a], [f.hash for f in b])
        self.assertNotEqual([f.hash for f in a], [f.hash for f in c])

    def test_player_paddle_moves_and_is_clamped(self):
        fr = play([UP] * 12, seed=1)
        self.assertEqual(fr[1].paddle(LX)[0], fr[0].paddle(LX)[0] - 1)
        self.assertEqual(fr[-1].paddle(LX)[0], 1)                 # упёрлась в верхнюю границу
        fr = play([DOWN] * 20, seed=1)
        self.assertEqual(fr[-1].paddle(LX)[-1], H - 2)

    def test_idle_player_usually_loses(self):
        states = [play([0] * 4000, seed)[-1].state for seed in range(1, 21)]
        self.assertGreaterEqual(states.count(1), 12, 'проигрышей простоя: %s' % states)
        self.assertEqual(states.count(0), 0, 'партия должна заканчиваться')

    def lost_game_seed(self):
        for seed in range(1, 40):
            if play([0] * 4000, seed)[-1].state == 1:
                return seed
        self.fail('не нашлось проигранной партии')

    def test_game_over_freezes_until_fire_then_restarts(self):
        seed = self.lost_game_seed()
        fr = play([0] * 4000 + [UP, DOWN, 0], seed)
        over = [i for i, f in enumerate(fr) if f.state == 1][0]
        self.assertEqual(len({f.hash for f in fr[over:]}), 1, 'после конца игры кадр не меняется')
        fr = play([0] * 4000 + [FIRE], seed)
        self.assertEqual((fr[-1].state, fr[-1].score, fr[-1].score2), (0, 0, 0))
        check_invariants(self, fr[-1])

    def test_fire_during_game_is_ignored(self):
        a = play([0, FIRE, 0, 0], seed=2)
        b = play([0, 0, 0, 0], seed=2)
        self.assertEqual(a[-1].hash, b[-1].hash)

    def test_ball_bounces_off_walls(self):
        fr = play([0] * 200, seed=4)
        ys = [f.ball[1] for f in fr]
        self.assertTrue(min(ys) >= 1 and max(ys) <= H - 2)
        self.assertGreater(len(set(ys)), 1)


class BotPlay(unittest.TestCase):
    """Бот, следящий за мячом, обязан обыгрывать компьютер: проверяет, что игра проходима и победа достижима."""

    def play_bot(self, seed, limit=6000):
        g = Interactive(seed)
        prev, n = g.frame, 0
        try:
            while g.frame.state == 0 and n < limit:
                f = g.frame
                centre = f.paddle(LX)[0] + PH // 2
                by = f.ball[1]
                key = UP if by < centre else DOWN if by > centre else 0
                g.press(key)
                check_invariants(self, g.frame, prev)
                prev, n = g.frame, n + 1
            return g.frame
        finally:
            g.close()

    def test_tracking_bot_wins(self):
        results = [self.play_bot(seed).state for seed in range(1, 9)]
        self.assertGreaterEqual(results.count(2), 7, 'бот выиграл %d из 8: %s' % (results.count(2), results))


class Properties(unittest.TestCase):
    """Property-based: на любых случайных клавишах выполняются инварианты каждого кадра."""

    def random_keys(self, rng):
        mode = rng.choice(['uniform', 'sticky', 'burst'])
        n = rng.randint(50, 1500)
        if mode == 'uniform':
            return [rng.choice([0, 1, 2, 3, 4, 5, 99, -7]) for _ in range(n)]
        if mode == 'sticky':
            keys, k = [], 0
            while len(keys) < n:
                k = rng.choice([0, UP, DOWN, FIRE])
                keys += [k] * rng.randint(1, 30)
            return keys
        return [rng.choice([UP, DOWN]) if (i // 20) % 2 else 0 for i in range(n)]

    def test_invariants_on_random_games(self):
        rng = random.Random(20240601)
        for case in range(40):
            seed = rng.randint(1, 2 ** 31 - 1)
            keys = self.random_keys(rng)
            frames = play(keys, seed)
            self.assertEqual(len(frames), len(keys) + 1)
            prev = None
            for i, f in enumerate(frames):
                try:
                    check_invariants(self, f, prev if keys[i - 1] != FIRE else None)
                except AssertionError as e:
                    raise AssertionError('seed=%d, такт %d, ключи=%s...: %s' % (seed, i, keys[:i][-10:], e))
                prev = f

    def test_determinism_property(self):
        rng = random.Random(7)
        for _ in range(15):
            seed, keys = rng.randint(1, 10 ** 6), self.random_keys(rng)
            self.assertEqual([f.hash for f in play(keys, seed)], [f.hash for f in play(keys, seed)])

    def test_prefix_property(self):
        """Прогон префикса последовательности даёт тот же кадр, что и соответствующий кадр полного прогона."""
        rng = random.Random(99)
        for _ in range(10):
            seed, keys = rng.randint(1, 10 ** 6), self.random_keys(rng)
            full = play(keys, seed)
            cut = rng.randint(0, len(keys))
            self.assertEqual(play(keys[:cut], seed)[-1].hash, full[cut].hash)


if __name__ == '__main__':
    unittest.main(verbosity=1)

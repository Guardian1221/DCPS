#!/usr/bin/env python3
"""Интеграционный тест терминальной версии (Unix-подобные системы): игра запускается в
псевдотерминале, получает нажатия клавиш и должна выводить кадры и корректно завершаться."""
import os
import pty
import select
import subprocess
import sys
import time
import unittest

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
PONG = os.path.join(ROOT, 'build', 'pong')


def run_in_pty(keys, seed=3, run_time=0.6, quit_key=b'q'):
    pid, fd = pty.fork()
    if pid == 0:
        os.execv(PONG, [PONG, '--seed', str(seed)])
    out = b''

    def drain(t):
        nonlocal out
        end = time.time() + t
        while time.time() < end:
            r, _, _ = select.select([fd], [], [], 0.05)
            if r:
                try:
                    chunk = os.read(fd, 65536)
                except OSError:
                    return
                if not chunk:
                    return
                out += chunk

    drain(0.3)
    for k in keys:
        os.write(fd, k)
        drain(0.15)
    drain(run_time)
    if quit_key:
        os.write(fd, quit_key)
    drain(0.5)
    deadline = time.time() + 3
    status = None
    while time.time() < deadline:
        done, st = os.waitpid(pid, os.WNOHANG)
        if done:
            status = st
            break
        drain(0.1)
    if status is None:
        os.kill(pid, 9)
        os.waitpid(pid, 0)
        raise AssertionError('игра не завершилась после q')
    os.close(fd)
    return out.decode('utf-8', 'replace'), os.waitstatus_to_exitcode(status)


class Terminal(unittest.TestCase):
    def test_runs_draws_frames_and_quits(self):
        out, code = run_in_pty([b'w', b's', b'\x1b[A', b'\x1b[B'])
        self.assertEqual(code, 0)
        self.assertIn('\x1b[?25l', out)                  # курсор скрыт
        self.assertTrue(out.rstrip().endswith('\x1b[?25h') or '\x1b[?25h' in out)   # и восстановлен
        self.assertIn('PING-PONG', out)
        self.assertGreater(out.count('PING-PONG'), 5, 'должно быть несколько кадров')
        self.assertIn('#' * 40, out)                     # стены поля
        self.assertIn('Вы: 0', out)

    def test_ctrl_c_byte_quits(self):
        out, code = run_in_pty([], quit_key=b'\x03')
        self.assertEqual(code, 0)

    def test_stdin_closed_without_tty_exits_cleanly(self):
        p = subprocess.run([PONG, '--seed', '1'], stdin=subprocess.DEVNULL, capture_output=True, timeout=10)
        self.assertEqual(p.returncode, 0)
        self.assertIn(b'PING-PONG', p.stdout)

    def test_bad_arguments(self):
        p = subprocess.run([PONG, '--bogus'], capture_output=True, timeout=10, stdin=subprocess.DEVNULL)
        self.assertEqual(p.returncode, 2)


if __name__ == '__main__':
    unittest.main(verbosity=1)

import glob, os, shutil, subprocess, sys, tempfile, unittest

SPASM, PRG = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
NAME = os.path.basename(PRG)
WORK = tempfile.mkdtemp(prefix='gem')
EMU = os.path.join(WORK, 'emu68')


class App(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp(dir=WORK)
        os.mkdir(os.path.join(self.d, 'CLIPBRD'))
        shutil.copy(PRG, os.path.join(self.d, NAME))

    def put(self, n, s):
        p = os.path.join(self.d, n)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'wb') as f:
            f.write(s if isinstance(s, bytes) else s.replace('\n', '\r\n').encode('latin-1'))

    def get(self, n, how='latin-1'):
        with open(os.path.join(self.d, n), 'rb') as f:
            s = f.read()
        return s.decode(how).replace('\r\n', '\n') if how else s

    def there(self, n):
        return os.path.exists(os.path.join(self.d, n))

    def run_(self, script, *args, multi=True, limit=9000, **env):
        self.put('../s', script)
        e = dict(os.environ, EMU_LONG='1', **{k: str(v) for k, v in env.items()})
        if multi:
            e.update(EMU_MULTI='1', EMU_MINT='1')
        r = subprocess.run([EMU, '-max', str(limit), '-gem', '../s', NAME, *args], cwd=self.d, env=e, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
        out = r.stdout.decode('latin-1')
        for p in glob.glob(os.path.join(self.d, '*.ppm')):
            if os.environ.get('SHOTS'):
                shutil.copy(p, os.path.join(os.environ['SHOTS'], self._testMethodName + '-' + os.path.basename(p)))
            os.remove(p)
        self.assertEqual(r.returncode, 0, out)
        self.assertNotIn('left open', out)
        return out

    MODES = {}, {'EMU_MONO': 1}, {'EMU_FONT': '8x8'}, {'EMU_FONT': '10x20'}


A = 'one\ntwo\nthree\nfour\nfive\nsix\nseven\neight\nnine\nten\neleven\ntwelve\nthirteen\nfourteen\nfifteen\n'
B = 'one\n2\nthree\nfour\nfive\nsix\nseven\nsieben\neight\nnine\nten\neleven\ntwelve\nthirteen\nfourteen\n'


class Tests(App):
    def setUp(self):
        super().setUp()
        self.put('OLD\\A.TXT'.replace('\\', '/'), A)
        self.put('NEW/A.TXT', B)

    def rexx(self, *pairs, **more):             # commands with their answers
        s = ''
        for p in pairs:
            c, want = p if isinstance(p, tuple) else (p, None)
            rc = 0
            if c[0] == '!':
                rc, c = 10, c[1:]
            s += 'rexx %d %s\n' % (rc, c) + ('result %s\n' % want if want is not None else '')
        return self.run_(more.get('before', '') + s + more.get('end', 'rexx 0 QUIT\n'), EMU_REXX=1, limit=20000)

    OPEN = 'COMPARE C:\\OLD\\A.TXT C:\\NEW\\A.TXT'

    def test_look(self):
        self.put('NEW/B.TXT', 'only here\n')
        self.put('OLD/C.TXT', 'same\n')
        self.put('NEW/C.TXT', 'same\n')
        for env in (*self.MODES, {'EMU_COLOURS': 256}):
            self.put('THEME.INF', 'Dune 3\r\n' if 'EMU_COLOURS' in env else 'Atari 0\r\n')
            self.run_('rexx 0 %s\nresult =3\nidle\nexpect sieben\nshot a.ppm\nkey ^D\nidle\nshot b.ppm\nrexx 0 FOLDERS C:\\OLD C:\\NEW\nidle\nexpect only >\nshot c.ppm\nrexx 0 QUIT\n' % self.OPEN, EMU_REXX=1, **env)

    def test_script(self):
        self.rexx((self.OPEN, '=3'), ('DIFFERENCES', '2 2|2 2'), 'PATCH C:\\P.DIF', ('SAME C:\\OLD\\A.TXT C:\\NEW\\A.TXT', '=0'), ('SAME C:\\OLD\\A.TXT C:\\OLD\\A.TXT', '=1'), '!SAME C:\\X C:\\OLD\\A.TXT',
                  ('RIGHT 1', '=2'), '!' + self.OPEN, 'UNDO', ('DIFFERENCES', '2 2|2 2'), '!UNDO', ('LEFT 2', '=2'), 'GOTO 2', '!GOTO 3', 'SAVE', '!COMPARE C:\\NO C:\\NO')
        self.assertEqual(self.get('OLD/A.TXT'), A.replace('seven\n', 'seven\nsieben\n'))
        self.assertEqual(self.get('NEW/A.TXT'), B)
        self.assertIn(b'\r\n', self.get('OLD/A.TXT', None))
        p = self.get('P.DIF').split('\n')
        self.assertEqual(p[:6], ['--- OLD/A.TXT', '+++ NEW/A.TXT', '@@ -1,10 +1,11 @@', ' one', '-two', '+2'])

    def test_ignore(self):
        self.put('NEW/A.TXT', A.replace('two', 'TWO').replace('five', ' five  ').replace('ten\n', 'ten\n\n'))
        self.rexx((self.OPEN, '=3'), ('IGNORE CAPITALS', '=2'), ('IGNORE BLANKS', '=2'), ('IGNORE CAPITALS BLANKS EMPTY', '=0'), '!IGNORE ME', ('IGNORE', '=3'), 'RIGHT ALL', ('DIFFERENCES', '='), 'SAVE RIGHT')
        self.assertEqual(self.get('NEW/A.TXT'), A)

    def test_ends(self):                        # lines keep the ends that a file has, and the last one may have none
        self.put('OLD/A.TXT', b'a\nb\nc')
        self.put('NEW/A.TXT', b'a\r\nx\r\nc\r\n')
        self.rexx((self.OPEN, '=1'), 'LEFT ALL', 'SAVE')
        self.assertEqual(self.get('OLD/A.TXT', None), b'a\nx\nc\n')

    def test_binary(self):
        self.put('OLD/X', bytes(range(64)))
        self.put('NEW/X', bytes(range(40)) + b'!' + bytes(range(41, 64)))
        self.rexx(('COMPARE C:\\OLD\\X C:\\NEW\\X', '=1'), ('DIFFERENCES', '=3 3|3 3'), '!LEFT 1', end='expect 000020\nrexx 0 QUIT\n')
        self.rexx('COMPARE C:\\OLD\\A.TXT C:\\NEW\\X', end='rexx 0 QUIT\n')

    def test_folders(self):
        self.put('NEW/SUB/B.TXT', 'only here\n')
        self.put('OLD/C.TXT', 'same\n')
        self.put('NEW/C.TXT', 'same\n')
        self.put('OLD/D.TXT', 'gone\n')
        self.rexx(('FOLDERS C:\\OLD C:\\NEW', '|OTHER'), ('FOLDERS C:\\OLD C:\\NEW', 'D.TXT|6|-1|LEFT'), 'COPY LEFT SUB\\B.TXT', '!COPY LEFT D.TXT', '!COPY LEFT X', 'COPY RIGHT D.TXT', ('FOLDERS C:\\OLD C:\\NEW', '=A.TXT|104|101|OTHER'))
        self.assertEqual(self.get('OLD/SUB/B.TXT'), 'only here\n')

    def test_by_hand(self):                     # the next one, over to the left, back, and a question about what is not saved
        self.run_('rexx 0 %s\nidle\nkey ^N\nexpect Difference 2 of 3\nkey ^L\nexpect Difference 2 of 2\nkey ^Z\nexpect of 3\nkey ^P\nkey ^L\nkey ^Q\nexpect was changed\nkey Return\n' % self.OPEN, EMU_REXX=1)
        self.assertEqual(self.get('OLD/A.TXT'), A.replace('two', '2'))

    def test_two_paths(self):                   # as the desktop gives them
        self.run_('idle\nexpect Difference 1 of 3\nkey ^Q\n', 'C:\\OLD\\A.TXT', 'C:\\NEW\\A.TXT')

    def test_big(self):
        self.put('OLD/A.TXT', ''.join('line %d\n' % i for i in range(4000)))
        self.put('NEW/A.TXT', ''.join('line %d\n' % (i + (i % 97 == 0) * 9000) for i in range(4000)))
        self.rexx((self.OPEN, '=42'), 'RIGHT ALL', ('DIFFERENCES', '='), 'SAVE')
        self.assertEqual(self.get('OLD/A.TXT', None), self.get('NEW/A.TXT', None))


if __name__ == '__main__':
    subprocess.run(['cc', '-O2', '-w', '-o', EMU, *glob.glob(SPASM + '/tests/emu/*.c'), '-lm'], check=True)
    names = [a if '.' in a else 'Tests.' + a for a in sys.argv[3:]]
    del sys.argv[1:]
    try:
        r = unittest.TextTestRunner(verbosity=1).run(unittest.defaultTestLoader.loadTestsFromNames(names or ['Tests'], sys.modules['__main__']))
    finally:
        shutil.rmtree(WORK, True)
    sys.exit(not r.wasSuccessful())

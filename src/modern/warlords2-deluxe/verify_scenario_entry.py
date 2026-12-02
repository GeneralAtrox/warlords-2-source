"""Open Erythea from the installed catalog in the native or 16-bit DOS w2dplay."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    parser.add_argument('--install', required=True, type=Path)
    parser.add_argument('--dosbox', type=Path)
    args = parser.parse_args()
    if not __debug__: raise SystemExit('Run without -O.')
    install = args.install.resolve()
    catalog = (install/'DATA/SCENARIO.ALL').read_bytes()
    index, = [i for i in range(len(catalog)//84) if catalog[i*84:i*84+20].split(b'\0')[0] == b'Erythea Campaign']
    script = ('\r\n'.join([str(index), 'off 0', 'human 0', 'start']) + '\r\n').encode()
    if args.dosbox:
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)
            shutil.copyfile(args.executable, path/'GAME.EXE')
            (path/'INPUT.TXT').write_bytes(script)
            conf = path/'RUN.CONF'
            conf.write_text('[sdl]\nfullscreen=false\n[cpu]\ncycles=max\n[mixer]\nnosound=true\n'
                            f'[autoexec]\nmount c .\nmount d "{install}"\nc:\n'
                            'game --new d:/ < input.txt > output.txt\nif not errorlevel 1 echo PASS>passed.txt\nexit\n',
                            encoding='ascii')
            subprocess.run([str(args.dosbox.resolve()), '-conf', str(conf)], cwd=path, check=True,
                           env=dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy'),
                           creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0), capture_output=True, timeout=45)
            result=(path/'OUTPUT.TXT').read_text(encoding='cp437')
            assert (path/'PASSED.TXT').is_file(), result
    else:
        result = subprocess.run([str(args.executable.resolve()), '--new', str(install)], input=script,
                                capture_output=True, check=True).stdout.decode('cp437')
    expected = (f'{index}  Erythea Campaign', '80 cities  |  40 sites  |  army set ERYTHEA',
                'human    home (86,8), 200 gold', 'off      home (86,8), 200 gold',
                'human    home (86,8), 200 gold', 'Scenario and player setup accepted.',
                'World turn 1: 12 rich sites, 8 placed items.',
                'Side 0  Mirea  defence 2  unit 1 (1 turn)  unit 4 (2 turns)  unit 10 (2 turns)',
                'Starting armies: 80. First side: 0 (Sirians), 1 army.')
    pos = 0
    for item in expected:
        at = result.find(item,pos)
        assert at >= 0, (item,result[-1500:])
        pos = at + len(item)
    print('Erythea catalog selection, side removal, restoration and acceptance passed.')


if __name__ == '__main__': main()

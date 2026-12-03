"""Play Erythea and the installed tutorial through the native or DOS executable."""
import argparse
import hashlib
import re
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def play(args, commands):
    install = args.install.resolve()
    script = ('\r\n'.join(commands) + '\r\n').encode()
    if args.dosbox:
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)
            shutil.copyfile(args.executable, path/'GAME.EXE')
            (path/'INPUT.TXT').write_bytes(script)
            conf = path/'RUN.CONF'
            conf.write_text('[sdl]\nfullscreen=false\n[cpu]\ncycles=max\n[mixer]\nnosound=true\n'
                            f'[autoexec]\nmount c .\nmount d "{install}"\nc:\nset W2D_RUNTIME_SEED=1\n'
                            'game --new d:/ < input.txt > output.txt\nif not errorlevel 1 echo PASS>passed.txt\nexit\n',
                            encoding='ascii')
            subprocess.run([str(args.dosbox.resolve()), '-conf', str(conf)], cwd=path, check=True,
                           env=dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy'),
                           creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0), capture_output=True, timeout=45)
            result=(path/'OUTPUT.TXT').read_text(encoding='cp437')
            assert (path/'PASSED.TXT').is_file(), result
    else:
        result = subprocess.run([str(args.executable.resolve()), '--new', str(install)], input=script,
                                capture_output=True,check=True,env=dict(os.environ,W2D_RUNTIME_SEED='1')).stdout.decode('cp437')
    return result.replace('\r\n','\n')


def check_text(result, expected):
    pos = 0
    for item in expected:
        at = result.find(item,pos)
        assert at >= 0, (item,result[-1500:])
        pos = at + len(item)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    parser.add_argument('--install', required=True, type=Path)
    parser.add_argument('--dosbox', type=Path)
    args = parser.parse_args()
    if not __debug__: raise SystemExit('Run without -O.')
    install = args.install.resolve()
    catalog = (install/'DATA/SCENARIO.ALL').read_bytes()
    titles=[catalog[i:i+20].split(b'\0')[0] for i in range(0,len(catalog),84)]
    index=titles.index(b'Erythea Campaign')
    result=play(args,[str(index), 'off 0', 'human 0', 'human 1', 'start', 'begin', 'accept',
                     'build 1', 'done', 'armies', 'army 80', 'move 85 8', 'end', 'begin', 'decline', 'done', 'quit'])
    check_text(result,(f'{index}  Erythea Campaign', '80 cities  |  40 sites  |  army set ERYTHEA',
                'human    home (86,8), 200 gold', 'off      home (86,8), 200 gold',
                'human    home (86,8), 200 gold', 'Scenario and player setup accepted.',
                'World turn 1: 12 rich sites, 8 placed items.',
                'Side 0  Mirea  defence 2  unit 1 (1 turn)  unit 4 (2 turns)  unit 10 (2 turns)',
                'Starting armies: 80. First side: 0 (Sirians), 1 army.',
                'Turn 1, side 0, 230 gold.', 'Sir Accolon offers to join you at Mirea.',
                'slot 1  unit 1  1 phase (producing)', 'Side 0 is ready for orders.',
                '80  unit 28  (86,8)  movement 16  strength 5', 'Army 80 selected at (86,8).',
                'Army 80 at (85,8), movement 0.', 'Turn 1, side 1, 101 gold.',
                'Nick the Fierce offers to join you at Trogaar.', '66  Trogaar', 'Side 1 is ready for orders.'))
    print('Erythea catalog, opening hero, capital production, army movement and second local side passed.')
    campaign=([str(index),'computer 1','sides','start','begin','accept','done','army 80','move 85 8','end',
                      'begin','accept','build 2','done','army 15','move 41 86','armies','end'] +
                     ['begin','decline','done','end']*5 +
                     ['begin','end','begin','army 15','move 40 86','city 47','end'] +
                     ['begin','end']*75 + ['begin','army 15','end'] + ['begin','end']*2 + ['begin'])
    result=play(args,campaign+['decline','end','begin','end','begin','army 15','end',
                               'begin','decline','end','begin','end','begin','end','begin','army 15','end',
                               'begin','end','begin','end','begin','army 15','end',
                               'begin','end','begin','army 15','end','begin','end','begin','army 15','end'] +
                     ['begin','end']*10 + ['begin','end','armies','quit'])
    check_text(result,['Stone Giants         computer','Sir Accolon offers to join you at Mirea.',
                       'Army 80 at (85,8), movement 0.','Turn 1, computer side 1, 101 gold.',
                       'Computer hero 81 ordered to Ussyrus Stone. Now at (47,110), movement 0.',
                       'Computer city counts: 1 friendly, 7 enemy, 72 neutral. Next: neutral city orders.',
                       'Army 13 captured Wayrith.', 'Army 13 ordered onward to Point Haar.', 'Army 13 at (62,112) with 0 movement after neutral-city orders.',
                       'Trogaar is training unit 9 (2 turns remaining).', 'Wayrith is training unit 0 (2 turns remaining).',
                       '13  unit 22  (62,112)  movement 0','81  unit 28  (47,110)  movement 0',
                       'Turn 1, side 2, 177 gold.', 'Steve the Dwarf offers to join you at Khazraine.',
                       '47  Khazraine','slot 2  unit 9  3 phases (producing)','Side 2 is ready for orders.',
                       'Army 15 selected at (42,86).','Army 15 at (41,86), movement 0.',
                       'Turn 2, side 0, 256 gold.', 'Turn 2, computer side 1, 147 gold.',
                       'ordered to Guresh Ruins. Now at (54,115), movement 4.',
                       '3 friendly, 7 enemy, 70 neutral.', 'Army 13 ordered to Brillia. At (73,100) with 0 movement.',
                       'Trogaar is training unit 9 (1 turn remaining).', 'Wayrith is training unit 0 (1 turn remaining).',
                       'Point Haar is training unit 0 (2 turns remaining).', '82  unit 20  (54,115)',
                       '83  unit 20  (54,115)', 'Turn 2, side 2, 200 gold.', 'Side 2 is ready for orders.',
                       'Army 15 selected at (41,86).','Army 15 at (40,86), movement 18.','47  Khazraine',
                       'Turn 3, computer side 1, 222 gold.', 'continued toward Guresh Ruins. Now at (66,109), movement 6.',
                       'Turn 3, side 2,', 'Side 2 is ready for orders.',
                       'Turn 4, computer side 1, 356 gold.',
                       "ordered to Nereid's Home. Now at (72,114), movement 6.",
                       'Moraj is training unit 4 (2 turns remaining).',
                       'Turn 4, side 2, 246 gold.', 'Side 2 is ready for orders.',
                       'Turn 5, computer side 1, 3670 gold.',
                       "ordered to Nereid's Home. Now at (73,120), movement 6.",
                       'Ihnion is training unit 17 (2 turns remaining).',
                       'Turn 5, side 2, 262 gold.', 'Side 2 is ready for orders.',
                       'Turn 6, computer side 1, 3258 gold.',
                       "ordered to Nereid's Home. Now at (69,123), movement 6.",
                       'Tempora is training unit 0 (2 turns remaining).',
                       'Turn 6, side 2, 278 gold.', 'Side 2 is ready for orders.',
                       'Turn 7, computer side 1, 2906 gold.',
                       'ordered to The Red Tower. Now at (68,125), movement 6.',
                       'Jalhir is training unit 4 (2 turns remaining).',
                       'Turn 7, side 2, 294 gold.', 'Side 2 is ready for orders.',
                       'Turn 8, computer side 1, 4315 gold.', 'continued toward The Red Tower. Now at (66,130), movement 8.',
                       'Army 95 ordered to Jagrin. At (19,144) with 1 movement.',
                       'Ferarth is training unit 7 (2 turns remaining).', 'Turn 8, side 2, 303 gold.',
                       'Side 2 is ready for orders.', 'Turn 9, computer side 1, 4390 gold.',
                       'continued toward The Red Tower. Now at (61,135), movement 4.',
                       'Army 63 was defeated at Firn.', 'Drog is training unit 4 (2 turns remaining).',
                       'Turn 9, side 2, 312 gold.', 'Turn 10, computer side 1, 3412 gold.',
                       'Army 91 captured Firn.', 'Turn 10, side 2, 321 gold.',
                       'Turn 11, computer side 1, 3325 gold.',
                       'ordered to Test of Sorcery. Now at (64,144), movement 0.',
                       'Army 91 ordered to Passmor. At (22,74) with 0 movement.', 'Turn 11, side 2, 323 gold.',
                        'Turn 12, computer side 1, 3479 gold.',
                       'continued toward Test of Sorcery. Now at (72,150), movement 2.',
                       'Ussyrus is training unit 10 (3 turns remaining).', 'Turn 12, side 2, 325 gold.',
                       'Turn 13, computer side 1, 5511 gold.', 'Blackoak is training unit 26 (4 turns remaining).',
                       '81  unit 28  (76,141)  movement 1  strength 6', 'Turn 13, side 2, 327 gold.',
                       'Side 2 is ready for orders.', 'Army 15 selected at (40,86).',
                       "Janus Ebon offers to join you at Doom's Keep for 341 gold.",
                       'Turn 14, computer side 1, 6129 gold.', 'continued toward Ferarth. Now at (76,141)',
                       'Turn 14, side 2, 322 gold.',
                       'Brandegoris offers to join you at Calmirie for 338 gold.',
                       'Turn 15, computer side 1, 5525 gold.',
                       'Army 0 ordered to Skullport. At (5,38) with 0 movement.',
                       'Turn 15, side 2, 317 gold.', 'Turn 16, computer side 1, 5776 gold.',
                       'Computer city counts: 78 friendly, 2 enemy, 0 neutral.',
                       'Turn 16, side 2, 312 gold.', 'Turn 17, computer side 1, 7703 gold.',
                       'Turn 17, side 2, 300 gold.', 'Turn 18, computer side 1, 8177 gold.',
                       'Turn 18, side 2, 288 gold.', 'Turn 19, side 2, 276 gold.',
                       'Turn 20, computer side 1, 9398 gold.', 'Turn 20, side 2, 257 gold.',
                       'Turn 21, computer side 1, 9264 gold.',
                       'Computer hero 81 ordered to Old Port. Now at (101,91), movement 0.',
                       'Turn 21, side 2, 238 gold.', 'Turn 22, computer side 1, 12435 gold.',
                       'Computer city counts: 80 friendly, 0 enemy, 0 neutral.',
                       '2  unit 28  (99,63)  movement 7  strength 6',
                       '19  unit 28  (87,10)  movement 0  strength 6',
                       '97  unit 9  (43,86)  movement 14  strength 6',
                       '126  unit 9  (42,86)  movement 14  strength 6',
                       'Side 1 has won the game.', 'Turn 23, side 1, 14137 gold.',
                       'Side 1 is ready for orders.', 'The game has ended.'])
    assert 'offers to join' not in result.split('Side 1 has won the game.',1)[1]
    # The 2.2.4 original's post-victory roster has 219 deployed units and four in transit.
    winner=result.split('The game has ended.')[-1]
    rows=re.findall(r'(\d+)  unit (\d+)  \((-?\d+),(-?\d+)\)  movement (-?\d+)  strength (-?\d+)',winner)
    roster='\n'.join(' '.join(row) for row in rows).encode('ascii')
    digest=hashlib.sha256(roster).hexdigest()
    assert len(rows)==223, len(rows)
    assert digest=='e52db7200223b92abeae3a115f81d94acc2d524410228d46aab531c7fc5efa68', digest
    assert 'Turn 24,' not in result
    accepted=play(args,campaign+['accept','armies','quit'])
    check_text(accepted,["Janus Ebon offers to join you at Doom's Keep for 341 gold.",
                         'Side 7 is ready for orders.', '43  unit 28  (18,20)', '60  unit 25  (18,20)'])
    print('Erythea reached the Stone Giants victory in round 23 and stayed there after End Turn.')
    sorcery=str(titles.index(b'Isles of Sorcery'))
    result=play(args,[sorcery,'computer 4','start','begin','accept','done','end','quit'])
    check_text(result,['Turn 1, computer side 4, 75 gold.',
                       "Computer hero 21 ordered to Unicorn's Eye. Now at (79,56), movement 1.",
                       'Green College is training unit 6 (1 turn remaining).',
                       'Turn 1, side 5, 136 gold.'])
    print('Isles of Sorcery reached the Summoners after the Druid hero visited both sites.')

    def lesson(name):
        lines=(install/'SCENARIO/TUTORIA'/(name+'.GFX')).read_bytes().splitlines()
        return '\n'.join(line.split(b'|')[1].decode('cp437') for line in lines if line.startswith((b'#C',b'#L')))

    for move,script,ending in [('50 70','TFIGHT','(51,68), movement 7.'),('54 58','TSEARCH','(54,58), movement 1.'),
                               ('56 66','TENDTURN','(56,66), movement 0.')]:
        result=play(args,[str(titles.index(b'Tutorial')),'begin','accept','build 1','done','army 6','move '+move,'quit'])
        pages=[]
        for name in ['TWARLORD','THERO','TPROD','TSELECT','TMOVE',script]:
            pages.append(lesson(name))
        check_text(result,[pages[0],'6. First side: 0 (Knights)','434 gold',pages[1],pages[2],
                          'slot 1  unit 2  1 phase (producing)',pages[3],pages[4],pages[5],ending])
    print('Tutorial catalog, six opening pages per route and all three army destinations passed.')
    for choice in ('occupy','pillage','sack','raze'):
        commands=[str(titles.index(b'Tutorial')),'begin','accept','done','army 6','move 50 70','attack 50 69',choice]
        result=play(args,commands+(['build 1','done'] if choice=='occupy' else [])+['armies','quit'])
        outcomes=[lesson('TFRESULT'),'Captured Zekond.']
        if choice=='occupy': outcomes.extend([lesson('TPROD2'),'Zekond','Side 0 is ready for orders.'])
        else: outcomes.append('Conquest order processed.')
        outcomes.append('6  unit 28  (50,69)  movement 5')
        check_text(result,outcomes)
    print('Tutorial combat and all four Zekond conquest decisions passed.')


if __name__ == '__main__': main()

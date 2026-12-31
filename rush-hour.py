#!/usr/bin/env python3
"""Double Dash Rush Hour: more karts in Mario Kart: Double Dash!!, and bots for online rooms.

  rush-hour.py solo GAME                    build the mod from your own copy of the game, then play (alone or split screen)
  rush-hour.py online DDD_FOLDER GAME       add the mod to your Double Dash Deluxe folder (the original boot.dol is kept); every player does it
  rush-hour.py online DDD_FOLDER --undo     put the original boot.dol back
  rush-hour.py server [--port P]            build and run a Double Dash Deluxe server with bots
  rush-hour.py test GAME                    build, race by itself in a Dolphin of its own, and check that every kart drives

GAME is a European disc (GM4P01): an .iso, or a folder extracted with Dolphin. It is only read, never changed.
"""
import argparse, hashlib, os, re, shutil, struct, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
BUILD = HERE + '/game/build'
DISC = BUILD + '/disc'            # the game, as extracted
SOLO = BUILD + '/solo'            # the same with the mod
GAME_SHA1 = 'f3bf225dd81cd9eb094fa9f8415f95f6bbcb9d10'      # main.dol, European version
DDD_SHA1 = 'd893cee6d4a1ed756bb9b90d50ea4b9ddf747f25'       # boot.dol, 1.0-beta.95
DDD_URL, DDD_COMMIT = 'https://github.com/doubledashdeluxe/ddd', 'a0ef62d423b5a3ebf4ed10d65e1f45b1ef595878'

sha1 = lambda path: hashlib.sha1(open(path, 'rb').read()).hexdigest()


def run(*command, hint='', **options):
    try:
        failed = subprocess.run(command, **options).returncode
    except FileNotFoundError:
        failed = True
    if failed:
        sys.exit('Stopped: ' + ' '.join(map(str, command[:3])) + ' failed. ' + hint)


def extract(iso, out):
    """Writes sys/ and files/ from a plain disc image, like Dolphin's "Extract Entire Disc"."""
    with open(iso, 'rb') as f:
        def read(offset, size):
            f.seek(offset)
            return f.read(size)
        head = read(0, 0x440)
        if head[:6] != b'GM4P01':
            sys.exit(f'{iso}: not a plain European disc image. For .rvz, .ciso or .wbfs, convert it to ISO first '
                     '(Dolphin: right click on the game, Convert File...).')
        dol, fst, fst_size = struct.unpack_from('>III', head, 0x420)
        table = read(fst, fst_size)
        dol_head = read(dol, 0x100)
        dol_size = max(struct.unpack_from('>I', dol_head, 4 * i)[0] + struct.unpack_from('>I', dol_head, 0x90 + 4 * i)[0] for i in range(18))
        loader = read(0x2440, 0x20)
        parts = {'boot.bin': head, 'bi2.bin': read(0x440, 0x2000), 'main.dol': read(dol, dol_size), 'fst.bin': table,
                 'apploader.img': read(0x2440, 0x20 + sum(struct.unpack_from('>II', loader, 0x14)))}
        os.makedirs(out + '/sys')
        for name, data in parts.items():
            open(f'{out}/sys/{name}', 'wb').write(data)
        count = struct.unpack_from('>I', table, 8)[0]
        folders = [(count, out + '/files')]
        for i in range(1, count):
            name, offset, size = struct.unpack_from('>III', table, 12 * i)
            while i >= folders[-1][0]:
                folders.pop()
            start = 12 * count + (name & 0xffffff)
            path = folders[-1][1] + '/' + os.path.basename(table[start:table.index(b'\0', start)].decode('shift-jis'))
            if name >> 24:
                folders.append((size, path))
            else:
                os.makedirs(os.path.dirname(path), exist_ok=True)
                open(path, 'wb').write(read(offset, size))


def copy(source, target):
    """Same files under another folder; hard links where possible, as the game is big. Complete or absent, even when interrupted."""
    def one(a, b):
        try:
            os.link(a, b)
        except OSError:
            shutil.copy(a, b)
    shutil.rmtree(target + '.part', ignore_errors=True)
    shutil.copytree(source, target + '.part', copy_function=one)
    os.rename(target + '.part', target)


def game(path):
    """Makes DISC ready from what the player gave."""
    note = BUILD + '/disc.txt'                               # where DISC comes from
    if path:
        path = os.path.realpath(os.path.expanduser(path))
        if not os.path.exists(path):
            sys.exit(f'{path}: no such file or folder.')
    known = open(note).read() if os.path.exists(note) and os.path.exists(DISC) else None
    if not known and not path:
        sys.exit('Which game? Give your .iso or extracted folder once, it is remembered.')
    if path and path != known:
        for old in (DISC, DISC + '.part', SOLO):
            shutil.rmtree(old, ignore_errors=True)
        os.makedirs(BUILD, exist_ok=True)
        print('Reading the game...')
        if os.path.isdir(path):
            if not os.path.exists(path + '/sys/main.dol'):
                sys.exit(f'{path}: no sys/main.dol in there, this is not an extracted disc.')
            copy(path, DISC)
        else:
            extract(path, DISC + '.part')
            os.rename(DISC + '.part', DISC)
        open(note, 'w').write(path)
    if sha1(DISC + '/sys/main.dol') != GAME_SHA1:
        shutil.rmtree(DISC)
        sys.exit('This is not an untouched European version of the game (GM4P01), the only one supported.')
    if not shutil.which('uv'):
        sys.exit('uv is needed to fetch the compiler: https://docs.astral.sh/uv/')
    os.environ['RUSH_DISC'] = DISC


def build_solo(karts, *flags):
    game_dol = BUILD + '/solo.dol'
    run(sys.executable, HERE + '/game/tools/build_solo.py', game_dol, '--karts', str(karts), *flags)
    if not os.path.exists(SOLO):
        copy(DISC, SOLO)
    for name, data in (('main.dol', open(game_dol, 'rb').read()), ('bi2.bin', bytearray(open(DISC + '/sys/bi2.bin', 'rb').read()))):
        if name == 'bi2.bin':
            struct.pack_into('>I', data, 4, 0x03000000)     # tells the game it has 48 MB, build_solo.py opens the rest
        os.remove(f'{SOLO}/sys/{name}')                     # never write through a hard link
        open(f'{SOLO}/sys/{name}', 'wb').write(data)


def dolphin(*options):
    app = '/Applications/Dolphin.app/Contents/MacOS/Dolphin'
    found = shutil.which(os.environ.get('DOLPHIN') or 'dolphin-emu') or (app if os.path.exists(app) and 'DOLPHIN' not in os.environ else None)
    if not found:
        sys.exit('Dolphin not found. Set the DOLPHIN variable to the path of its program.')
    memory = ['-C', 'Dolphin.Core.RAMOverrideEnable=True', '-C', f'Dolphin.Core.MEM1Size={64 << 20}', '-C', f'Dolphin.Core.MEM2Size={64 << 20}']
    speed = ['-C', 'Dolphin.Core.OverclockEnable=True', '-C', 'Dolphin.Core.Overclock=4']      # the original processor gives up past 32 karts
    return subprocess.Popen([found, *options, '-b', *memory, *speed, '-e', SOLO + '/sys/main.dol'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)


def solo(args):
    game(args.game)
    build_solo(args.karts)
    if not args.build_only:
        dolphin()
        print('Have fun! In Grand Prix, the game asks how many karts you want, 8 to 100, just before the cup.')


def online(args):
    folder = os.path.expanduser(args.folder)
    boot, original, ours = folder + '/boot.dol', folder + '/boot.dol.original', folder + '/boot.dol.rush-hour'
    if not os.path.exists(boot):
        sys.exit(f'{folder}: no boot.dol in there, this is not a Double Dash Deluxe folder.')
    current = sha1(boot)
    if current != DDD_SHA1 and not (os.path.exists(ours) and current == open(ours).read()):
        sys.exit('This boot.dol is neither Double Dash Deluxe 1.0-beta.95, the only version supported, nor ours. Nothing was changed.')
    if args.undo:
        if current != DDD_SHA1:
            shutil.copy(original, boot)
        return print('The original boot.dol is in place.')
    if current == DDD_SHA1:
        shutil.copy(boot, original)
    game(args.game)
    run(sys.executable, HERE + '/game/tools/build_online.py', original, BUILD + '/boot.dol')
    open(ours, 'w').write(sha1(BUILD + '/boot.dol'))         # to recognise it next time
    shutil.copy(BUILD + '/boot.dol', boot)
    print("""Done. Start Double Dash Deluxe as usual. It asks how many karts you want: up to 80 offline, 24 online.
Online, EVERY player must do this with the same version of Rush Hour, and the server must be the one of rush-hour.py too.
Past 24 karts, make the emulated processor faster. In Dolphin: Config, Advanced, "Enable Emulated CPU Clock Override", 300 %.
Or for this game only: File, Open User Folder, then a file named GameSettings/0001000844444443.ini with these three lines:
[Core]
OverclockEnable = True
Overclock = 3""")


def server(args):
    source, data = HERE + '/server/build/ddd', HERE + '/server/run'
    if not os.path.exists(source + '/server/src/bots.rs'):
        shutil.rmtree(source, ignore_errors=True)
        run('git', 'clone', '-q', DDD_URL, source)
        run('git', '-C', source, 'checkout', '-q', DDD_COMMIT)
        run('git', '-C', source, 'apply', HERE + '/server/bots.patch')
    run('cargo', 'build', '--release', '--bin', 'ddd-server', cwd=source + '/server', hint='An up-to-date Rust is needed: https://rustup.rs, then rustup update.')
    os.makedirs(data + '/run/bots', exist_ok=True)
    if not os.path.exists(data + '/run/ddd-server.conf'):
        shutil.copy(HERE + '/server/ddd-server.conf', data + '/run/ddd-server.conf')
    if not args.build_only:
        os.environ['DDD_PORT'] = str(args.port)
        run(source + '/target/release/ddd-server', cwd=data)


def test(args):
    """Races by itself: a Dolphin of its own, driven through a pipe, whose log tells how every kart is doing."""
    game(args.game)
    build_solo(args.karts)
    user = BUILD + '/test'
    shutil.rmtree(user, ignore_errors=True)
    os.makedirs(user + '/Config')
    os.makedirs(user + '/Pipes')
    os.mkfifo(user + '/Pipes/p1')
    ini = {'Dolphin': '[Core]\nEmulationSpeed = 0\nSIDevice0 = 6\nGFXBackend = Null\n[Analytics]\nEnabled = False\nPermissionAsked = True\n'
                      '[Interface]\nConfirmStop = False\nUsePanicHandlers = False\n[Input]\nBackgroundInput = True\n[DSP]\nMuted = True\n',
           'GCPadNew': '[GCPad1]\nDevice = Pipe/0/p1\nButtons/A = `Button A`\nButtons/Start = `Button START`\n',
           'Logger': '[Options]\nWriteToFile = True\nVerbosity = 4\n[Logs]\nOSREPORT = True\nOSREPORT_HLE = True\nMASTER = True\nMEMMAP = True\n'}
    for name, text in ini.items():
        open(f'{user}/Config/{name}.ini', 'w').write(text)
    emulator = dolphin('-u', user)
    log, state, good = user + '/Logs/dolphin.log', None, False
    try:
        pipe, start, presses = None, time.time(), 0
        while time.time() - start < 120 and emulator.poll() is None and not good:
            if pipe is None:
                try:
                    pipe = os.open(user + '/Pipes/p1', os.O_WRONLY | os.O_NONBLOCK)
                except OSError:
                    time.sleep(.2)
                continue
            text = open(log, errors='replace').read() if os.path.exists(log) else ''
            if re.search('Unable to resolve|invalid|Invalid|Unknown instruction', text):
                sys.exit(f'FAILED: invalid memory access, see {log}')
            state = (re.findall(r'image (?!1 )\d+ karts (\d+) .*?bougent (\d+)/(\d+)', text) or [None])[-1]     # image 1 compares with nothing
            good = bool(state) and state[0] == str(args.karts) and state[1] == state[2]
            if not state:                                   # still in the menus
                button = 'START' if presses < 6 else 'A'
                presses += 1
                try:
                    for action in ('PRESS ', 'RELEASE '):
                        os.write(pipe, f'{action}{button}\n'.encode())
                        time.sleep(.1)
                except BrokenPipeError:                     # Dolphin closes and reopens it while it starts
                    os.close(pipe)
                    pipe = None
            else:
                time.sleep(.5)
    finally:
        emulator.kill()
    if not good:
        sys.exit(f'FAILED: last state {state}, see {log}')
    print(f'OK: {state[0]} karts in the race, the {state[2]} added ones all drive.')


def karts(text):
    if not text.isdigit() or not 8 <= int(text) <= 100:
        raise argparse.ArgumentTypeError('between 8 and 100 karts')
    return int(text)


parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
commands = parser.add_subparsers(dest='command', required=True, metavar='solo | online | server | test')
GAME = dict(nargs='?', help='your .iso or extracted folder; remembered after the first time')
p = commands.add_parser('solo', help='build and play')
p.add_argument('game', **GAME)
p.add_argument('--karts', type=karts, default=8, help='the number shown first when the game asks, 8 to 100 (8)')
p.add_argument('--build-only', action='store_true', help='do not start the game')
p.set_defaults(action=solo)
p = commands.add_parser('test', help='check that it works')
p.add_argument('game', **GAME)
p.add_argument('--karts', type=karts, default=24, help='8 to 100 (24)')
p.set_defaults(action=test)
p = commands.add_parser('online', help='add the mod to Double Dash Deluxe')
p.add_argument('folder', help='the folder that holds the boot.dol of Double Dash Deluxe')
p.add_argument('game', **GAME)
p.add_argument('--undo', action='store_true', help='put the original boot.dol back')
p.set_defaults(action=online)
p = commands.add_parser('server', help='run a server with bots')
p.add_argument('--port', type=int, default=3549, help='UDP port (3549)')
p.add_argument('--build-only', action='store_true', help='do not start it')
p.set_defaults(action=server)
if __name__ == '__main__':
    args = parser.parse_args()
    try:
        args.action(args)
    except KeyboardInterrupt:
        sys.exit('\nStopped.')

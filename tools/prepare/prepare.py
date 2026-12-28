"""The start screen's setup: the player's .nup (or a folder with exefs/ and romfs/) to a game in the install folder,
by MTF Recomp's installer steps (installer/), with the event lines the shared launcher_setup.cpp reads.

The start screen (runtime/ui/launcher/launcher.cpp) runs it with the package's Python and reads its stdout, one event
a line (MKW Together's and Orbitals Together's prepare.py protocol, sinedgiveaways/bibliotheque-commune
launcher/launcher_setup.cpp):

    step <name>              a step starts: check, exefs, romfs, generate, compile, shaders, warm, cleanup
    skip <name>              a step that does not run (done by an earlier setup)
    progress <done> <total>  of the step under way
    error <code> <message>   why it failed: the installer's message id's first part (check, extract, lift, capture,
                             build, shaders, tool...) and its English text
    done                     the game is set up

The installer's own steps map to those names: check -> check, extract -> exefs then romfs, lift, capture and lift-nro
-> generate, build -> compile, shaders -> shaders, dlss -> warm, finish -> cleanup (fonts, optional, has none). Its
log goes to <game>/logs/setup-<date>-<time>.log, beside the game's.

The package (tools/make_release.py): <exe dir>/setup/ holds python/, llvm/, bin/ (ninja, xlate/), deps/ (headers,
import libraries, the runtime) and src/ (recomp/, runtime/, profiles/, tools/, installer/, CMakeLists.txt, VERSION).

The start screen also passes, in the environment: MTF_SETUP_LANG (its menu language, en or fr: the error lines'
language, installer/text/<lang>.json over the English catalog) and MTF_SETUP_DLSS=1 (download NVIDIA DLSS: the
player ticked its box, which accepts NVIDIA's license).

Usage: python -I setup/src/tools/prepare/prepare.py --game DIR --runtime EXE_DIR --port VERSION
                                                    [--source NUP_OR_FOLDER] [--romfs copy|link]

RecompLauncher's setup step (recomplauncher.json, written by tools/make_release.py) adds --recomplauncher and, when the
player ticked NVIDIA's license, --accept-nvidia-license (the DLSS download). Its lines are then RecompLauncher's
(recomplauncher.com/sdk-files/guide.md, "prepare"): "progress <0..1> <text>"; "wrong-input game <reason>" when the copy
the player picked is not one this setup reads; "progress 1 Already built" when nothing had to be done; the reason of a
failure last. --game is {data} (RECOMPLAUNCHER_DATA), --runtime {install}; recomplauncher-ready in the game folder is
removed when its setup starts and written when it ends well (the manifest's "done" lists it).
"""

import argparse
import os
import sys
import time
from pathlib import Path

SRC = Path(__file__).resolve().parents[2]   # setup/src, or a source checkout's root
sys.path.insert(0, str(SRC))   # -I leaves the script's folder out of the path

from installer import state as statefile  # noqa: E402
from installer.events import Reporter, load_catalog, render  # noqa: E402
from installer.layout import IS_WIN, Layout  # noqa: E402
from installer.runner import Context, run_steps  # noqa: E402
from installer.steps import all_steps  # noqa: E402

# installer step -> the launcher's step (launcher_setup.cpp kSteps)
MAP = {'check': 'check', 'extract': 'exefs', 'fonts': None, 'lift': 'generate', 'capture': 'generate',
       'lift-nro': 'generate', 'shaders': 'shaders', 'build': 'compile', 'dlss': 'warm', 'finish': 'cleanup'}
OURS = ['check', 'exefs', 'romfs', 'generate', 'compile', 'shaders', 'warm', 'cleanup']
READY = 'recomplauncher-ready'   # in the game folder: the last setup ended well (recomplauncher.json "done")


class LauncherReporter(Reporter):
    """The installer's events to the launcher's lines on stdout; the log file gets them all, in English."""

    def __init__(self, out, log_path, lang="en"):
        super().__init__(out=out, log_path=log_path)
        self.current = None
        self.failed = False
        # the error line in the start screen's language (MTF_SETUP_LANG, set by the launcher from its menu language):
        # installer/text/fr.json over the English catalog; the log stays in English
        self.player = dict(self.catalog)
        fr = SRC / 'installer' / 'text' / f'{lang}.json'
        if lang != 'en' and fr.is_file():
            self.player.update(load_catalog(fr))

    def line(self, text):
        with self.lock:
            self.out.write(text.replace('\n', ' ') + '\n')
            self.out.flush()

    def emit(self, type, **fields):
        event = {'type': type, 't': round(self.elapsed(), 2), **fields}
        if type == 'plan':
            run = set(fields.get('run') or [])
            for ours in OURS:
                theirs = [k for k, v in MAP.items() if v == ours] or ['extract']   # romfs comes with extract
                if not run.intersection(theirs):
                    self.line(f'skip {ours}')
        elif type == 'step':
            ours = MAP.get(fields.get('step', ''))
            if fields.get('state') == 'started' and ours and ours != self.current:
                self.current = ours
                self.line(f'step {ours}')
            elif fields.get('state') == 'done' and fields.get('step') == 'extract':
                self.current = 'romfs'   # extract writes both: its end is the RomFS's
                self.line('step romfs')
        elif type == 'progress' and fields.get('total'):
            self.line(f'progress {int(fields.get("done", 0))} {int(fields["total"])}')
        elif type == 'error':
            self.failed = True
            code = fields.get('id', 'failed').split('.')[0] or 'failed'
            self.line(f'error {code} {render(self.player, fields.get("id", ""), fields.get("params"))}')
        elif type == 'end' and fields.get('result') == 'ok' and not self.failed:
            self.line('done')
        self.log(self.describe(event))
        return event


class RecompLauncherReporter(Reporter):
    """The installer's events to RecompLauncher's lines on stdout (UTF-8); the log file gets them all, in English."""

    # the errors about the copy the player picked: RecompLauncher sends the player back to that row with the reason
    WRONG_INPUT = ('check.inputs_needed', 'check.game_missing', 'check.content_bad')

    def __init__(self, out, log_path):
        super().__init__(out=out, log_path=log_path)
        self.steps, self.index, self.ran, self.failed = [], 0, set(), False

    def line(self, text):
        with self.lock:
            self.out.write(text.replace('\n', ' ') + '\n')
            self.out.flush()

    def fraction(self, done=0.0):
        return min(1.0, (self.index + done) / max(1, len(self.steps)))

    def emit(self, type, **fields):
        event = {'type': type, 't': round(self.elapsed(), 2), **fields}
        step = fields.get('step', '')
        if type == 'plan':
            self.steps = [s for s in (fields.get('run') or [])]
            self.ran = {s.id for s in all_steps() if s.id in self.steps and not s.always}   # not check, finish
        elif type == 'step' and fields.get('state') == 'started' and step in self.steps:
            self.index = self.steps.index(step)
            self.line(f'progress {self.fraction():.4f} {render(self.catalog, "step." + step)}')
        elif type == 'progress' and step in self.steps:
            self.index = self.steps.index(step)
            total = fields.get('total')
            done = min(1.0, max(0.0, float(fields.get('done', 0)) / float(total))) if total else 0.0
            self.line(f'progress {self.fraction(done):.4f} {render(self.catalog, f"phase.{step}.{fields.get("phase", "")}")}')
        elif type == 'error':
            self.failed = True
            id = fields.get('id', '')
            text = render(self.catalog, id, fields.get('params'))
            params = fields.get('params') or {}
            # a .nup the audit refuses (another game or version, damaged): its reason is the tool's last lines
            if id == 'tool.failed' and params.get('tool') == 'nup_audit':
                tail = [ln.strip() for ln in str(params.get('tail', '')).splitlines() if ln.strip()]
                self.line(text)   # the whole message, for the setup's log
                self.line(f'wrong-input game {tail[-1] if tail else text}')
            elif id in self.WRONG_INPUT:
                self.line(f'wrong-input game {text}')
            else:
                self.line(text)
        elif type == 'end' and fields.get('result') == 'ok' and not self.failed:
            self.line('progress 1 Already built' if not self.ran else 'progress 1 Ready to play')
        self.log(self.describe(event))
        return event


def layout_for(src: Path, game: Path) -> Layout:
    setup = src.parent
    exe = '.exe' if IS_WIN else ''
    release = (src / 'VERSION').read_text(encoding='utf-8').strip() if (src / 'VERSION').is_file() else 'unknown'
    return Layout(root=src, dev=False, release=release, python=Path(sys.executable), llvm=setup / 'llvm', cmake=None,
                  ninja=setup / 'bin' / f'ninja{exe}', deps=setup / 'deps',
                  xlate=setup / 'bin' / 'xlate' / f'dmsh_xlate{exe}', temp=game / 'temp')


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog='prepare.py')
    ap.add_argument('--game', type=Path, help='the install folder (with --recomplauncher: RECOMPLAUNCHER_DATA)')
    ap.add_argument('--runtime', type=Path, help="the program's folder (with --recomplauncher: the release's, above "
                                                 'setup/)')
    ap.add_argument('--port', default='', help="the program's version (not checked here)")
    ap.add_argument('--source', type=Path, help='the .nup, or a folder with exefs/ and romfs/; else the last copy')
    ap.add_argument('--romfs', choices=('copy', 'link'), help='how the RomFS is kept (always extracted here)')
    ap.add_argument('--recomplauncher', action='store_true', help="RecompLauncher's setup step: its progress lines")
    ap.add_argument('--accept-nvidia-license', action='store_true',
                    help="with --recomplauncher: the player ticked NVIDIA's DLSS license, download nvngx_dlss.dll")
    args = ap.parse_args(argv)
    if hasattr(sys.stdout, 'reconfigure'):
        sys.stdout.reconfigure(encoding='utf-8', line_buffering=True)
    if args.recomplauncher:
        data = os.environ.get('RECOMPLAUNCHER_DATA')
        args.game = args.game or (Path(data) if data else None)
        args.runtime = args.runtime or SRC.parents[1]   # <install>/setup/src: the release's top
    if not args.game or not args.runtime:
        ap.error('--game and --runtime are needed (or --recomplauncher, with RECOMPLAUNCHER_DATA)')
    game = args.game.resolve()
    game.mkdir(parents=True, exist_ok=True)
    source = args.source.resolve() if args.source else None
    layout = layout_for(SRC, game)
    log = game / 'logs' / time.strftime('setup-%Y%m%d-%H%M%S.log')
    if args.recomplauncher:
        rep = RecompLauncherReporter(sys.stdout, log)
        dlss = args.accept_nvidia_license
    else:
        rep = LauncherReporter(sys.stdout, log, os.environ.get('MTF_SETUP_LANG', 'en'))
        # NVIDIA DLSS: the start screen's box (MTF_SETUP_DLSS=1, the player accepted NVIDIA's license)
        dlss = os.environ.get('MTF_SETUP_DLSS') == '1'
    ready = game / READY
    options = argparse.Namespace(
        nup=source if source and source.is_file() else None,
        content=source if source and source.is_dir() else None,
        firmware=None, keys=None, dest=game, root=SRC, temp=None, runtime=args.runtime.resolve(),
        jobs=max(1, (os.cpu_count() or 2) - 1), dlss=dlss, dlss_file=None,
        shaders_from=None,
        only=[], force=[], keep_work=False, lang=None,
    )
    if args.recomplauncher:
        ready.unlink(missing_ok=True)   # a setup cut short never looks finished to RecompLauncher
    t0 = time.monotonic()
    try:
        state = statefile.load(game)
    except statefile.StateError as e:
        rep.error(e.id, {'path': str(e.path)})
        rep.close()
        return 1
    ctx = Context(layout, game, layout.temp, rep, options, state=state, forced=[], only=[])
    steps = all_steps()
    rep.emit('start', release=layout.release, mode=ctx.mode, dev=False, dest=str(game), log=str(log),
             steps=[s.id for s in steps])
    result = run_steps(steps, ctx)
    if result == 'ok' and args.recomplauncher:
        ready.write_text(f'{layout.release}\n', encoding='utf-8')
    rep.emit('end', result=result, seconds=round(time.monotonic() - t0, 1))
    rep.close()
    return 0 if result == 'ok' else 1


if __name__ == '__main__':
    sys.exit(main())

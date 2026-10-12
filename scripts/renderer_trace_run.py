"""Drive one trace.ren capture in an isolated Blood II test install and restore it afterwards.

usage: renderer_trace_run.py GAMEDIR TARGET OUT.jsonl [--world W] [--level N] [--seconds S] [--commands FILE]
                             [--width W --height H] [--windowed] [--max-fps N] [--snapshot-every N]
                             [--rez EXTRA.REZ] [--engine-arg ARG]

GAMEDIR  test copy of the game (never the user's play install); TARGET the real renderer (d3d.ren, d_ren.ren, ...).
The script copies build/renderer_trace/trace.ren into GAMEDIR, writes trace_ren.ini and the command file, sets
"RenderDLL" "trace.ren" (+ optional resolution) in autoexec.cfg, optionally makes dgVoodoo render windowed
(AppControlledScreenMode = false), launches CLIENT.EXE detached with the stock rez files, waits for the command
script to quit the game (or kills only that CLIENT after --seconds), then restores every file it changed.
Game binaries are never modified. OURS diagnostic tool.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_COMMANDS = os.path.join(ROOT, 'tools', 'renderer_trace', 'commands', 'world_smoke.txt')


def set_cfg(text, key, value):
    pat = re.compile(r'^"%s" "[^"]*"' % re.escape(key), re.M | re.I)
    line = '"%s" "%s"' % (key, value)
    return pat.sub(line, text) if pat.search(text) else text.rstrip('\r\n') + '\r\n' + line + '\r\n'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('gamedir'); ap.add_argument('target'); ap.add_argument('out')
    ap.add_argument('--world', default='worlds\\04_steamtunnels')
    ap.add_argument('--level', type=int, default=3)
    ap.add_argument('--seconds', type=float, default=90)
    ap.add_argument('--commands')
    ap.add_argument('--width', type=int); ap.add_argument('--height', type=int)
    ap.add_argument('--windowed', action='store_true', help='dgVoodoo AppControlledScreenMode = false for the run')
    ap.add_argument('--snapshot-every', type=int, default=600)
    ap.add_argument('--max-fps', type=int, default=60,
                    help='trace.ren frame cap (default 60; LT1 runs the simulation fast above 100 fps); 0 = none')
    ap.add_argument('--engine-arg', action='append', default=[], help='extra CLIENT.EXE argument (repeatable)')
    ap.add_argument('--rez', action='append', default=[], help='extra -rez archive (e.g. custom\WidescreenPatch.REZ)')
    a = ap.parse_args()
    g = os.path.abspath(a.gamedir)
    if 'blood2_test' in g.lower():
        raise SystemExit('refusing to run in the user play install; use the blood2_check copy')
    touched = {}

    def backup(name):
        p = os.path.join(g, name)
        if os.path.exists(p) and p not in touched:
            touched[p] = open(p, 'rb').read()
        elif p not in touched:
            touched[p] = None
        return p

    try:
        shutil.copy2(os.path.join(ROOT, 'build', 'renderer_trace', 'trace.ren'), backup('trace.ren'))
        out_name = 'trace_capture.jsonl'
        ini = ('[trace]\r\ntarget=%s\r\noutput=%s\r\nlevel=%d\r\nscene_every=1\r\nsnapshot_every=%d\r\n'
               'max_objects=4096\r\nmax_records=3000000\r\nbackground=1\r\ncommands=trace_ren_cmd.txt\r\n'
               'max_fps=%d\r\n' % (a.target, out_name, a.level, a.snapshot_every, a.max_fps))
        open(backup('trace_ren.ini'), 'wb').write(ini.encode())
        cmds = open(a.commands or DEFAULT_COMMANDS).read()
        open(backup('trace_ren_cmd.txt'), 'wb').write(cmds.replace('\n', '\r\n').encode())
        backup('trace_ren_cmd.txt.done')
        cap = backup(out_name)
        if os.path.exists(cap):
            os.remove(cap)
        cfgp = backup('autoexec.cfg')
        cfg = open(cfgp, 'rb').read().decode('latin-1')
        cfg = set_cfg(cfg, 'RenderDLL', 'trace.ren')
        if a.width:
            cfg = set_cfg(cfg, 'screenwidth', str(a.width))
            cfg = set_cfg(cfg, 'screenheight', str(a.height))
        open(cfgp, 'wb').write(cfg.encode('latin-1'))
        if a.windowed:
            vp = backup('dgVoodoo.conf')
            v = open(vp, 'rb').read().decode('latin-1')
            v = re.sub(r'(AppControlledScreenMode\s*=\s*)true', r'\1false', v)
            open(vp, 'wb').write(v.encode('latin-1'))
        # Stock rez set and the settings the launcher passes (the D renderer project's working launch, minus its
        # custom widescreen rez so the comparison stays vanilla).
        args = ['CLIENT.EXE', '-windowtitle', 'Blood2: The Chosen', '-rez', 'BLOOD2.REZ', '-rez', 'SOUND.REZ',
                '-rez', 'BLOOD2P.REZ', '-rez', 'BLOOD2P2.REZ', '+multiplayer', '0', '++RenderDll', 'trace.ren',
                '++CardDesc', 'display', '++Renderer', 'dgVoodoo DX API Layer', '++screendepth', '16',
                '+enableretaillevels', '1']
        for r in a.rez:
            args[1:1] = ['-rez', r]
        if a.width:
            args += ['++screenwidth', str(a.width), '++screenheight', str(a.height)]
        if os.path.basename(a.target).lower() == 'd_ren.ren':
            # d_ren's own cap, and keep the engine vanilla: no in-memory game-speed / GetTickCount patches
            args += ['+d_MaxFPS', str(a.max_fps), '+d_GameSpeedFix', '0', '+d_MouseFix', '0']
        args += a.engine_arg
        if a.world:
            args += ['+runworld', a.world]
        flags = getattr(subprocess, 'DETACHED_PROCESS', 0x8) | getattr(subprocess, 'CREATE_NEW_PROCESS_GROUP', 0x200)
        p = subprocess.Popen([os.path.join(g, 'CLIENT.EXE')] + args[1:], cwd=g, creationflags=flags)
        t0 = time.time()
        while p.poll() is None and time.time() - t0 < a.seconds:
            time.sleep(1)
        status = 'exited %s' % p.returncode if p.poll() is not None else 'killed after %ds' % a.seconds
        if p.poll() is None:
            p.kill()
            p.wait(30)
        time.sleep(2)
        if os.path.exists(cap):
            shutil.copy2(cap, a.out)
        print('run: %s (%.0f s), capture %s' % (status, time.time() - t0, a.out if os.path.exists(a.out) else 'MISSING'))
    finally:
        for p, data in touched.items():
            try:
                if data is None:
                    if os.path.exists(p):
                        os.remove(p)
                else:
                    open(p, 'wb').write(data)
            except OSError as e:
                print('WARNING: could not restore %s: %s' % (p, e))
        print('restored %d files' % len(touched))


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Play the same keys in the original game and in the native one, and compare them.

    compare.py [OPTIONS] [quick | all | STYLE | people | events]
    compare.py [OPTIONS] --keys TEXT [--show FILE.png]

Every screen, the random numbers and the saved games must be the same. The games and the keys are
those of tools/replay.py in wiz6-decomp, which has to be next to this repository (or at WIZ6_DECOMP);
see there for TEXT. It needs dosbox-x and your own copy of the game (GAME).

    --exe FILE     the native game (build/wiz6-replay)
    -n N           games of each style       -k N     keys in each game
    -j N           games at a time           --only TEXT   only games whose name starts like that
    --alone        only look for crashes and messages, for a game without the bugs (wiz6-replay-fixed)
    --again        don't use the stored results of the original

What the original did is stored in build/compare as checksums. Runs that differ stay in
build/compare/differ: they hold pictures of the game and may not be published.
"""
import os
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DECOMP = os.environ.get("WIZ6_DECOMP", os.path.join(os.path.dirname(ROOT), "wiz6-decomp"))
sys.path.append(os.path.join(DECOMP, "tools"))
import argparse  # noqa: E402
import hashlib  # noqa: E402
import json  # noqa: E402
import re  # noqa: E402
import shutil  # noqa: E402
import struct  # noqa: E402
import subprocess  # noqa: E402
import tempfile  # noqa: E402
import time  # noqa: E402
from concurrent.futures import ThreadPoolExecutor  # noqa: E402
import replay  # noqa: E402

WORK = os.path.join(ROOT, "build", "compare")


def md5(data):
    return hashlib.md5(data).hexdigest()


class Native:
    """One game of the native program, like replay.Run."""

    def __init__(self, exe, events, files={}, mouse=False, timeout=60):
        self.dir = tempfile.mkdtemp(prefix="wiz6n-", dir="/dev/shm" if os.path.isdir("/dev/shm") else None)
        with open(os.path.join(replay.GAME, "SCENARIO.HDR"), "rb") as f:
            hdr = bytearray(f.read())
        hdr[0x19c:0x19e] = bytes([mouse, 0])
        keys = struct.pack("<HH", mouse, 2) + b"".join(struct.pack("<BBHH", *e) for e in events)
        for f, b in {"SCENARIO.HDR": hdr, "KEYS.BIN": keys + bytes(6), **files}.items():
            with open(os.path.join(self.dir, f), "wb") as out:
                out.write(b)
        r = subprocess.run(["timeout", "-k", "1", str(timeout), exe, replay.GAME, self.dir],
                           stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
        self.rc, self.text = r.returncode, r.stderr.decode(errors="replace")
        self.log = []
        log = self.read("FEED.LOG")
        for i in range(0, len(log), 16):
            rec = log[i + 1:i + 16]
            self.log.append(("K", rec[:3], struct.unpack_from("<4H", rec, 3)) if log[i] == 0x4b
                            else (chr(log[i]), rec.split(b"\0")[0].decode("latin1")))
        self.keys = [e for e in self.log if e[0] == "K"]

    def path(self, f):
        return os.path.join(self.dir, f)

    def read(self, f):
        return open(self.path(f), "rb").read() if os.path.exists(self.path(f)) else b""

    def screens(self):
        with open(self.path("FEED.RAW"), "rb") as f:
            for _ in self.keys:
                yield f.read(32000)

    def close(self):
        shutil.rmtree(self.dir, ignore_errors=True)


def facts(run):
    """What has to be the same, as JSON."""
    files = {}
    for where in (replay.GAME, run.dir):
        for f in os.listdir(where):
            if f.endswith((".DBS", ".HDR")):
                with open(os.path.join(where, f), "rb") as g:
                    files[f] = md5(g.read())
    return dict(rc=run.rc, files=files, keys=[[k[1][0], k[1][1], *k[2]] for k in run.keys],
                screens=[md5(s) for s in run.screens()])


def original(events, kw, again):
    name = md5(repr((events, sorted((k, v) for k, v in kw.items()))).encode())
    path = os.path.join(WORK, "original", name + ".json")
    if os.path.exists(path) and not again:
        with open(path) as f:
            return json.load(f)
    run = replay.Run(None, events, **kw)
    try:
        out = facts(run)
    finally:
        run.close()
    with open(path + ".new", "w") as f:
        json.dump(out, f)
    os.replace(path + ".new", path)
    return out


def difference(a, b, text, events):
    """Where two games part, or None."""
    shots = [e for e in events if e[0] != 3]
    # The original leaves traces of the pointer when it was at the right edge.
    edge = next((n for n, e in enumerate(shots) if e[0] == 4 and e[2] >= 608), len(shots))
    if "asks for a disk" in text:       # there are no disks here: compare what came before
        n = len(b["keys"])
        a, b = dict(a, keys=a["keys"][:n], rc=0), dict(b, rc=0, files=a["files"])
    for n, (x, y) in enumerate(zip(a["keys"], b["keys"])):
        if x != y:
            screen = " (the screen before, too)" if n and a["screens"][n - 1] != b["screens"][n - 1] else ""
            return f"key {n}: {x}, but {y}{screen}"
        if a["screens"][n] != b["screens"][n] and n <= edge:
            return f"the screen before key {n}"
    if a["rc"] != b["rc"] or len(a["keys"]) != len(b["keys"]):
        return f"{len(a['keys'])} keys, result {a['rc']}, but {len(b['keys'])} keys, result {b['rc']}"
    files = [f for f in a["files"] if a["files"][f] != b["files"].get(f)]
    return "the files " + ", ".join(files) if files else None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", nargs="?", default="quick",
                    choices=["quick", "all", "people", "events"] + list(replay.STYLES))
    ap.add_argument("--exe", default=os.path.join(ROOT, "build", "wiz6-replay"))
    ap.add_argument("--keys")
    ap.add_argument("--show")
    ap.add_argument("--only", default="")
    ap.add_argument("--again", action="store_true")
    ap.add_argument("--alone", action="store_true")
    ap.add_argument("-n", type=int)
    ap.add_argument("-k", type=int)
    ap.add_argument("-j", type=int, default=max(2, (os.cpu_count() or 4) * 2 // 3))
    args = ap.parse_args()
    args.card = "ega"
    os.makedirs(os.path.join(WORK, "original"), exist_ok=True)
    if args.keys:
        games = [("keys", "ega", args.keys, dict(mouse="{click" in args.keys))]
    else:
        games = {g[0]: g for g in replay.plan(args.what, args, replay.Scenes())}.values()
    games = [g for g in games if g[0].startswith(args.only)]
    replay.assemble()
    began, bad, keys = time.time(), 0, 0

    def both(game):
        name, _, text, kw = game
        events = replay.parse(text)
        b = Native(args.exe, events, **kw)
        try:
            if args.show:
                replay.draw(b, args.show)
            why = (f"result {b.rc}" if b.rc else None) if args.alone else difference(original(events, kw, args.again), facts(b), b.text, events)
            if b.text and "asks for a disk" not in b.text:
                why = (why or "a message") + "\n    " + "\n    ".join(b.text.splitlines()[:12])
            if why:
                keep = os.path.join(WORK, "differ", re.sub(r"\W+", "-", name))
                shutil.rmtree(keep, ignore_errors=True)
                shutil.copytree(b.dir, keep)
                why = f"{name}: {why}"
            return why, len(b.keys)
        finally:
            b.close()

    with ThreadPoolExecutor(args.j) as pool:
        for problem, n in pool.map(both, games):
            keys += n
            if problem:
                bad += 1
                print(problem, flush=True)
    print(f"== compare: {len(games) - bad} of {len(games)} games the same, {keys} keys, "
          f"{time.time() - began:.0f} s")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()

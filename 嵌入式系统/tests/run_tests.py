"""Build and run the host tests against both PWM profiles. No board required."""
import argparse
import csv
import math
from pathlib import Path
import os
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
FW = HERE.parent / "final_project"
BASELINE = [
    "mode=0 feeds=54 target=54 elapsed=45426 station_hash=9604445A",
    "mode=1 feeds=20 target=20 elapsed=38621 station_hash=3156BCB0",
    "mode=2 feeds=9 target=9 elapsed=7724 station_hash=6BB02B2A",
    "mode=3 feeds=3 target=3 elapsed=2293 station_hash=93B25200",
]


def checked(cmd):
    proc = subprocess.run(cmd, stdout=subprocess.PIPE, text=True, timeout=120)
    if proc.returncode:
        raise RuntimeError(f"{cmd[0]} exited with {proc.returncode}: {proc.stdout.strip()}")
    return proc.stdout.strip()


def verify(cc, smooth, temp):
    flags = ["-std=c99", "-O1", "-I", str(FW), "-DPART_TM4C123GH6PM",
             "-DTARGET_IS_BLIZZARD_RB1", f"-DCAROUSEL_SMOOTH_DECEL={smooth}"]
    data = temp / f"rotation{smooth}.csv"
    result = {}
    for name in ("turntable", "harness", "continuity"):
        exe = temp / (name + str(smooth) + (".exe" if os.name == "nt" else ""))
        checked([*cc, *flags, str(HERE / (name + ".c")), "-o", str(exe), "-lm"])
        if name == "turntable":
            print(checked([str(exe), str(data)]))
        elif name == "harness":
            for n in range(11):
                msg = checked([str(exe), str(n)])
                if "PASS" not in msg or "FAIL" in msg:
                    raise AssertionError(f"scenario {n}: {msg}")
                result[n] = msg
            print("11 button/pause/stop/termination cases passed")
        else:
            modes = checked([str(exe)]).splitlines()
            if modes != BASELINE:
                raise AssertionError(f"Mode timing or station sequence differs from v3.9: {modes}")
            print("4 modes match the v3.9 station sequence, feed count and simulated time")
    with data.open(encoding="ascii", newline="") as src:
        trace = [(int(r["elapsed_ms"]), int(r["signed_ticks"])) for r in csv.DictReader(src)]
    if [t for t, _ in trace] != list(range(548)):
        raise AssertionError("45-degree drive interval must remain 548 ms")
    return result, [t for _, t in trace]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cc", default="cc", help="C99 compiler, or path to zig or zig.exe")
    ap.add_argument("--csv", type=Path, help="Save both 45-degree command traces")
    args = ap.parse_args()
    cc = [args.cc] + (["cc"] if Path(args.cc).stem.lower() == "zig" else [])
    with tempfile.TemporaryDirectory(prefix="turntable-") as td:
        old_ui, old = verify(cc, 0, Path(td))
        new_ui, new = verify(cc, 1, Path(td))
    if old[:-220] != [4000] * 100 + [2600] * 228:
        raise AssertionError("Expected 100 ms at full drive and 228 ms at 65%")
    if old_ui != new_ui or old[:-220] != new[:-220]:
        raise AssertionError("Button behavior, starting drive or cruise changed")
    # Independent analytic reference, evaluated at the 220 actual time steps.
    ref = [2300 + 300 * math.cos(math.pi * j / 219) for j in range(220)]
    if max(abs(w - r) for w, r in zip(new[-220:], ref)) > .65:
        raise AssertionError("Half-cosine reference mismatch")
    if args.csv:
        with args.csv.open("w", encoding="ascii", newline="") as dst:
            out = csv.writer(dst, lineterminator="\n")
            out.writerow(("elapsed_ms", "linear_ticks", "cosine_ticks", "linear_pct", "cosine_pct"))
            for i, (a, b) in enumerate(zip(old, new)):
                out.writerow((i, a, b, f"{a/40:.3f}", f"{b/40:.3f}"))
    print("PASS: command traces only. Motor speed and position require bench measurements.")


if __name__ == "__main__":
    main()

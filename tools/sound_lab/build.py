#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""OpenVALive sound lab: builds the lab's page, site/index.html, one file that runs without a server.

    python3 tools/sound_lab/build.py              (from the CORE checkout; needs emcc, Emscripten)
    python3 tools/sound_lab/build.py --emu DIR    also copies a built FM-1 emulator (DIR: the fm1 target's build/emu)
                                                  into site/emu/, where the page's "Open the emulator" goes
    ... --emu-kids DIR                            the kids emulator (targets/fm1-kids/build/emu) into site/emu-kids/

What it does, in order (docs/_EN/25-sound-lab-inside.md tells it at length):
  1. va_all.h: core/engines/va/va_built.h with every sound built (the lab plays them all, built or not)
  2. emcc: ova_web.c + the engines + the C API -> ova.wasm (no JavaScript glue: the page instantiates it itself)
  3. the parameter names (VA_P_*, DR_P_*) read from the engines' headers, for the C tables the page writes
  4. the families from sounds.conf (and profiles/kids/sounds.conf), the version colours from catalog.json
  5. lab.html with all that put in (the wasm as base64) -> site/index.html
"""
import argparse, base64, json, os, re, shutil, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
CORE = HERE.parent.parent
OUT = HERE / "build"
SITE = HERE / "site"


def enum_names(header, prefix, last):
    """the names of an enum's members, in order, without the prefix (VA_P_CUTOFF -> CUTOFF), up to last"""
    text = Path(header).read_text()
    start = re.search(r"\b" + prefix + r"\w+\s*=\s*0\b", text)          # the enum's first member, = 0
    if not start:
        raise SystemExit(f"build: no {prefix}... = 0 in {header}")
    names = []
    for line in text[start.start():].splitlines():
        line = re.sub(r"/\*.*?\*/", "", line)
        for m in re.finditer(r"\b" + prefix + r"([A-Z0-9_]+)", line):
            if m.group(1) == last:
                return names
            names.append(m.group(1))
    raise SystemExit(f"build: no {prefix}{last} in {header}")


def families(conf):
    """sounds.conf: {name: [family, mark]} (mark "" offered, "~" hidden, "-" not built), and the families' order"""
    out, order, fam = {}, [], None
    for line in Path(conf).read_text().splitlines():
        line = line.split("#", 1)[0].rstrip()
        if not line.strip():
            continue
        m = re.fullmatch(r"\s*\[(.+)\]\s*", line)
        if m:
            fam = m.group(1).strip()
            order.append(fam)
            continue
        name = line.strip()
        if "=" in name:                         # the sounds at start (T1 = ACID 303...), not a family's sound
            continue
        mark = name[0] if name[0] in "~-" else ""
        out[name.lstrip("~-").strip()] = [fam, mark]
    return out, order


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--emcc", default=os.environ.get("EMCC", "emcc"))
    ap.add_argument("--emu", help="a built FM-1 emulator (targets/fm1/build/emu) to copy into site/emu/")
    ap.add_argument("--emu-kids", help="the kids one (targets/fm1-kids/build/emu) to copy into site/emu-kids/")
    ap.add_argument("--emu-url", default="emu/", help="where the page finds the emulator (the site: ../emu/)")
    ap.add_argument("--emu-kids-url", default="emu-kids/", help="where it finds the kids one (the site: ../emu-kids/)")
    ap.add_argument("--emu-smk-url", default="/OpenVALive_SMK-37/emu/", help="the SMK-37's emulator (its site)")
    ap.add_argument("--emu-smk-kids-url", default="/OpenVALive_SMK-37/emu-kids/", help="the SMK-37's kids emulator")
    a = ap.parse_args()
    OUT.mkdir(exist_ok=True)
    SITE.mkdir(exist_ok=True)

    # 1. every sound built
    built = (CORE / "core/engines/va/va_built.h").read_text()
    (OUT / "va_all.h").write_text(re.sub(r"(#define VA_ON_\w+) 0\b", r"\1 1", built))

    # 2. the engine in WebAssembly
    src = ["core/api/ols_synth.c", "core/live/midi_in.c", "core/dsp/dsp_runtime.c",
           *sorted(str(p.relative_to(CORE)) for p in (CORE / "core/engines/va").glob("*.c")),
           *sorted(str(p.relative_to(CORE)) for p in (CORE / "core/engines/drum").glob("*.c"))]
    cmd = [a.emcc, "-O3", "-I.", "-Icore/api", f'-DOLS_VA_BUILT="{OUT / "va_all.h"}"', "--no-entry",
           "-s", "STANDALONE_WASM=1", "-s", "ERROR_ON_UNDEFINED_SYMBOLS=1", "-s", "INITIAL_MEMORY=4194304",
           "-s", "STACK_SIZE=65536", str(HERE / "ova_web.c"), *src, "-o", str(OUT / "ova.wasm")]
    r = subprocess.run(cmd, cwd=CORE, capture_output=True, text=True)
    if r.returncode and "STACK_SIZE" in r.stderr:      # an Emscripten before 3.1.25 calls it TOTAL_STACK
        cmd = [c.replace("STACK_SIZE=", "TOTAL_STACK=") for c in cmd]
        r = subprocess.run(cmd, cwd=CORE, capture_output=True, text=True)
    if r.returncode:
        sys.stderr.write(r.stderr)
        raise SystemExit("build: the engine did not compile (emcc)")
    wasm = (OUT / "ova.wasm").read_bytes()

    # 3. the parameters' C names
    va_enum = enum_names(CORE / "core/engines/va/engine_va.h", "VA_P_", "COUNT")
    dr_enum = enum_names(CORE / "core/engines/drum/engine_drum.h", "DR_P_", "COUNT")

    # 4. the catalog: the families of the normal and the kids firmware, the version each sound came with
    normal, fam_n = families(CORE / "sounds.conf")
    kids, fam_k = families(CORE / "profiles/kids/sounds.conf")
    cat = json.loads((HERE / "catalog.json").read_text())
    demo_of = {"ACID": "acid", "BASS": "bass", "DRUMS": "drums", "PERC": "perc", "LEAD": "lead", "KEYS": "keys",
               "SOFT": "pad", "FX": "fx", "DARK": "dark"}
    rows = []
    for name in list(dict.fromkeys([*normal, *kids])):
        b = {}
        if name in normal:
            b["normal"] = normal[name]
        if name in kids:
            b["kids"] = kids[name]
        c = cat.get(name, {})
        fam = (normal.get(name) or kids.get(name))[0]
        rows.append({"n": name, "v": c.get("v", "new"), "dm": c.get("dm", demo_of.get(fam, "lead")), "b": b})
    try:
        core = subprocess.run(["git", "describe", "--tags", "--always"], cwd=CORE, capture_output=True,
                              text=True).stdout.strip() or "?"
    except OSError:
        core = "?"

    # 5. the page
    page = (HERE / "lab.html").read_text()
    for k, v in {"__ROWS__": json.dumps(rows, ensure_ascii=False), "__FAM__": json.dumps({"normale": fam_n, "kids": fam_k}),
                 "__VA_ENUM__": json.dumps(va_enum), "__DR_ENUM__": json.dumps(dr_enum),
                 "__WASM__": base64.b64encode(wasm).decode(), "__CORE__": core,
                 "__EMU__": a.emu_url, "__EMU_KIDS__": a.emu_kids_url,
                 "__EMU_SMK__": a.emu_smk_url, "__EMU_SMK_KIDS__": a.emu_smk_kids_url}.items():
        page = page.replace(k, v)
    (SITE / "index.html").write_text(page)
    print(f"sound lab: {len(rows)} sounds, {len(va_enum)} + {len(dr_enum)} parameters, engine {len(wasm)} B, CORE {core}"
          f" -> {SITE / 'index.html'}")

    for src, dst in ((a.emu, "emu"), (a.emu_kids, "emu-kids")):
        if not src:
            continue
        emu = Path(src)
        if not (emu / "app.wasm").exists():
            raise SystemExit(f"build: no emulator in {emu} (build it: fm1-base tools/build.py targets/fm1 --web)")
        shutil.rmtree(SITE / dst, ignore_errors=True)
        shutil.copytree(emu, SITE / dst, ignore=shutil.ignore_patterns("o2", "web", "*.o"))
        if dst == "emu-kids":                  # its saved settings apart from the normal one's (same site, same keys)
            page = SITE / dst / "index.html"
            page.write_text(page.read_text().replace('"openvalive-emu-store"', '"openvalive-kids-emu-store"')
                            .replace('"openvalive-emu-prefs"', '"openvalive-kids-emu-prefs"'))
        if (emu.parent / "fonts").is_dir():
            shutil.copytree(emu.parent / "fonts", SITE / "fonts", dirs_exist_ok=True)
        print(f"sound lab: the emulator copied -> {SITE / dst}")

if __name__ == "__main__":
    main()

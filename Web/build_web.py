#!/usr/bin/env python3
"""Builds Web/index.html (the browser preview) from:
  * Web/index.template.html
  * Localization/Translations.cpp   -> the SAME English/Arabic dictionary as the Qt app
  * Algorithms/Sorting.h            -> compiled to WebAssembly with clang (no Emscripten needed)

Usage:  python3 Web/build_web.py
Needs:  clang++ with the wasm32 target and wasm-ld (LLVM 14+).
"""
import base64, json, pathlib, re, subprocess, sys, tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
LIT = r'"(?:[^"\\]|\\.)*"'

def dictionary():
    src = (ROOT / "Localization/Translations.cpp").read_text(encoding="utf-8")
    entries = {}
    for m in re.finditer(r'\{\s*(%s)\s*,\s*(%s)\s*,\s*(%s)\s*\}' % (LIT, LIT, LIT), src):
        key, en, ar = (json.loads(x) for x in m.groups())
        entries[key] = [en, ar]
    return entries

def wasm():
    out = pathlib.Path(tempfile.gettempdir()) / "escapex_sorting.wasm"
    cmd = ["clang++", "--target=wasm32", "-O2", "-std=c++17", "-nostdlib", "-fno-exceptions", "-fno-rtti",
           "-Wl,--no-entry", "-Wl,--strip-all", "-o", str(out), str(ROOT / "Web/sorting_wasm.cpp")]
    subprocess.run(cmd, check=True)
    data = out.read_bytes()
    (ROOT / "Web/sorting.wasm").write_bytes(data)
    return base64.b64encode(data).decode()

def main():
    d = dictionary()
    html = (ROOT / "Web/index.template.html").read_text(encoding="utf-8")
    html = html.replace("/*@@DICT@@*/{}", json.dumps(d, ensure_ascii=False, separators=(",", ":")))
    html = html.replace("@@WASM@@", wasm())
    (ROOT / "Web/index.html").write_text(html, encoding="utf-8")
    print(f"Web/index.html written ({len(d)} dictionary entries)")

if __name__ == "__main__":
    sys.exit(main())

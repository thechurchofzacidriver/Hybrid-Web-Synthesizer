#!/usr/bin/env python3
"""Verify parity between params.json, Source/GeneratedParams.h, web/index.html, and index.html."""
from __future__ import annotations

import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent


def main() -> int:
    data = json.loads((ROOT / "params.json").read_text(encoding="utf-8"))
    params = data["params"]
    seen_ids: set[str] = set()
    seen_paths: set[str] = set()

    for p in params:
        pid = p["id"]
        wp = p["webPath"]
        ptype = p["type"]
        assert pid not in seen_ids, f"Duplicate param id: {pid}"
        assert wp not in seen_paths, f"Duplicate webPath: {wp}"
        seen_ids.add(pid)
        seen_paths.add(wp)

        if ptype in ("float", "int"):
            lo, hi, df = p["min"], p["max"], p["default"]
            assert lo <= df <= hi, f"Default out of range for {pid}: {df} not in [{lo}, {hi}]"
        elif ptype == "bool":
            assert isinstance(p["default"], bool), f"Default must be bool for {pid}"
        elif ptype == "choice":
            assert len(p["choices"]) == len(p["webChoices"]), f"Choice mismatch for {pid}"
            assert 0 <= p["default"] < len(p["choices"]), f"Choice default out of range for {pid}"
        else:
            raise AssertionError(f"Unknown type for {pid}: {ptype}")

    cpp = (ROOT / "Source" / "GeneratedParams.h").read_text(encoding="utf-8")
    m = re.search(r"kNumParams\s*=\s*(\d+);", cpp)
    assert m and int(m.group(1)) == len(params), "GeneratedParams.h kNumParams mismatch"
    for pid in seen_ids:
        assert f'"{pid}"' in cpp, f"Param {pid} missing from GeneratedParams.h"

    web_html = (ROOT / "web" / "index.html").read_text(encoding="utf-8")
    root_html = (ROOT / "index.html").read_text(encoding="utf-8")
    assert web_html == root_html, "web/index.html and index.html are out of sync"

    jm = re.search(r"const CHROMA_PARAM_DEFS=(\[.*?\]);", web_html, re.S)
    assert jm, "CHROMA_PARAM_DEFS missing in web/index.html"
    js_defs = json.loads(jm.group(1))
    assert len(js_defs) == len(params), f"JS defs count {len(js_defs)} != {len(params)}"
    assert {d["id"] for d in js_defs} == seen_ids, "JS param IDs mismatch params.json"

    pp = (ROOT / "Source" / "PluginProcessor.cpp").read_text(encoding="utf-8")
    for pid in seen_ids:
        assert f'"{pid}"' in pp or pid in ("master",), f"Param {pid} is not referenced in PluginProcessor.cpp"

    print(f"OK: {len(params)} params verified across params.json, GeneratedParams.h, PluginProcessor.cpp, web/index.html, and index.html")
    return 0


if __name__ == "__main__":
    sys.exit(main())

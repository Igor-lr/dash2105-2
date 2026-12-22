#!/usr/bin/env python3
"""Wrap ui/dashboard.html into the PROGMEM header used by the ESP32 sketch."""
from pathlib import Path

root = Path(__file__).resolve().parent.parent
src = (root / "ui" / "dashboard.html").read_text(encoding="utf-8")
if ')rawliteral"' in src:
    raise SystemExit('HTML contains the raw string terminator')
out = root / "firmware" / "bench-test" / "dashboard.h"
out.write_text(
    '#pragma once\n'
    'static const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(\n'
    + src +
    '\n)rawliteral";\n',
    encoding="utf-8",
)
print(f"Wrote {out} ({out.stat().st_size} bytes)")

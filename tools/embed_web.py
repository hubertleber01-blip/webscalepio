# Packt data/ per gzip in include/webpages.h, damit die Webseiten ohne LittleFS laufen.
Import("env")
import gzip
from pathlib import Path

TYPES = {
    ".html": "text/html",
    ".css": "text/css",
    ".js": "application/javascript",
    ".ico": "image/x-icon",
}

project = Path(env["PROJECT_DIR"])
files = sorted(p for p in (project / "data").iterdir() if p.suffix in TYPES)

lines = ["// Automatisch erzeugt von tools/embed_web.py, nicht bearbeiten", "#pragma once", "#include <Arduino.h>", ""]
table = []
for index, path in enumerate(files):
    packed = gzip.compress(path.read_bytes(), 9, mtime=0)
    lines.append(f"static const uint8_t WEB_FILE_{index}[] PROGMEM = {{{','.join(str(b) for b in packed)}}};")
    table.append(f'  {{"/{path.name}", "{TYPES[path.suffix]}", WEB_FILE_{index}, {len(packed)}}},')

lines += ["", "struct TWebFile { const char* path; const char* type; const uint8_t* data; size_t size; };",
          "static const TWebFile WEB_FILES[] = {", *table, "};", ""]

target = project / "include" / "webpages.h"
content = "\n".join(lines)
if not target.exists() or target.read_text() != content:
    target.write_text(content)

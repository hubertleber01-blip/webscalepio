#!/usr/bin/env python3
"""Erzeugt Usermanual.pdf (aus Usermanual.md) und apidoku.pdf (aus API.md) mit Firmenkopf und -fuß.

Die Version kommt aus platformio.ini ([common] version). Braucht python-markdown und chromium.
"""
import configparser
import subprocess
import tempfile
from pathlib import Path

import markdown

ROOT = Path(__file__).resolve().parent.parent

CSS = """
@page {
  size: A4;
  margin: 24mm 20mm 20mm 22mm;
  @top-left { content: "Dipl.Ing.Leber GesmbH \\2022  Hauptstrasse 30 \\2022  9314 Launsdorf"; width: 65%; HEAD text-align: left; }
  @top-right { content: "TITLE"; width: 35%; HEAD text-align: right; }
  @bottom-left { content: "(c) Dipl.Ing.Leber GesmbH"; FOOT }
  @bottom-center { content: "Seite " counter(page) " / " counter(pages); FOOT }
  @bottom-right { content: "www.pv2car.com"; FOOT }
}
body { margin: 0; font: 10.5pt/1.5 "Liberation Sans", sans-serif; color: #15242b; }
h1 { font-size: 25pt; line-height: 1.15; margin: 0 0 8pt; color: #0b5563; }
.stand { color: #566871; margin-bottom: 10pt; }
.stand + p { font-size: 12pt; color: #566871; margin-bottom: 18pt; }
h2 { font-size: 16pt; color: #0b5563; margin: 24pt 0 8pt; padding-bottom: 3pt; border-bottom: 1.5pt solid #0b5563; break-after: avoid; }
h3 { font-size: 12pt; margin: 16pt 0 5pt; break-after: avoid; }
p { margin: 0 0 7pt; }
h3 + p, p:has(+ table), p:has(+ p > img) { break-after: avoid; }
ul, ol { margin: 0 0 8pt; padding-left: 18pt; }
li { margin-bottom: 2.5pt; }
a { color: #0b5563; text-decoration: none; }
code { font: 9.5pt "Liberation Mono", monospace; background: #eef2f3; padding: 0 2pt; border-radius: 2pt; }
/* Abbild des 20x4-LCD */
pre { width: 64mm; margin: 6pt 0 11pt; padding: 7pt 9pt; background: #1f4d2c; border-radius: 3pt; break-inside: avoid; }
pre code { font: 10pt/1.35 "Liberation Mono", monospace; color: #c8f5d0; background: none; padding: 0; white-space: pre; }
table { width: 100%; border-collapse: collapse; margin: 6pt 0 11pt; font-size: 9.5pt; }
tr { break-inside: avoid; }
th { text-align: left; background: #0b5563; color: #fff; padding: 4pt 6pt; font-weight: 700; }
td { padding: 4pt 6pt; border-bottom: 0.75pt solid #d2dbdf; vertical-align: top; }
img { display: block; width: 46mm; margin: 6pt 0 10pt; border: 0.75pt solid #d2dbdf; break-inside: avoid; }
blockquote { margin: 8pt 0; padding: 7pt 10pt; border-left: 3pt solid #b3261e; background: #fbeceb; break-inside: avoid; }
blockquote p { margin: 0; }
"""

FOOT = 'font: 8pt "Liberation Sans"; color: #566871;'
HEAD = FOOT + " border-bottom: 0.75pt solid #566871; vertical-align: bottom; padding-bottom: 1.5mm; margin-bottom: 5mm;"

# In der API-Doku sind Codeblöcke JSON und Aufrufe, kein LCD
CSS_API = """
body { font-size: 10pt; line-height: 1.45; }
.stand + p { font-size: inherit; color: inherit; margin-bottom: 7pt; }
pre { width: auto; background: #eef2f3; }
th code { color: inherit; background: none; padding: 0; }
p code { overflow-wrap: anywhere; }
pre code { font-size: 9pt; color: #15242b; white-space: pre-wrap; overflow-wrap: anywhere; }
"""

DOCS = [
    ("Usermanual.md", "Usermanual.pdf", "WebScale Benutzerhandbuch", ""),
    ("API.md", "apidoku.pdf", "WebScale API", CSS_API),
]


def build(version, source, target, title, extra_css):
    body = markdown.markdown((ROOT / source).read_text(encoding="utf-8"), extensions=["tables", "fenced_code", "toc"])
    body = body.replace("</h1>", f'</h1><p class="stand">Stand: Version {version}</p>', 1)
    # Kein <base>: sonst zeigen die Sprungmarken des Inhaltsverzeichnisses auf eine Datei
    body = body.replace('src="docs/', f'src="{ROOT.as_uri()}/docs/')
    css = CSS.replace("HEAD", HEAD).replace("FOOT", FOOT).replace("TITLE", title) + extra_css
    html = f'<!doctype html><html lang="de"><head><meta charset="utf-8"><title>{title}</title><style>{css}</style></head><body>{body}</body></html>'
    with tempfile.TemporaryDirectory() as temp:
        page = Path(temp) / "manual.html"
        page.write_text(html, encoding="utf-8")
        subprocess.run(
            ["chromium", "--headless", "--no-sandbox", "--disable-gpu", "--no-pdf-header-footer",
             "--allow-file-access-from-files", f"--print-to-pdf={ROOT / target}", page.as_uri()],
            check=True, capture_output=True,
        )
    print(f"{target} erzeugt (Version {version})")


def main():
    ini = configparser.ConfigParser(interpolation=None)
    ini.read(ROOT / "platformio.ini", encoding="utf-8")
    version = ini["common"]["version"].strip()
    for doc in DOCS:
        build(version, *doc)


if __name__ == "__main__":
    main()

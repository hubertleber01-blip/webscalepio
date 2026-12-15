#!/usr/bin/env python3
"""Release v<Version> auf Forgejo anlegen oder überschreiben (aufgerufen vom Workflow
.forgejo/workflows/release.yml).

Die Version kommt allein aus platformio.ini ([common] version = MAJOR.MINOR oder MAJOR.MINOR.PATCH).
Gibt es das Release schon, werden Release und Tag gelöscht und am aktuellen Commit neu
angelegt; Links der Form /releases/download/v<Version>/<Datei> bleiben gleich.
Nur Standardbibliothek; Token in der Umgebungsvariable TOKEN.
"""
import argparse
import configparser
import json
import os
import re
import sys
import urllib.error
import urllib.request
import uuid
from datetime import datetime, timezone


def version_from_ini(path="platformio.ini"):
    ini = configparser.ConfigParser(interpolation=None, inline_comment_prefixes=(";", "#"))
    ini.read(path, encoding="utf-8")
    version = ini.get("common", "version", fallback="").strip()
    if not re.fullmatch(r"\d+\.\d+(\.\d+)?", version):
        sys.exit(f"Version in platformio.ini ungültig: {version!r} (erwartet MAJOR.MINOR[.PATCH])")
    return version


class Api:
    def __init__(self, base, repo, token):
        self.base, self.repo, self.token = base.rstrip("/"), repo, token

    def call(self, method, path, body=None, data=None, content_type=None, ok404=False):
        url = f"{self.base}/repos/{self.repo}{path}"
        headers = {"Authorization": f"token {self.token}", "Accept": "application/json"}
        if body is not None:
            data = json.dumps(body).encode()
            content_type = "application/json"
        if content_type:
            headers["Content-Type"] = content_type
        request = urllib.request.Request(url, data=data, method=method, headers=headers)
        try:
            with urllib.request.urlopen(request, timeout=300) as response:
                text = response.read()
                return json.loads(text) if text else None
        except urllib.error.HTTPError as error:
            if ok404 and error.code == 404:
                return None
            sys.exit(f"{method} {url}: HTTP {error.code} {error.read().decode(errors='replace')[:500]}")


def assets(version):
    """(Dateiname im Release, Inhalt als bytes)"""
    files = [
        (f"webscale-{version}-esp12e.bin", ".pio/build/esp12e/firmware.bin"),
        (f"webscale-{version}-esp12e-speicher.bin", ".pio/build/esp12e-speicher/firmware.bin"),
        ("Usermanual.pdf", "Usermanual.pdf"),
        ("apidoku.pdf", "apidoku.pdf"),
    ]
    result = []
    for name, path in files:
        with open(path, "rb") as f:
            result.append((name, f.read()))
    return result


def upload(api, release_id, name, content):
    boundary = uuid.uuid4().hex
    body = (f"--{boundary}\r\nContent-Disposition: form-data; name=\"attachment\"; filename=\"{name}\"\r\n"
            f"Content-Type: application/octet-stream\r\n\r\n").encode() + content + f"\r\n--{boundary}--\r\n".encode()
    api.call("POST", f"/releases/{release_id}/assets?name={urllib.request.quote(name)}", data=body,
             content_type=f"multipart/form-data; boundary={boundary}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--api", required=True)
    parser.add_argument("--repo", required=True)
    parser.add_argument("--sha", required=True)
    args = parser.parse_args()
    token = os.environ.get("TOKEN", "")
    if not token:
        sys.exit("TOKEN fehlt")
    version = version_from_ini()
    tag = f"v{version}"
    files = assets(version)
    api = Api(args.api, args.repo, token)

    existing = api.call("GET", f"/releases/tags/{tag}", ok404=True)
    if existing:
        print(f"{tag} existiert (Release {existing['id']}): wird überschrieben")
        api.call("DELETE", f"/releases/{existing['id']}")
    api.call("DELETE", f"/tags/{tag}", ok404=True)

    subject = os.popen(f"git log -1 --format=%s {args.sha}").read().strip()
    stamp = datetime.now(timezone.utc).astimezone().strftime("%Y-%m-%d %H:%M")
    body = (f"Version {version}, gebaut {stamp} aus Commit {args.sha[:9]}\n\n"
            f"Letzte Änderung: {subject}\n\n"
            "Solange die Version in platformio.ini gleich bleibt, wird dieses Release bei jedem "
            "Push auf main mit dem neuesten Stand überschrieben.")
    release = api.call("POST", "/releases", body={
        "tag_name": tag, "target_commitish": args.sha, "name": f"Version {version}",
        "body": body, "draft": False, "prerelease": False})
    for name, content in files:
        upload(api, release["id"], name, content)
        print(f"  {name} ({len(content)} Bytes)")
    print(f"Release {tag} -> {args.sha[:9]}: {len(files)} Dateien")


if __name__ == "__main__":
    main()

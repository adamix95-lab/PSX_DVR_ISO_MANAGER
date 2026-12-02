#!/usr/bin/env python3
"""Build a small, strictly checked PDIM_META_V1 record for PSX DESR.

This Windows/Linux helper runs on PC, not on the PSX. It reads a public
PSXDatacenter HTML page or an offline HTML fixture; no third-party packages.
The PSX consumes only the verified plain-text result, never remote HTML.
"""
import argparse
from datetime import date
from html.parser import HTMLParser
import os
from pathlib import Path
import re
import sys
import tempfile
import unicodedata
from urllib.parse import urlsplit
from urllib.request import Request, urlopen

MAX_HTML = 512 * 1024
BASE = "https://psxdatacenter.com/psx2/games2/"
ID_PATTERN = re.compile(r"^([A-Z]{4})_([0-9]{3})\.([0-9]{2})$")
HYPHEN_PATTERN = re.compile(r"^([A-Z]{4})-([0-9]{5})$")
MONTHS = dict(zip(
    ("JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
     "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"),
    range(1, 13),
))


def normalize_id(raw: str) -> tuple[str, str]:
    val = raw.strip().upper()
    match = ID_PATTERN.fullmatch(val)
    if not match:
        match = HYPHEN_PATTERN.fullmatch(val)
        if not match:
            raise ValueError("Game ID must be XXXX_###.## or XXXX-#####")
        val = f"{match.group(1)}_{match.group(2)[:3]}.{match.group(2)[3:]}"
        match = ID_PATTERN.fullmatch(val)
    return val, f"{match.group(1)}-{match.group(2)}{match.group(3)}"


class TextOnly(HTMLParser):
    def __init__(self) -> None:
        super().__init__(convert_charrefs=True)
        self.chunks: list[str] = []
        self.skip_depth = 0

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        if tag in {"script", "style"}:
            self.skip_depth += 1
        if tag in {"td", "th", "tr", "br", "p", "div", "h1", "h2"}:
            self.chunks.append(" ")

    def handle_endtag(self, tag: str) -> None:
        if tag in {"script", "style"} and self.skip_depth:
            self.skip_depth -= 1
        if tag in {"td", "th", "tr", "p", "div", "h1", "h2"}:
            self.chunks.append(" ")

    def handle_data(self, data: str) -> None:
        if not self.skip_depth:
            self.chunks.append(data)

    def text(self) -> str:
        return re.sub(r"\s+", " ", " ".join(self.chunks).replace("\xa0", " ")).strip()


def field_between(flat: str, before: str, after: str) -> str:
    # PSXDatacenter uses human labels rather than an official structured API.
    # Anchoring between *two adjacent labels* prevents accidentally copying
    # game descriptions, cheat codes, ads, or navigation text.
    match = re.search(
        re.escape(before) + r"\s*[:|]?\s*(.*?)\s*" + re.escape(after),
        flat, flags=re.IGNORECASE | re.DOTALL,
    )
    if not match:
        return ""
    return match.group(1).strip(" .:-\t")


def ascii_field(raw: str, maximum: int, fallback: str = "Unknown") -> str:
    raw = unicodedata.normalize("NFKD", raw)
    raw = raw.encode("ascii", "ignore").decode("ascii")
    raw = re.sub(r"\s+", " ", raw).strip().rstrip(".")
    # Newline/equals/markup would break the on-console plain-text format.
    raw = "".join(c for c in raw if 0x20 <= ord(c) <= 0x7E
                  and c not in "=<>")
    raw = raw.strip()
    if not raw:
        raw = fallback
    return raw[:maximum].rstrip() or fallback


def date_from_english(raw: str) -> str:
    match = re.search(r"\b(\d{1,2})\s+([A-Za-z]+)\s+(\d{4})\b", raw)
    if not match:
        return "0000-00-00"
    month = MONTHS.get(match.group(2).upper())
    if not month:
        return "0000-00-00"
    try:
        return date(int(match.group(3)), month, int(match.group(1))).isoformat()
    except ValueError:
        return "0000-00-00"


def parse_page(html: bytes, requested: str) -> dict[str, str]:
    game_id, external = normalize_id(requested)
    if not html or len(html) > MAX_HTML:
        raise ValueError("HTML empty or exceeds 512 KiB")
    page = TextOnly()
    # ISO-8859-1 fallback is intentional for legacy pages; all output fields
    # are later converted to safe ASCII.
    page.feed(html.decode("utf-8", "replace"))
    flat = page.text()
    serials = field_between(flat, "SERIAL NUMBER(S)", "REGION")
    # Fail closed: never attach data of a different release/region.
    if not re.search(r"(?<![A-Z0-9])" + re.escape(external) + r"(?![0-9])",
                     serials, re.IGNORECASE):
        raise ValueError("Page missing the exact requested serial number")
    title = field_between(flat, "OFFICIAL TITLE", "COMMON TITLE")
    if not title:
        raise ValueError("No official title on source page")
    genre = field_between(flat, "GENRE / STYLE", "DEVELOPER")
    region = field_between(flat, "REGION", "GENRE / STYLE")
    publisher = field_between(flat, "PUBLISHER", "DATE RELEASED")
    developer = field_between(flat, "DEVELOPER", "PUBLISHER")
    released = field_between(flat, "DATE RELEASED", "DISC NUMBER")
    if not released:  # Older PSXDC pages may omit disc subheading.
        released = field_between(flat, "DATE RELEASED", "SERIAL NUMBER IN DISC")
    out = {
        "ID": game_id,
        "TITLE": ascii_field(title, 95),
        "PUBLISHER": ascii_field(publisher, 63),
        "DEVELOPER": ascii_field(developer, 63),
        "GENRE": ascii_field(genre, 63),
        "DATE": date_from_english(released),
        "REGION": ascii_field(region, 15).upper(),
    }
    if not re.fullmatch(r"[A-Z0-9-]+", out["REGION"]):
        raise ValueError("Unsupported region field")
    return out


def cache_text(record: dict[str, str]) -> bytes:
    lines = ["PDIM_META_V1"] + [f"{k}={record[k]}" for k in
            ("ID", "TITLE", "PUBLISHER", "DEVELOPER", "GENRE", "DATE", "REGION")]
    lines.extend(["SOURCE=PSXDatacenter", "END", ""])
    blob = "\n".join(lines).encode("ascii")
    if len(blob) > 768:
        raise ValueError("Metadata cache too large")
    return blob


def fetch_html(external: str) -> bytes:
    url = BASE + external + ".html"
    req = Request(url, headers={
        "User-Agent": "PDIM-XMB-metadata/0.5A (+https://github.com/adamix95-lab/PSX_DVR_ISO_MANAGER)",
        "Accept": "text/html",
    })
    with urlopen(req, timeout=12) as response:
        resolved = urlsplit(response.geturl())
        if (resolved.scheme != "https"
                or resolved.hostname not in {"psxdatacenter.com", "www.psxdatacenter.com"}
                or resolved.path != urlsplit(url).path or resolved.query):
            raise ValueError("Unexpected HTML redirect target; stopping")
        content = response.read(MAX_HTML + 1)
    if len(content) > MAX_HTML:
        raise ValueError("HTML exceeds 512 KiB")
    return content


def write_once(path: Path, data: bytes) -> bool:
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.exists():
        return False  # Never overwrite previously reviewed metadata.
    fd, tempname = tempfile.mkstemp(prefix=".PDIM_META_", suffix=".PART", dir=path.parent)
    try:
        with os.fdopen(fd, "wb") as stream:
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
        if path.exists():
            return False
        os.replace(tempname, path)
        return True
    finally:
        if os.path.exists(tempname):
            os.unlink(tempname)


def main(argv: list[str] | None = None) -> int:
    arg = argparse.ArgumentParser(description="Fetch PSXDatacenter Game ID metadata for PDIM 0.5A")
    arg.add_argument("game_id", help="e.g. SCUS_974.02, SLES_538.86 or SLUS-21047")
    arg.add_argument("--out-dir", type=Path, required=True,
                     help="local PC directory: copy resulting TXT to PP.DVRISO/GAME_DATA/")
    arg.add_argument("--html", type=Path,
                     help="optional HTML fixture for offline verification (no network)")
    opts = arg.parse_args(argv)
    try:
        game_id, external = normalize_id(opts.game_id)
        html = opts.html.read_bytes() if opts.html else fetch_html(external)
        record = parse_page(html, game_id)
        path = opts.out_dir / (game_id + ".TXT")
        data = cache_text(record)
        if not write_once(path, data):
            print(f"SKIP: metadata already exists: {path}")
            return 0
        print(f"PASS: {record['TITLE']} / {game_id} -> {path} ({len(data)} bytes)")
        print("SOURCE: PSXDatacenter / " + BASE + external + ".html")
        return 0
    except (OSError, ValueError, UnicodeError) as err:
        print("FAIL: " + str(err), file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())

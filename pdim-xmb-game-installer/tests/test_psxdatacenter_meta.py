#!/usr/bin/env python3
"""Offline regression: never access PSXDatacenter during CI."""
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fetch_psxdatacenter_meta as m  # noqa: E402

FIXTURES = [
    ("SCUS_974.02", "Killzone", "Sony", "Guerrilla",
     "2 November 2004", "First Person Shooter", "NTSC-U", "2004-11-02"),
    ("SLES_538.86", "Black", "Electronic Arts", "Criterion Studios",
     "24 November 2006", "RPG", "PAL", "2006-11-24"),
    ("SLUS_210.47", "Cold Fear", "Ubisoft", "Darkworks",
     "15 March 2005", "Action / Adventure / Shooter / Survival Horror",
     "NTSC-U", "2005-03-15"),
]


def html_fixture(game_id, title, publisher, developer, date, genre, region):
    _, external = m.normalize_id(game_id)
    return (f"<html><script>noise=OFFICIAL TITLE HACKED</script><body>"
            f"<table><tr><td>OFFICIAL TITLE</td><td>{title}</td></tr>"
            f"<tr><td>COMMON TITLE</td><td>{title}</td></tr>"
            f"<tr><td>SERIAL NUMBER(S)</td><td>{external}</td></tr>"
            f"<tr><td>REGION</td><td>{region}</td></tr>"
            f"<tr><td>GENRE / STYLE</td><td>{genre}</td></tr>"
            f"<tr><td>DEVELOPER</td><td>{developer}.</td></tr>"
            f"<tr><td>PUBLISHER</td><td>{publisher}.</td></tr>"
            f"<tr><td>DATE RELEASED</td><td>{date}</td></tr>"
            f"<tr><td>DISC NUMBER &amp; PRINTED SERIAL</td><td>DISC 1</td></tr>"
            f"</table></body></html>").encode("utf-8")


def main():
    assert m.normalize_id("SCUS-97402")[0] == "SCUS_974.02"
    for bad in ("SCUS-97402/../../", "SCUS_9A4.02", "../SCUS_974.02",
                "SCUS97402", "HTTP://evil.com", "SLES_538.869"):
        try:
            m.normalize_id(bad)
            raise AssertionError("Invalid Game ID accepted: " + bad)
        except ValueError:
            pass
    with tempfile.TemporaryDirectory() as tmp:
        target = Path(tmp)
        for values in FIXTURES:
            game_id, title, publisher, developer, released, genre, region, expected_date = values
            html = html_fixture(game_id, title, publisher, developer, released, genre, region)
            record = m.parse_page(html, game_id)
            assert record["TITLE"] == title, record
            assert record["PUBLISHER"] == publisher, record
            assert record["DEVELOPER"] == developer, record
            assert record["REGION"] == region, record
            assert record["DATE"] == expected_date, record
            blob = m.cache_text(record)
            assert blob.startswith(b"PDIM_META_V1\nID=")
            assert len(blob) <= 768
            fixture = target / (game_id + ".html")
            fixture.write_bytes(html)
            output = target / "GAME_DATA"
            cmd = [sys.executable, str(ROOT / "tools" / "fetch_psxdatacenter_meta.py"),
                   game_id, "--html", str(fixture), "--out-dir", str(output)]
            run = subprocess.run(cmd, capture_output=True, text=True)
            assert run.returncode == 0, (run.stdout, run.stderr)
            assert (output / (game_id + ".TXT")).read_bytes() == blob
            again = subprocess.run(cmd, capture_output=True, text=True)
            assert again.returncode == 0 and "SKIP:" in again.stdout
        hacked = html_fixture(*FIXTURES[0][:7]).replace(b"SCUS-97402", b"SLUS-21047")
        try:
            m.parse_page(hacked, "SCUS_974.02")
            raise AssertionError("Wrong serial accepted")
        except ValueError:
            pass
        try:
            m.parse_page(b"A" * (m.MAX_HTML + 1), "SCUS_974.02")
            raise AssertionError("Oversize accepted")
        except ValueError:
            pass
    print("PASS: 3 PSXDatacenter metadata fixtures, exact serials, no overwrites, invalid input.")


if __name__ == "__main__":
    main()

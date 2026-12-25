#!/usr/bin/env python3
"""Inject the maintained German UI enhancements into the bundled ESP3D page."""

import argparse
import gzip
from pathlib import Path


EMBEDDED_DIR = Path(__file__).resolve().parent
PAGE_PATH = EMBEDDED_DIR.parent / "Grbl_Esp32" / "data" / "index.html.gz"
PATCH_PATH = EMBEDDED_DIR / "german-ui-patch.js"
MARKER = b'<script id="mks-german-ui-enhancements">'


def build_page() -> bytes:
    page = gzip.decompress(PAGE_PATH.read_bytes())
    patch = PATCH_PATH.read_bytes()
    script = MARKER + b"\n" + patch + b"\n</script>"

    if MARKER in page:
        start = page.index(MARKER)
        end = page.index(b"</script>", start) + len(b"</script>")
        return page[:start] + script + page[end:]

    closing_body = page.rfind(b"</body>")
    if closing_body < 0:
        raise ValueError("The bundled Web-UI has no closing </body> tag")
    return page[:closing_body] + script + b"\n" + page[closing_body:]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check",
        action="store_true",
        help="fail if the compressed Web-UI does not contain the current patch",
    )
    args = parser.parse_args()

    expected_page = build_page()
    if args.check:
        current_page = gzip.decompress(PAGE_PATH.read_bytes())
        if current_page != expected_page:
            parser.error("index.html.gz is missing or differs from the maintained patch")
        print("German Web-UI patch is up to date.")
        return

    current_page = gzip.decompress(PAGE_PATH.read_bytes())
    if current_page != expected_page:
        PAGE_PATH.write_bytes(gzip.compress(expected_page, compresslevel=9, mtime=0))
        print("Updated", PAGE_PATH)
    else:
        print("Web-UI bundle is already up to date.")


if __name__ == "__main__":
    main()

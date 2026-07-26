#!/usr/bin/env python3
"""
scripts/download_sqlite.py
Downloads the SQLite amalgamation (sqlite3.h + sqlite3.c) into
sqlite_baseline/ using only Python standard library — no unzip, no curl.
"""
import urllib.request
import zipfile
import os
import sys

URL      = "https://www.sqlite.org/2024/sqlite-amalgamation-3460100.zip"
TMP_ZIP  = "/tmp/sqlite_amalg.zip"
OUT_DIR  = os.path.join(os.path.dirname(__file__), "..", "sqlite_baseline")
NEEDED   = {"sqlite3.h", "sqlite3.c"}

def main():
    out_dir = os.path.normpath(OUT_DIR)
    os.makedirs(out_dir, exist_ok=True)

    # Skip if already present
    if all(os.path.exists(os.path.join(out_dir, f)) for f in NEEDED):
        print("SQLite amalgamation already present — skipping download.")
        return

    print(f"Fetching {URL} ...")
    try:
        urllib.request.urlretrieve(URL, TMP_ZIP)
    except Exception as e:
        print(f"ERROR: Download failed: {e}", file=sys.stderr)
        sys.exit(1)

    print("Extracting sqlite3.h and sqlite3.c ...")
    with zipfile.ZipFile(TMP_ZIP, "r") as z:
        extracted = 0
        for entry in z.namelist():
            fname = os.path.basename(entry)
            if fname in NEEDED:
                dest = os.path.join(out_dir, fname)
                with z.open(entry) as src, open(dest, "wb") as dst:
                    dst.write(src.read())
                print(f"  ✓  {dest}")
                extracted += 1
        if extracted < len(NEEDED):
            print("ERROR: Could not find sqlite3.h / sqlite3.c in zip.",
                  file=sys.stderr)
            sys.exit(1)

    os.remove(TMP_ZIP)
    print("Done — SQLite amalgamation ready.")

if __name__ == "__main__":
    main()
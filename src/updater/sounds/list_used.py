#!/usr/bin/env python3
"""Writes used-files.txt: the sound and music files that the game's code and data name, for publish-sounds.ps1.

Run it from anywhere after adding or removing a sound:  python3 src/updater/sounds/list_used.py
With --check it only compares, and fails when the list is out of date.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]
LIST = pathlib.Path(__file__).with_name("used-files.txt")
SOURCES = (("src/source", (".cpp", ".h")), ("src/bin/Data", (".json",)))
SOUND = re.compile(r"Data[\\/]+((?:Sound|Music)[\\/]+[^\"*?<>|:]+?\.(?:wav|mp3|ogg))\"", re.IGNORECASE)


def used_files():
    """The paths from the client folder, '/' separators; Windows ignores case, so each is listed once."""
    found = {}
    for folder, suffixes in SOURCES:
        for path in sorted((ROOT / folder).rglob("*")):
            if path.suffix not in suffixes:
                continue
            for match in SOUND.finditer(path.read_text(encoding="utf-8-sig", errors="replace")):
                name = "Data/" + re.sub(r"[\\/]+", "/", match.group(1))
                found.setdefault(name.lower(), name)
    return [found[key] for key in sorted(found)]


def main():
    text = "\n".join(used_files()) + "\n"
    if "--check" in sys.argv[1:]:
        if not LIST.is_file() or LIST.read_text(encoding="utf-8") != text:
            sys.exit(f"{LIST.name} is out of date: run {pathlib.Path(__file__).name}")
        return
    LIST.write_text(text, encoding="utf-8", newline="\n")
    print(f"{LIST}: {text.count(chr(10))} files")


if __name__ == "__main__":
    main()

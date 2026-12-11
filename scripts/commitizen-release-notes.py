#!/usr/bin/env python3
"""Extract the generated changelog section for an exact release tag."""
import re
import sys
from pathlib import Path

tag, output = sys.argv[1:]
if not re.fullmatch(r"v\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?(?:\+[0-9A-Za-z.-]+)?", tag):
    raise SystemExit(f"Invalid release tag: {tag}")
changelog = Path("CHANGELOG.md").read_text(encoding="utf-8")
headings = list(re.finditer(r"^## (?!#).*$", changelog, re.M))
pattern = re.compile(r"^## \[" + re.escape(tag[1:]) + r"\](?:\s|$)")
matches = [i for i, heading in enumerate(headings) if pattern.match(heading.group())]
if len(matches) != 1:
    raise SystemExit(f"Expected exactly one changelog section for {tag}, found {len(matches)}")
i = matches[0]
end = headings[i + 1].start() if i + 1 < len(headings) else len(changelog)
notes = changelog[headings[i].end():end].strip()
if not notes:
    raise SystemExit(f"Empty changelog section for {tag}")
Path(output).write_text(notes + "\n", encoding="utf-8")

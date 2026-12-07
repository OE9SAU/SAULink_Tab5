#!/usr/bin/env python3
"""Build an Arduino library tree from the pinned upstream source manifests."""
from pathlib import Path
import re
import shutil
import sys

source, destination = map(Path, sys.argv[1:])
target = destination / "src"
target.mkdir(parents=True, exist_ok=True)
(destination / "library.properties").write_text(
    "name=SAULinkOpus\nversion=1.5.2\nauthor=Xiph.Org\n"
    "maintainer=SAULink\nsentence=Opus codec\nparagraph=Portable Opus codec\n"
    "category=Signal Input/Output\narchitectures=esp32\nincludes=SAULinkOpus.h\n"
)
for name in ("COPYING", "AUTHORS", "LICENSE_PLEASE_READ.txt"):
    shutil.copy(source / name, destination)
folders = ("include", "src", "celt", "silk", "silk/fixed", "silk/float", "dnn")
files = {path for folder in folders for path in (source / folder).glob("*.h")}
for manifest, groups in {
    "opus": ("OPUS_SOURCES", "OPUS_SOURCES_FLOAT"),
    "celt": ("CELT_SOURCES",),
    "silk": ("SILK_SOURCES", "SILK_SOURCES_FLOAT"),
}.items():
    contents = (source / f"{manifest}_sources.mk").read_text().replace("\\\n", " ")
    for group in groups:
        paths = re.search(rf"^{group}\s*=([^\n]+)", contents, re.M)[1].split()
        files.update(source / file for file in paths)
for path in files:
    output = target / path.relative_to(source)
    output.parent.mkdir(exist_ok=True, parents=True)
    shutil.copy(path, output)
(target / "SAULinkOpus.h").write_text('#include "include/opus.h"\n')

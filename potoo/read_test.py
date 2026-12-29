#!/usr/bin/env python3
"""Checks what potoo-reader says about packages, discs and damaged files. Discs need genisoimage or xorrisofs.

read_test.py READER
"""

import json
import os
import random
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ICON = b"\x89PNG\r\n\x1a\nicon"
PICTURE = b"\x89PNG\r\n\x1a\npicture"


def sfo(values):
    keys, data, entries = b"", b"", b""
    for key, value in sorted(values.items()):
        text = value.encode() + b"\0"
        room = (len(text) + 3) & ~3
        entries += struct.pack("<HHIII", len(keys), 0x0204, len(text), room, len(data))
        keys += key.encode() + b"\0"
        data += text.ljust(room, b"\0")
    keys = keys.ljust((len(keys) + 3) & ~3, b"\0")
    start = 20 + len(entries)
    return b"\0PSF" + struct.pack("<IIII", 0x101, start, start + len(keys), len(values)) + entries + keys + data


def pbp(about, program=b"\x7fELF" + bytes(60)):
    parts = [about, ICON, b"", b"", PICTURE, b"", program, b""]
    offsets, at = [], 40
    for part in parts:
        offsets.append(at)
        at += len(part)
    return b"\0PBP" + struct.pack("<I8I", 0x10000, *offsets) + b"".join(parts)


def main():
    reader = os.path.abspath(sys.argv[1])
    maker = shutil.which("genisoimage") or shutil.which("xorrisofs")
    about = sfo({"DISC_ID": "TEST00001", "TITLE": "Kite Lantern", "TITLE_0": "\u51e7", "CATEGORY": "UG", "DISC_VERSION": "1.02"})
    with tempfile.TemporaryDirectory() as folder:
        art = os.path.join(folder, "art")
        os.mkdir(art)

        def write(name, data):
            path = os.path.join(folder, name)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as file:
                file.write(data)
            return path

        def read(path):
            for name in os.listdir(art):
                os.remove(os.path.join(art, name))
            said = subprocess.run([reader, path, art], capture_output=True, timeout=30)
            assert said.returncode == 0, (path, said)
            return json.loads(said.stdout)

        def is_whole(said, kind):
            assert said == {"kind": kind, "DISC_ID": "TEST00001", "TITLE": "Kite Lantern", "CATEGORY": "UG", "DISC_VERSION": "1.02",
                            "titles": {"0": "\u51e7"}, "icon": True, "picture": True}, said
            assert open(os.path.join(art, "icon.png"), "rb").read() == ICON
            assert open(os.path.join(art, "picture.png"), "rb").read() == PICTURE

        whole = pbp(about)
        is_whole(read(write("EBOOT.PBP", whole)), "package")

        images = [whole]
        for name, data in {"SYSDIR/EBOOT.BIN": b"\x7fELF" + bytes(2048), "PARAM.SFO": about, "ICON0.PNG": ICON, "PIC1.PNG": PICTURE}.items():
            write("disc/PSP_GAME/" + name, data)
        write("disc/UMD_DATA.BIN", b"TEST-00001|0123456789ABCDEF|0001|G")
        disc = os.path.join(folder, "game.iso")
        if maker:
            subprocess.run([maker, "-quiet", "-sysid", "PSP GAME", "-iso-level", "4", "-o", disc, os.path.join(folder, "disc")], check=True)
            is_whole(read(disc), "disc")
            images.append(open(disc, "rb").read())

        for name in ("cube", "blit"):
            said = read(os.path.join(ROOT, "pspautotests", "demos", name + ".pbp"))
            assert said["kind"] == "package" and said["TITLE"], said

        assert read(write("empty.iso", b""))["kind"] == "unknown"
        assert read(write("notes.txt", b"nothing to play"))["kind"] == "unknown"
        assert read(os.path.join(folder, "missing.iso"))["kind"] == "unknown"

        chance = random.Random(1)
        for number in range(1000):
            data = bytearray(chance.choice(images))
            for _ in range(chance.randrange(1, 40)):
                data[chance.randrange(len(data))] = chance.randrange(256)
            read(write("damaged%d" % (number % 2) + chance.choice((".iso", ".pbp", ".cso")), bytes(data[:chance.randrange(1, len(data))])))
    print("reader: good" if maker else "reader: good, discs not checked")


if __name__ == "__main__":
    main()

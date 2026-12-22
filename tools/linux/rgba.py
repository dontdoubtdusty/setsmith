"""Rewrites the pack's frame layer PNGs as plain RGBA, which libgdiplus reads with transparency."""
import sys
from multiprocessing import Pool
from pathlib import Path
from PIL import Image


def convert(path):
    im = Image.open(path)
    if im.mode != "RGBA":
        im.convert("RGBA").save(path, compress_level=1)


if __name__ == "__main__":
    root = Path(sys.argv[1])
    files = [p for p in root.rglob("*.png") if "744x1039/m15/" in p.as_posix()]
    for folder in "crowns/375", "pts/375 m15", "cards/375 m15 simple":
        files += (root / folder).rglob("*.png")
    with Pool() as pool:
        pool.map(convert, files, chunksize=16)

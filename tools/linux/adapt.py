"""Adjusts copies of the PowerShell tools for Linux. Stops if a script changed and an edit no longer fits."""
import sys
from pathlib import Path

tools, exe = Path(sys.argv[1]), sys.argv[2]


def edit(name, changes):
    path = tools / name
    text = path.read_text(encoding="utf-8-sig")
    for old, new in changes:
        if text.count(old) != 1:
            sys.exit(f"adapt.py: '{old}' is in {name} {text.count(old)} times, expected 1. Update tools/linux/adapt.py.")
        text = text.replace(old, new)
    path.write_text(text, encoding="utf-8")


# .NET file calls do not accept backslashes in paths on Linux.
edit("make-m15-hd.ps1", [
    ("-ReferencedAssemblies System.Drawing ", "-ReferencedAssemblies System.Drawing.Common,System.Drawing.Primitives,System.Runtime.InteropServices "),
    ("Image.FromFile(path)", "Image.FromFile(path.Replace('\\\\','/'))"),
    ("bmp.Save(path,", "bmp.Save(path.Replace('\\\\','/'),"),
])
# Join-Path would turn the template's escaped quotes (\") into slashes.
edit("card.ps1", [
    ('Join-Path $repo "build\\setsmith.com"', f'"{exe}"'),
    ('$env:PATH = "C:\\Windows\\system32;C:\\Windows"', ""),
    ("$template = Join-Path $outDir '{", "$template = $outDir + '/{"),
])

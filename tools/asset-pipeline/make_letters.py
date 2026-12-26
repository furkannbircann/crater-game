"""Cuts the interface's three weights out of the variable font.

    python -I tools/asset-pipeline/make_letters.py <Geologica.ttf> <folder>

The font: https://github.com/monokromskriftforlag/geologisk, SIL Open Font License 1.1. Needs fonttools.
"""
import pathlib
import sys

from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

WEIGHTS = {"Regular": 480, "Bold": 680, "Heavy": 850}

source, folder = sys.argv[1], pathlib.Path(sys.argv[2])
for name, weight in WEIGHTS.items():
    font = instancer.instantiateVariableFont(TTFont(source), {"wght": weight, "SHRP": 100, "CRSV": 0, "slnt": 0})
    path = folder / f"Geologica-{name}.ttf"
    font.save(path)
    missing = [letter for letter in "çğıöşüÇĞİÖŞÜâ%°/:,.∞" if ord(letter) not in font.getBestCmap()]
    print(path.name, path.stat().st_size, "missing:", ascii(missing))

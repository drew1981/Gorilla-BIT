# Genera GorillaBIT/src/core/font_fredoka.h dai contorni di Fredoka (licenza OFL 1.1).
# Uso: python3 tools/gen/make_fredoka.py "Fredoka[wdth,wght].ttf"
import sys
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
f = instantiateVariableFont(TTFont(sys.argv[1]), {"wght": 600, "wdth": 100})
gs, cm, upm = f.getGlyphSet(), f.getBestCmap(), f["head"].unitsPerEm
chars = [chr(c) for c in range(32, 127)] + list("°−–’·àèéìòùÀÈÉÌÒÙäöüç")
pts, ends, gl = [], [], []
for ch in chars:
    if ord(ch) not in cm: print("manca", ch); continue
    n = cm[ord(ch)]
    rec = DecomposingRecordingPen(gs); gs[n].draw(rec)
    pen = TTGlyphPen(None); rec.replay(pen); g = pen.glyph()
    p0, e0 = len(pts), len(ends)
    if g.numberOfContours > 0:
        co, en, fl = g.getCoordinates(None)
        for (x, y), on in zip(co, fl): pts.append((round(x * 1000 / upm), round(-y * 1000 / upm), on & 1))
        ends += [p0 + e for e in en]
    gl.append((ord(ch), round(gs[n].width * 1000 / upm), p0, len(pts) - p0, e0, len(ends) - e0))
gl.sort()
o = open("GorillaBIT/src/core/font_fredoka.h", "w")
o.write("// Generato da tools/gen/make_fredoka.py: contorni di Fredoka SemiBold, 1000 unita' per em, y verso il basso.\n// Fredoka: Copyright The Fredoka Project Authors, SIL Open Font License 1.1 (OFL-Fredoka.txt)\n#pragma once\n#include <stdint.h>\n")
o.write("struct FGlyph { uint16_t code; int16_t adv; uint16_t p0; uint8_t np; uint16_t e0; uint8_t ne; };\n")
o.write("// punti: x*2 + (1 se il punto sta sulla curva), y\nstatic const int16_t FPTS[][2] = {" + ",".join("{%d,%d}" % (x * 2 + on, y) for x, y, on in pts) + "};\n")
o.write("static const uint16_t FENDS[] = {" + ",".join(map(str, ends)) + "};\n")
o.write("static const FGlyph FGLYPHS[] = {" + ",".join("{%d,%d,%d,%d,%d,%d}" % g for g in gl) + "};\n")
print(len(gl), "glifi", len(pts), "punti, max", max(g[3] for g in gl), "byte", len(pts) * 4 + len(ends) * 2 + len(gl) * 10)

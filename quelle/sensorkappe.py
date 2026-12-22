"""Sensorkappe v2 fuer die gedruckte Box v1 (Tim 22.12.): der Gestensensor sitzt AUSSEN vor dem
alten Sensorfenster, Stiftleiste OBEN, Dupont-Stecker stecken im Fenster. Chip unten zwischen den
Loechern, Platine 10 Grad nach oben geneigt. Kappe wird auf die Vorderwand geklebt, Platine mit
2x M3x10 von vorn in die Pfosten (oder Kleber)."""
import math, sys
from pathlib import Path
import cadquery as cq
sys.path.insert(0, str(Path(__file__).parent))
import gehaeuse_v1 as g

TIEFE = 12.0      # Platinenvorderseite (an der Stiftreihe) bis Wand; Rest der Stecker steckt im Fenster
NEIG = 10.0
WAND = 2.0
LUFT = 0.3
PL_B = 15.0       # Platinenbreite (x)
OBEN_RAND, UNTEN_RAND = 2.5, 17.5   # Platine ueber/unter der Stiftreihe (20 lang)
LOCH_Z, LOCH_X = -14.0, 4.5         # Loecher 16,5 vom Stiftende = 14 unter der Stiftreihe
X_A = 12.0                           # Kappe +-12 breit: deckt die Fensteraufweitung
Z_O = 6.0                            # Kappe oben (deckt das Fenster trotz Neigung)
Z_U = -(UNTEN_RAND + LUFT + WAND)
Z_PINS = g.S_ZC + (g.BY/2 + TIEFE + g.S_YC) * math.sin(math.radians(NEIG))   # Steckerachse = Fensterachse


def lage(w):
    return w.rotate((0, 0, 0), (1, 0, 0), -NEIG).translate((0, -g.BY/2 - TIEFE, Z_PINS))


def _zyl(r, y0, y1, x, z):
    return cq.Workplane().add(cq.Solid.makeCylinder(r, y1 - y0, cq.Vector(x, y0, z), cq.Vector(0, 1, 0)))


def kappe():
    k = lage(cq.Workplane().box(2*X_A, 60, Z_O - Z_U, centered=(True, False, False)).translate((0, 0, Z_U)))
    k = k.intersect(cq.Workplane().box(200, 200, 200).translate((0, -g.BY/2 - 100, 0)))
    tasche = cq.Workplane().box(PL_B + 2*LUFT, 1.75, OBEN_RAND + UNTEN_RAND + 2*LUFT, centered=(True, False, False)) \
        .translate((0, -0.01, -UNTEN_RAND - LUFT))
    hohl = cq.Workplane().box(PL_B + 2*LUFT - 2, 80, (Z_O - WAND) - (-UNTEN_RAND - LUFT + 1), centered=(True, False, False)) \
        .translate((0, 1.74, -UNTEN_RAND - LUFT + 1))
    k = k.cut(lage(tasche.union(hohl)))
    for sx in (-1, 1):
        p = _zyl(2.8, 1.74, 10.6, sx*LOCH_X, LOCH_Z)
        st = cq.Workplane().box(2.4, 8.86, LOCH_Z - (-UNTEN_RAND - LUFT), centered=(True, False, False)) \
            .translate((sx*LOCH_X, 1.74, -UNTEN_RAND - LUFT))
        p = p.union(st).cut(_zyl(1.3, 1.0, 11.0, sx*LOCH_X, LOCH_Z))
        k = k.union(lage(p))
    return k


if __name__ == "__main__":
    import tempfile, trimesh, numpy as np
    k = kappe()
    with tempfile.NamedTemporaryFile(suffix=".stl") as f:
        cq.exporters.export(k, f.name, tolerance=0.03, angularTolerance=0.1)
        m = trimesh.load(f.name)
    m.export("/tmp/kappe_box.stl")
    # Drucklage: Vorderseite nach unten
    m.apply_transform(trimesh.transformations.rotation_matrix(math.radians(NEIG), (1, 0, 0)))
    m.apply_transform(trimesh.transformations.rotation_matrix(math.radians(90), (1, 0, 0)))
    m.apply_translation(-m.bounds[0])
    print("koerper", len(m.split(only_watertight=False)), "dicht", m.is_watertight, m.extents.round(1))
    m.export(str(g.OUT / "sensorkappe.stl"))

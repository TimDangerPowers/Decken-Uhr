"""Sensorkappe fuer die gedruckte Box v1: der Gestensensor sitzt AUSSEN vor der Vorderwand
(frei sichtbar, 10 Grad nach oben), die Kabel laufen durch das vorhandene Sensorfenster.
Kappe wird auf die Vorderwand geklebt. Sensor mit 2x M3x10 von vorn in die Pfosten (oder Kleber)."""
import math, sys
from pathlib import Path
import cadquery as cq
sys.path.insert(0, str(Path(__file__).parent))
import gehaeuse_v1 as g

TIEFE = 24.0          # Abstand Platinenvorderseite bis Wand (Mitte): Stiftleiste + Dupont-Stecker
WAND = 2.0
PL_L, PL_B = 20.0, 15.0
U_LOCH, V_LOCH = g.S_LOCH_U, g.S_LOCH_V
X0 = -U_LOCH          # Stiftende der Platine (Chip bei x=0, vor dem Fenster)
LUFT = 0.3


def lage(w, y_front):
    return w.rotate((0, 0, 0), (1, 0, 0), -g.S_NEIG).translate((0, y_front, g.S_ZC))


OBEN = 6.0            # Kappe nach oben verlaengert: deckt das Fenster an der Wand (Neigung!)


def _zyl(r, y0, y1, x, z):
    return cq.Workplane().add(cq.Solid.makeCylinder(r, y1 - y0, cq.Vector(x, y0, z), cq.Vector(0, 1, 0)))


def kappe():
    yf = -g.BY/2 - TIEFE                    # Platinenvorderseite (Mitte) in Box-Koordinaten
    x_a, x_b = X0 - LUFT - WAND - 1.0, 13.5            # rechts weiter: deckt die Fensteraufweitung
    z_u = -(PL_B/2 + LUFT + WAND)
    z_o = PL_B/2 + LUFT + WAND + OBEN
    aussen = cq.Workplane().box(x_b - x_a, 60, z_o - z_u, centered=(False, False, False)).translate((x_a, 0, z_u))
    k = lage(aussen, yf)
    k = k.intersect(cq.Workplane().box(200, 200, 200).translate((0, -g.BY/2 - 100, 0)))
    tasche = cq.Workplane().box(PL_L + 2*LUFT, 1.75, PL_B + 2*LUFT, centered=(False, False, True)).translate((X0 - LUFT, -0.01, 0))
    hohl = cq.Workplane().box(x_b - x_a - 2*WAND, 80, (z_o - WAND) - (z_u + WAND) - 1, centered=(False, False, False)).translate((x_a + WAND, 1.6, z_u + WAND + 1))
    k = k.cut(lage(tasche.union(hohl), yf))
    for sv in (-1, 1):
        p = _zyl(2.8, 1.74, 10.6, 0, sv*V_LOCH)
        # Steg zur Seitenwand (unten) bzw. nach oben ins Gehaeuse, damit der Pfosten haelt
        if sv < 0:
            st = cq.Workplane().box(2.4, 9, (z_u + WAND + 1.5) * -1 - V_LOCH, centered=(True, False, False)).translate((0, 1.74, z_u + WAND - 0.5))
        else:
            st = cq.Workplane().box(2.4, 9, (z_o - WAND + 0.5) - V_LOCH, centered=(True, False, False)).translate((0, 1.74, V_LOCH))
        p = p.union(st).cut(_zyl(1.3, 1.0, 11.0, 0, sv*V_LOCH))
        k = k.union(lage(p, yf))
    return k


if __name__ == "__main__":
    k = kappe()
    import tempfile, trimesh
    with tempfile.NamedTemporaryFile(suffix=".stl") as f:
        cq.exporters.export(k, f.name, tolerance=0.03, angularTolerance=0.1)
        m = trimesh.load(f.name)
    print("koerper", len(m.split(only_watertight=False)), "dicht", m.is_watertight, m.extents.round(1))
    m.export("/tmp/kappe_box.stl")

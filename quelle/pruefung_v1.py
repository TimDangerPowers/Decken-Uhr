"""Virtueller Zusammenbau Gehaeuse v1: prueft die exportierten STL-Netze."""
import sys, math
from pathlib import Path
import numpy as np, trimesh
sys.path.insert(0, str(Path(__file__).parent))
import gehaeuse_v1 as g, gewinde_mesh as gm

D = g.OUT
T = {n: trimesh.load(D / f"{n}.stl") for n in ["linsenhalter", "linsen-distanzring", "linsen-haltering",
     "kontermutter", "esp32-klemmbuegel", "gehaeuse-optikplatte", "gehaeuse-box"]}
for n, m in T.items():
    print(f"{n:22s} koerper={len(m.split(only_watertight=False))} dicht={m.is_watertight} "
          f"masse={np.round(m.extents,1)}")

def ueber(a, b):
    i = gm.schnitt(a, b)
    return 0.0 if i.is_empty else i.volume

def setz(m, phi=0.0, z=0.0):
    m = m.copy()
    m.apply_transform(trimesh.transformations.rotation_matrix(math.radians(phi), (0, 0, 1)))
    m.apply_translation((0, 0, z))
    return m

H, PL, MU = T["linsenhalter"], T["gehaeuse-optikplatte"], T["kontermutter"]
def phase(z_unten, z_nut):
    return (360.0 * (z_unten + g.HALTER_ZAHN_Z0 - z_nut) / g.P) % 360

zelle_mitte = g.HALTER_GEW_L + g.LIPPE + g.RAND + g.LINSEN_LUFT / 2
for hb in (28.0, 36.0, 44.0, 52.0, 60.0):
    eingriff = g.PLATTE_T + g.TURM_H - max(hb, g.TURM_NUT_Z0)
    v = ueber(PL, setz(H, phase(hb, g.TURM_NUT_Z0), hb))
    print(f"Halter unten {hb:4.0f}: Linsenmitte {hb+zelle_mitte-g.PLATTE_T-g.D_HOEHE:5.1f} mm ueber Display, "
          f"Eingriff {eingriff:4.1f} mm, Ueberschneidung Turm {v:.2f} mm3")
hb = 44.0
v = ueber(PL, setz(H, phase(hb, g.TURM_NUT_Z0) + 180, hb))
print(f"Gegenprobe Turm (180 Grad verdreht, muss > 0): {v:.0f} mm3")
zm = g.PLATTE_T + g.TURM_H
hh = setz(H, phase(hb, g.TURM_NUT_Z0), hb)
phm = -phase(hb, zm - g.P)
print("Kontermutter x Halter:", round(ueber(setz(MU, phm, zm), setz(H, 0, hb)), 2), "mm3")
print("Gegenprobe Mutter (muss > 0):", round(ueber(setz(MU, phm + 180, zm), setz(H, 0, hb)), 0), "mm3")
# Halter ist im Netz bei phi=0 platziert: Mutter-Phase relativ dazu
a = math.radians(g.NEIG); z0 = g.H_VORN + g.BY/2 * math.tan(a)
pl = PL.copy()
pl.apply_transform(trimesh.transformations.rotation_matrix(a, (1, 0, 0)))
pl.apply_translation((0, 0, z0))
i = gm.schnitt(pl, T["gehaeuse-box"])
print("Platte x Box:", round(i.volume, 2) if not i.is_empty else 0, "mm3", "" if i.is_empty else np.round(i.bounds, 1).tolist())

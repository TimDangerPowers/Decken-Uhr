"""Fokus-Teststand fuer die Decken-Uhr (CadQuery).
Grundplatte mit Display-Rahmen, zwei Seitenwaende mit Nuten alle 4 mm,
eine Ablage mit Zentrierring fuer die nackte Linse (70 mm) und zwei Distanzringe (1 und 2 mm)
fuer Zwischenstufen. Alles ohne Stuetzen druckbar.
"""
import cadquery as cq
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "druck"

# --- Maße ---
BASE_W, BASE_D, BASE_T = 126.0, 70.0, 3.0
DISP_W, DISP_D = 45.0, 31.0          # Waveshare 1.3": 45 x 31 mm (Datenblatt, noch nachmessen)
DISP_CLR = 0.8                       # Spiel rundum
RIM_T, RIM_H = 2.0, 2.0
WALL_IN = 84.0                       # lichte Weite zwischen den Waenden
WALL_T, WALL_D, WALL_H = 6.0, 50.0, 118.0
NUT_D, NUT_H, PITCH = 1.6, 2.2, 4.0
NUT_Z0, NUT_Z1 = 30.0, 110.0         # Nut-Unterkante ueber Grundplatten-Oberseite
TRAY_T = 1.8
TRAY_CLR = 0.3                       # Spiel in der Nut (seitlich)
HOLE = 58.0
LENS_D = 70.0
TRAY_DEPTH = 80.0                    # ragt vorn/hinten ueber die Waende hinaus, traegt den Ring                        # nackte Linse, gemessen 14.12.
HOLE_DX, HOLE_DY = 40.0, 26.0     # Display-Befestigung (Waveshare-Zeichnung)
SCREW_D, HEAD_D, HEAD_T = 3.0, 5.6, 1.6   # passt fuer M2 und M2,5

def base():
    b = cq.Workplane("XY").box(BASE_W, BASE_D, BASE_T, centered=(True, True, False))
    # Display-Rahmen
    ow, od = DISP_W + 2*DISP_CLR + 2*RIM_T, DISP_D + 2*DISP_CLR + 2*RIM_T
    rim = (cq.Workplane("XY").workplane(offset=BASE_T).rect(ow, od).extrude(RIM_H)
           .faces(">Z").workplane().rect(DISP_W + 2*DISP_CLR, DISP_D + 2*DISP_CLR).cutThruAll())
    # Kabelausgaenge an beiden kurzen Seiten (Stecker-Position noch unbekannt)
    for sx in (-1, 1):
        rim = rim.cut(cq.Workplane("XY").box(RIM_T*3, 18, RIM_H*3).translate((sx*ow/2, 0, BASE_T+RIM_H/2)))
    b = b.union(rim)
    # Schraubloecher fuer die Messing-Abstandshalter des Displays (Lochabstand 40 x 26 mm),
    # von unten verschrauben; Senkung fuer den Schraubenkopf an der Unterseite
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = sx * HOLE_DX / 2, sy * HOLE_DY / 2
            b = b.cut(cq.Workplane("XY").circle(SCREW_D / 2).extrude(BASE_T + 1).translate((x, y, -0.5)))
            b = b.cut(cq.Workplane("XY").circle(HEAD_D / 2).extrude(HEAD_T + 0.5).translate((x, y, -0.5)))
    # Seitenwaende
    for sx in (-1, 1):
        x = sx * (WALL_IN/2 + WALL_T/2)
        w = cq.Workplane("XY").box(WALL_T, WALL_D, WALL_H).translate((x, 0, BASE_T + WALL_H/2))
        # Nuten auf der Innenseite
        z = NUT_Z0
        while z <= NUT_Z1 + 1e-6:
            nx = sx * (WALL_IN/2 + NUT_D/2)
            w = w.cut(cq.Workplane("XY").box(NUT_D + 0.01, WALL_D + 2, NUT_H)
                      .translate((nx, 0, BASE_T + z + NUT_H/2)))
            z += PITCH
        b = b.union(w)
        # Stuetzrippen aussen (vorn und hinten)
        for sy in (-1, 1):
            rib = (cq.Workplane("XZ").polyline([(0, 0), (12, 0), (0, 60)]).close().extrude(3)
                   .translate((0, 1.5, 0)))
            if sx < 0:
                rib = rib.mirror("YZ")
            rib = rib.translate((sx*(WALL_IN/2 + WALL_T), sy*(WALL_D/2 - 1.5), BASE_T))
            b = b.union(rib)
    # Hoehenmarken aussen an der rechten Wand: Kerbe alle 4 mm, laengere alle 20 mm
    xo = WALL_IN/2 + WALL_T
    z = NUT_Z0
    while z <= NUT_Z1 + 1e-6:
        L = 8 if int(round(z)) % 20 == 10 else 4
        b = b.cut(cq.Workplane("XY").box(1.2, L, 0.8).translate((xo - 0.5, -WALL_D/2 + L/2 + 3, BASE_T + z + NUT_H/2)))
        z += PITCH
    return b

def tray():
    w = WALL_IN + 2*NUT_D - 2*TRAY_CLR
    t = (cq.Workplane("XY").box(w, TRAY_DEPTH, TRAY_T, centered=(True, True, False))
         .faces(">Z").workplane().hole(HOLE))
    # Zentrierring fuer die nackte Linse (Ø 70 mm gemessen): Linse liegt innen auf der Ablage
    ring = (cq.Workplane("XY").circle(LENS_D/2 + 0.3 + 1.6).circle(LENS_D/2 + 0.3).extrude(1.5)
            .translate((0, 0, TRAY_T)))
    t = t.union(ring)
    return t

def shim(h):
    return (cq.Workplane("XY").circle(LENS_D/2 - 0.2).circle(HOLE/2 + 1).extrude(h))   # passt in den Zentrierring

def main():
    OUT.mkdir(exist_ok=True)
    parts = {"teststand-basis": base(), "teststand-ablage": tray(),
             "teststand-ring-1mm": shim(1.0), "teststand-ring-2mm": shim(2.0)}
    for n, p in parts.items():
        cq.exporters.export(p, str(OUT / f"{n}.stl"), tolerance=0.05, angularTolerance=0.1)
        bb = p.val().BoundingBox()
        print(n, round(bb.xlen,1), round(bb.ylen,1), round(bb.zlen,1))

if __name__ == "__main__":
    main()

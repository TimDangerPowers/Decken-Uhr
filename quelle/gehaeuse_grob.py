"""Grobes Gehaeuse (Konzept, noch NICHT zum Drucken): Unterteil + Deckel mit Fokus-Tubus.
Maße sind Annahmen und werden nach dem Fokus-Test angepasst."""
import cadquery as cq
from pathlib import Path
OUT = Path(__file__).resolve().parent.parent / "bilder"

BW, BD, BH, WT = 100.0, 92.0, 26.0, 2.4      # Unterteil
RING_D = 75.0                                # Lupe mit Ring (Annahme)
FOKUS = 64.0                                 # Display -> Linsenmitte (Annahme, 4x-Lupe)
SOCK_H = 34.0
SLEEVE_H = 45.0

def unterteil():
    u = cq.Workplane("XY").box(BW, BD, BH, centered=(True, True, False)).edges("|Z").fillet(8)
    u = u.faces(">Z").shell(-WT)
    # USB-Ausgang hinten, Buzzer-Loecher seitlich
    u = u.cut(cq.Workplane("XY").box(14, 10, 8).translate((0, BD/2, 6)))
    for i in range(3):
        u = u.cut(cq.Workplane("YZ").circle(1.2).extrude(10).translate((BW/2-5, -20 + i*5, 12)))
    return u

def deckel():
    d = (cq.Workplane("XY").box(BW, BD, 3, centered=(True, True, False)).edges("|Z").fillet(8)
         .translate((0, 0, BH)))
    sock = cq.Workplane("XY").circle(RING_D/2 + 5).circle(RING_D/2 + 1.2).extrude(SOCK_H).translate((0, 0, BH))
    d = d.union(sock).cut(cq.Workplane("XY").circle(RING_D/2 + 1.2).extrude(5).translate((0, 0, BH - 1)))
    # Klemmschraube (M3) seitlich am Tubus
    d = d.union(cq.Workplane("YZ").circle(4).extrude(6).translate((RING_D/2 + 4, 0, BH + SOCK_H - 8)))
    # Sensor-Kapsel vorn rechts, 20 Grad zum Bett geneigt
    pod = (cq.Workplane("XY").box(20, 20, 12).edges("|Z").fillet(4)
           .faces(">Z").workplane().rect(7, 7).cutBlind(-3)
           .rotate((0, 0, 0), (1, 0, 0), -20).translate((BW/2 - 14, -BD/2 + 14, BH + 7)))
    return d.union(pod)

def huelse():
    z0 = BH + SOCK_H - 18   # steckt 18 mm im Sockel, zum Scharfstellen verschiebbar
    s = cq.Workplane("XY").circle(RING_D/2 + 0.9).circle(RING_D/2 - 3).extrude(SLEEVE_H).translate((0, 0, z0))
    ring = cq.Workplane("XY").circle(RING_D/2 + 0.9).circle(RING_D/2 - 4).extrude(3).translate((0, 0, z0 + SLEEVE_H))
    return s.union(ring), z0

if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    h, z0 = huelse()
    for n, p in {"u": unterteil(), "d": deckel(), "h": h}.items():
        cq.exporters.export(p, f"/tmp/grob_{n}.stl", tolerance=0.1, angularTolerance=0.2)
    print("Hoehe gesamt", round(z0 + SLEEVE_H + 3, 1))

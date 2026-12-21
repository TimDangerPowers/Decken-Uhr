"""Decken-Uhr Gehaeuse v1 (CadQuery).

Teile (alle ohne Stuetzen druckbar, Lage wie exportiert):
  gehaeuse-box.stl        Grundbox mit schraeger Oberseite (15 Grad zum Raum), ESP32, Buzzer, Gestensensor
  gehaeuse-optikplatte.stl  Deckel der Box: Display von unten verschraubt + Gewindeturm
  linsenhalter.stl        Rohr mit Aussengewinde, oben die Linsenkammer (70er unten, 75er oben)
  linsen-distanzring.stl  haelt die 70er Linse unten und traegt die 75er
  linsen-haltering.stl    oben aufgeschraubt (3x M3x8), klemmt beide Linsen
  kontermutter.stl        auf dem Linsenhalter, sichert die Schaerfe

Masse aus Tims Messungen (14.-21.12.2026):
  Linsen D70 und D75, Rand je ca. 3,5 mm, Abstand der Raender ca. 9 mm (Linsen gewoelbt)
  Display-Oberflaeche bis Linsenmitte scharf bei ca. 92 mm
  Display Waveshare 1,3": Platine 45x31, Loecher 40x26, Messing-Abstandshalter, Gesamthoehe 8,9
"""
import math
import cadquery as cq
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "druck"
OUT.mkdir(exist_ok=True)

# ---------------- Gewinde ----------------
P, T_DEPTH, T_ROOT, T_CREST = 2.5, 0.9, 2.2, 0.4      # Steigung 2,5 mm: 1 Umdrehung = 2,5 mm
SPIEL = 0.35                                          # radiales Spiel Innen-/Aussengewinde


# Gewinde werden NICHT in CadQuery gemacht (OpenCascade verliert bei langen Wendeln
# still Koerper), sondern als Netz in gewinde_mesh.py und mit manifold3d verrechnet.
def zahn_profil(r):
    """Aussengewinde-Zahn: ragt von r um T_DEPTH nach aussen (r-z, dz um die Zahnmitte)."""
    return [(r - 0.3, -T_ROOT/2 + 0.05), (r, -T_ROOT/2), (r + T_DEPTH, -T_CREST/2),
            (r + T_DEPTH, T_CREST/2), (r, T_ROOT/2), (r - 0.3, T_ROOT/2 - 0.05)]


def nut_profil():
    """Innengewinde-Nut: Zahn plus Spiel. Bohrung hat Radius R_GEW + SPIEL."""
    rc = R_GEW + SPIEL
    return [(rc - 0.3, -1.2), (rc + T_DEPTH, -0.35), (rc + T_DEPTH, 0.35), (rc - 0.3, 1.2)]


HALTER_ZAHN_Z0, HALTER_ZAHN_H = 2.0, 44.0     # Zahnmitte von/bis (Halter-Koordinaten)


# ---------------- Optik ----------------
R_GEW = 42.0                    # Kernradius Aussengewinde Linsenhalter
R_TURM_IN = R_GEW + T_DEPTH + SPIEL          # Bohrung Turm (Zahngrund innen)
TURM_WAND = 3.2
R_TURM_OUT = R_TURM_IN + TURM_WAND
TURM_H = 74.0                   # ueber Plattenoberseite
TURM_GEW_Z0 = 22.0              # ab hier Innengewinde (darunter frei fuer Display + Kabel)

L70, L75, RAND = 70.0, 75.0, 3.5
LINSEN_LUFT = 9.0               # Abstand der Linsenraender (Woelbung)
HALTER_GEW_L = 50.0             # Gewindelaenge Linsenhalter
LIPPE = 2.0
ZELLE_R = 47.0                  # Aussenradius Linsenkammer (Griff)
ZELLE_H = LIPPE + RAND + LINSEN_LUFT + RAND + 0.1     # 18,1
SCHRAUB_R = 43.6                # Lochkreis Haltering
KONTER_H = 6.0

# ---------------- Box ----------------
NEIG = 15.0                     # Grad, Optik kippt zum Raum (-Y)
BX, BY = 130.0, 130.0
WAND, BODEN = 3.0, 3.0
H_VORN = 42.0
H_HINTEN = H_VORN + BY * math.tan(math.radians(NEIG))
PLATTE_T = 4.0
PLATTE_L = BY / math.cos(math.radians(NEIG))
DOM_D, DOM_LOCH = 9.0, 2.6     # M3 selbstschneidend
DOM_POS = [(sx * (BX/2 - WAND - 3.5), sy * (BY/2 - WAND - 3.5)) for sx in (-1, 1) for sy in (-1, 1)]

# Display (Waveshare 1,3")
D_W, D_D, D_LX, D_LY = 45.0, 31.0, 40.0, 26.0
D_SCREEN_OFF = 1.9              # Bildmitte liegt 1,9 mm vom Platinenmitte weg (weg vom Stecker)
SAEULE_H = 6.0                  # Kunststoffsaeulen fuer das Display (statt Messinghalter)
D_HOEHE = SAEULE_H + 3.5        # Displayoberflaeche ueber Plattenoberseite (Platine + Glas ca. 3,5)


def linsenhalter():
    rohr = cq.Workplane().circle(R_GEW).circle(33.0).extrude(HALTER_GEW_L)
    # Gewindeanfang unten anfasen, damit es leicht greift
    rohr = rohr.cut(cq.Workplane().circle(R_GEW + 3).circle(R_GEW - 0.2).extrude(1.0))
    z0 = HALTER_GEW_L
    zelle = cq.Workplane().circle(ZELLE_R).extrude(ZELLE_H).translate((0, 0, z0))
    zelle = zelle.cut(cq.Workplane().circle(32.0).extrude(LIPPE + 0.01).translate((0, 0, z0 - 0.005)))
    zelle = zelle.cut(cq.Workplane().circle(L70/2 + 0.35).extrude(RAND + LINSEN_LUFT).translate((0, 0, z0 + LIPPE)))
    zelle = zelle.cut(cq.Workplane().circle(L75/2 + 0.35).extrude(RAND + 0.2).translate((0, 0, z0 + LIPPE + RAND + LINSEN_LUFT)))
    # Griffrillen aussen (halbrunde Rillen, senkrecht)
    for i in range(36):
        a = math.radians(i * 10)
        zelle = zelle.cut(cq.Workplane().circle(1.3).extrude(ZELLE_H - 4)
                          .translate((ZELLE_R*math.cos(a), ZELLE_R*math.sin(a), z0 + 2)))
    for i in range(3):
        a = math.radians(90 + i * 120)
        zelle = zelle.cut(cq.Workplane().circle(1.25).extrude(10).translate((SCHRAUB_R*math.cos(a), SCHRAUB_R*math.sin(a), z0 + ZELLE_H - 10)))
    # Kammer innen: Rohr bis zur Lippe offen halten
    h = rohr.union(zelle)
    return h


def distanzring():
    return cq.Workplane().circle(L70/2 - 0.1).circle(32.5).extrude(LINSEN_LUFT)


def haltering():
    r = cq.Workplane().circle(ZELLE_R).circle(L75/2 - 2.0).extrude(2.0)
    for i in range(3):
        a = math.radians(90 + i * 120)
        r = r.cut(cq.Workplane().circle(1.7).extrude(3).translate((SCHRAUB_R*math.cos(a), SCHRAUB_R*math.sin(a), -0.5)))
    return r


def klemmbuegel():
    """Klemmt ein Ende der ESP32-Platine (2 Stueck drucken), M3x10 in die Saeule."""
    E_B = 28.3
    k = cq.Workplane().box(E_B + 12 + 7, 7, 3).translate((0, 0, 1.5))
    for sx in (-1, 1):
        k = k.cut(cq.Workplane().circle(1.7).extrude(5).translate((sx*(E_B/2 + 6), 0, -1)))
    # Aussparung fuer den Zentrierstift ueber den Platinenloechern
    for sx in (-1, 1):
        k = k.cut(cq.Workplane().circle(1.6).extrude(1.2).translate((sx*(E_B/2 - 2.4), 0, -0.01)))
    return k


def kontermutter():
    rc = R_GEW + SPIEL
    return cq.Workplane().polygon(8, 2 * (rc + T_DEPTH + 5.0)).extrude(KONTER_H).cut(cq.Workplane().circle(rc).extrude(KONTER_H))


def optikplatte():
    p = cq.Workplane().box(BX, PLATTE_L, PLATTE_T, centered=(True, True, False))
    # kein Zentrierrand nach unten: die Platte liegt flach auf dem Druckbett (ohne Stuetzen),
    # ausgerichtet wird sie ueber die 4 Schrauben in den Domen
    # Turm
    turm = cq.Workplane().circle(R_TURM_OUT).circle(R_GEW + SPIEL).extrude(TURM_H).translate((0, 0, PLATTE_T))
    # unterhalb des Gewindes weiter offen (Display, Kabel)
    turm = turm.cut(cq.Workplane().circle(R_TURM_IN).extrude(TURM_GEW_Z0 - 2).translate((0, 0, PLATTE_T)))
    p = p.union(turm)
    # unteres Turmende innen: Kegel statt Kante (Lichtfalle + druckbar)
    # Display: Bildmitte auf Turmachse, Stecker links (-X)
    # Ohne Messing-Abstandshalter: 4 Kunststoffsaeulen, das Display wird von OBEN mit den
    # kleinen M2-Schrauben vom Display direkt in die Saeulen geschraubt (Loch 1,6 = M2 schneidet
    # sich selbst ein). 6 mm hoch: darunter ist Platz fuer den Stecker hinten am Display.
    px = D_SCREEN_OFF * -1
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = px + sx * D_LX/2, sy * D_LY/2
            p = p.union(cq.Workplane().circle(2.75).extrude(SAEULE_H).translate((x, y, PLATTE_T - 0.5)))
            p = p.cut(cq.Workplane().circle(0.8).extrude(SAEULE_H).translate((x, y, PLATTE_T + 0.6)))
    # Kabeldurchfuehrung neben dem Stecker
    p = p.cut(cq.Workplane().box(9, 20, 20).translate((px - D_W/2 - 7.5, 0, 0)))
    # Schrauben zur Box (Lochpositionen in Plattenkoordinaten)
    for (x, y) in DOM_POS:
        yp = y / math.cos(math.radians(NEIG))
        p = p.cut(cq.Workplane().circle(1.7).extrude(PLATTE_T + 2).translate((x, yp, -1)))
        p = p.cut(cq.Workplane().circle(3.2).extrude(2).translate((x, yp, PLATTE_T - 1.6)))
    return p


def box():
    # Seitenprofil (Y,Z) mit schraeger Oberkante, in X extrudiert
    prof = [(-BY/2, 0), (BY/2, 0), (BY/2, H_HINTEN), (-BY/2, H_VORN)]
    b = cq.Workplane("YZ").polyline(prof).close().extrude(BX).translate((-BX/2, 0, 0))
    innen = [(-BY/2 + WAND, BODEN), (BY/2 - WAND, BODEN), (BY/2 - WAND, H_HINTEN + 5), (-BY/2 + WAND, H_VORN + 5)]
    b = b.cut(cq.Workplane("YZ").polyline(innen).close().extrude(BX - 2*WAND).translate((-BX/2 + WAND, 0, 0)))
    def oben(y):
        return H_VORN + (y + BY/2) * math.tan(math.radians(NEIG))
    # Schraubdome bis unter die Platte (Oberkante schraeg)
    for (x, y) in DOM_POS:
        d = cq.Workplane().circle(DOM_D/2).extrude(H_HINTEN).translate((x, y, 0))
        d = d.intersect(cq.Workplane("YZ").polyline(prof).close().extrude(BX).translate((-BX/2, 0, 0)))
        # Dom endet 3 mm unter der Oberkante: dort liegt der Zentrierrand der Platte nicht auf
        d = d.cut(cq.Workplane().circle(DOM_LOCH/2).extrude(H_HINTEN).translate((x, y, BODEN + 4)))
        b = b.union(d)
    # ---- ESP32 DevKit 38 Pin (Tims Foto 21.12.: ca. 52 x 28,3 mm, 4 Eckloecher) ----
    # Platine liegt UMGEDREHT (Bauteile nach unten, Stiftleisten nach oben), damit die
    # Dupont-Stecker von oben aufgesteckt werden. USB zeigt nach hinten.
    # 4 Pfosten mit Zentrierstift (Spiel fuer Masstoleranz), 2 Klemmbuegel an den Enden.
    E_L, E_B, E_LOCH = 52.0, 28.3, 2.4          # Lochmitte 2,4 mm vom Rand
    ex, ey = 30.0, BY/2 - WAND - 4 - E_L/2       # USB-Ende 4 mm vor der Rueckwand
    PF_H = 7.0                                   # Bauteile (Modul 3,5 mm, USB 3 mm) passen darunter
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = ex + sx*(E_B/2 - E_LOCH), ey + sy*(E_L/2 - E_LOCH)
            b = b.union(cq.Workplane().circle(3.0).extrude(PF_H).translate((x, y, BODEN)))
            b = b.union(cq.Workplane().circle(1.0).extrude(2.2).translate((x, y, BODEN + PF_H)))
    # Saeulen fuer die Klemmbuegel (je eine links/rechts an beiden Enden)
    for sy in (-1, 1):
        for sx in (-1, 1):
            x, y = ex + sx*(E_B/2 + 6), ey + sy*(E_L/2 - E_LOCH)
            s_ = cq.Workplane().box(7, 7, PF_H + 1.6).translate((x, y, BODEN + (PF_H + 1.6)/2))
            s_ = s_.cut(cq.Workplane().circle(1.25).extrude(10).translate((x, y, BODEN + 1)))
            b = b.union(s_)
    # USB-Oeffnung hinten (Micro-USB unten an der umgedrehten Platine)
    b = b.cut(cq.Workplane().box(14, 10, 10).translate((ex, BY/2 - WAND/2, BODEN + PF_H - 2)))
    # ---- Buzzer (Grove 20x20) links hinten, Schalloecher seitlich ----
    bx0, by0 = -BX/2 + WAND + 15.5, 25.0
    # Rahmen 4 mm hoch: Platine liegt darin, mit einem Tropfen Heisskleber fixiert
    # (Laschen mit Schraube ging nicht: M3x10 waere unten durch den Boden gekommen)
    tasche = cq.Workplane().rect(26, 26).rect(20.8, 20.8).extrude(4.0).translate((bx0, by0, BODEN))
    tasche = tasche.cut(cq.Workplane().box(8, 30, 5).translate((bx0, by0 + 13, BODEN + 2.5)))   # Kabelseite offen
    b = b.union(tasche)
    for i in range(3):
        for j in range(3):
            b = b.cut(cq.Workplane("YZ").circle(1.4).extrude(6).translate((-BX/2 - 1, by0 - 6 + i*6, BODEN + 8 + j*6)))
    # ---- Gestensensor GY-PAJ7620 vorn, 10 Grad nach oben ----
    # Platine 20 x 15 (Tim 21.12.: 15 breit, Lochabstand ca. 9). Stifte an einem kurzen Ende,
    # am anderen Ende 2 Loecher mit dem Sensorchip dazwischen.
    # Die Platine liegt von innen an einem dicken Block hinter der Vorderwand und wird von
    # hinten mit 2 x M3x10 durch ihre Loecher in den Block geschraubt. Sensor schaut durchs Fenster.
    b = b.union(sensorblock())
    b = b.cut(sensorschnitt())
    return b


S_ZC, S_YC, S_NEIG = BODEN + 20.0, -52.5, 10.0   # Sensormitte, Anlageflaeche, Neigung
S_L, S_B, S_LOCH_U, S_LOCH_V = 20.0, 15.0, 16.5, 4.5   # Platine; Loecher 16,5 vom Stiftende, +-4,5


def _sensor_lage(w):
    """lokale Koordinaten: Anlageflaeche y=0, Platine dahinter (+y), Sensor bei x=0,z=0."""
    return w.rotate((0, 0, 0), (1, 0, 0), -S_NEIG).translate((0, S_YC, S_ZC))


def sensorblock():
    x0 = -S_LOCH_U - 4.0                       # Stiftende der Platine liegt bei x = -S_LOCH_U
    blk = cq.Workplane().box(S_L + 20, 16, 20, centered=(False, False, True)).translate((x0 - 3, -16, 0))
    blk = _sensor_lage(blk)
    # Stuetze bis zum Boden (kein Ueberhang)
    unten = S_ZC - 10 * math.cos(math.radians(S_NEIG)) + 0.5
    st = cq.Workplane().box(S_L + 20, 13, unten - BODEN + 0.1, centered=(False, False, False)).translate((x0 - 3, -BY/2 + 1, BODEN - 0.05))
    # nichts darf vorn aus der Wand ragen
    return blk.union(st).intersect(cq.Workplane().box(BX - 1, BY - 0.02, 200).translate((0, 0, 100)))


def sensorschnitt():
    x0 = -S_LOCH_U
    # flache Aussparung 1,5 mm (Loetstellen, Bauteile), nur Polster um die Loecher bleiben
    frei = cq.Workplane().box(S_L + 2, 1.5, S_B + 1, centered=(False, False, True)).translate((x0 - 1, -1.5, 0))
    for sv in (-1, 1):
        frei = frei.cut(cq.Workplane("XZ").circle(2.5).extrude(2).translate((0, 0.2, sv * S_LOCH_V)))
    # tiefere Tasche fuer die kurzen Stiftenden + Loetstellen vorn an der Stiftreihe
    frei = frei.union(cq.Workplane().box(7, 4, S_B + 1, centered=(False, False, True)).translate((x0 - 1, -4, 0)))
    # Schraubloecher M3 (Kernloch 2,6), 9,5 tief
    loch = None
    for sv in (-1, 1):
        c = cq.Workplane("XZ").circle(1.3).extrude(9.5).translate((0, 0.1, sv * S_LOCH_V))
        loch = c if loch is None else loch.union(c)
    # Fenster, waagerecht weit aufgehend (Sichtfeld), senkrecht zwischen den Loechern
    w0 = cq.Wire.makePolygon([cq.Vector(x, -1.4, z) for x, z in ((-3.5, -1.8), (3.5, -1.8), (3.5, 1.8), (-3.5, 1.8))], close=True)
    w1 = cq.Wire.makePolygon([cq.Vector(x, -16.0, z) for x, z in ((-12, -3.9), (12, -3.9), (12, 3.9), (-12, 3.9))], close=True)
    fenster = cq.Workplane().add(cq.Solid.makeLoft([w0, w1], True))
    return _sensor_lage(frei.union(loch).union(fenster))


TURM_NUT_Z0 = PLATTE_T + TURM_GEW_Z0          # Nutmitte beginnt hier (Platten-Koordinaten)


def netze():
    """Alle Teile als trimesh-Netze, Gewinde eingerechnet."""
    import tempfile, trimesh
    import gewinde_mesh as gm
    def tri(w):
        with tempfile.NamedTemporaryFile(suffix=".stl") as f:
            cq.exporters.export(w, f.name, tolerance=0.03, angularTolerance=0.1)
            return trimesh.load(f.name)
    n = {}
    h = tri(linsenhalter())
    n["linsenhalter"] = gm.vereinigen(h, gm.wendel(zahn_profil(R_GEW), P, HALTER_ZAHN_Z0, HALTER_ZAHN_H))
    m = tri(kontermutter())
    n["kontermutter"] = gm.abziehen(m, gm.wendel(nut_profil(), P, -P, KONTER_H + 2*P))
    pl = tri(optikplatte())
    n["gehaeuse-optikplatte"] = gm.abziehen(pl, gm.wendel(nut_profil(), P, TURM_NUT_Z0, TURM_H - TURM_GEW_Z0 + 2*P))
    for k, f in (("linsen-distanzring", distanzring), ("linsen-haltering", haltering),
                 ("esp32-klemmbuegel", klemmbuegel), ("gehaeuse-box", box)):
        n[k] = tri(f())
    return n


if __name__ == "__main__":
    for k, m in netze().items():
        m.export(str(OUT / f"{k}.stl"))
        print(k, "koerper", len(m.split(only_watertight=False)), "dicht", m.is_watertight)

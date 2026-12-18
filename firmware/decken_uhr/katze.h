// katze.h  -  Katzen-Animation fuer die Decken-Uhr
// Zeichnet nur ueber eine kleine Maler-Schnittstelle (Kreisscheibe + Dreieck),
// damit derselbe Code auf dem ESP32 und fuer die Vorschau am PC laeuft.
// Koordinaten: logisches Bild 240x240, so wie es an der Decke erscheint.
#pragma once
#include <math.h>
#include <stdint.h>

struct Maler {
  virtual void scheibe(float x, float y, float r, uint16_t farbe) = 0;
  virtual void dreieck(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t farbe) = 0;
  virtual ~Maler() {}
};

enum KatzenModus { K_SCHLAF, K_BALD, K_AUFWACHEN, K_WACH };

namespace katze {

static const float PI_F = 3.14159265f;
static const float STRICH = 1.6f;   // Strichradius in Pixeln

inline uint16_t dimmen(uint16_t c, float f) {   // RGB565 abdunkeln, f = 0..1
  if (f <= 0) return 0;
  if (f > 1) f = 1;
  uint16_t r = ((c >> 11) & 0x1F) * f, g = ((c >> 5) & 0x3F) * f, b = (c & 0x1F) * f;
  return (r << 11) | (g << 5) | b;
}

inline void linie(Maler& m, float x0, float y0, float x1, float y1, uint16_t c, float r = STRICH) {
  float d = hypotf(x1 - x0, y1 - y0);
  int n = (int)(d / 0.8f) + 1;
  for (int i = 0; i <= n; i++) {
    float t = (float)i / n;
    m.scheibe(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, r, c);
  }
}
// Ellipsenbogen von a0 bis a1 (Grad, 0 = rechts, 90 = unten)
inline void bogen(Maler& m, float cx, float cy, float rx, float ry, float a0, float a1, uint16_t c, float r = STRICH) {
  float umfang = (fabsf(a1 - a0) / 360.0f) * 2 * PI_F * fmaxf(rx, ry);
  int n = (int)(umfang / 0.8f) + 2;
  for (int i = 0; i <= n; i++) {
    float a = (a0 + (a1 - a0) * i / n) * PI_F / 180.0f;
    m.scheibe(cx + cosf(a) * rx, cy + sinf(a) * ry, r, c);
  }
}
inline void ellipseVoll(Maler& m, float cx, float cy, float rx, float ry, uint16_t c) {
  // gefuellt aus Scheiben (klein genug fuer Pfoten, Augen und zum Freiraeumen)
  for (float y = -ry; y <= ry; y += 0.8f) {
    float w = rx * sqrtf(fmaxf(0, 1 - (y * y) / (ry * ry)));
    for (float x = -w; x <= w; x += 0.8f) m.scheibe(cx + x, cy + y, 0.6f, c);
  }
}
// quadratische Bezier-Kurve als Strich
inline void kurve(Maler& m, float x0, float y0, float cx, float cy, float x1, float y1, uint16_t c, float r = STRICH) {
  float lx = x0, ly = y0;
  for (int i = 1; i <= 24; i++) {
    float t = i / 24.0f, u = 1 - t;
    float x = u * u * x0 + 2 * u * t * cx + t * t * x1;
    float y = u * u * y0 + 2 * u * t * cy + t * t * y1;
    linie(m, lx, ly, x, y, c, r);
    lx = x; ly = y;
  }
}
inline void ohr(Maler& m, float bx0, float by0, float sx, float sy, float bx1, float by1, uint16_t c) {
  m.dreieck(bx0, by0, sx, sy, bx1, by1, 0);   // innen frei
  linie(m, bx0, by0, sx, sy, c);
  linie(m, sx, sy, bx1, by1, c);
}
// kleines "z" (Groesse s, Helligkeit f)
inline void zett(Maler& m, float x, float y, float s, uint16_t c, float f) {
  uint16_t cc = dimmen(c, f);
  float r = 1.1f;
  linie(m, x, y, x + s, y, cc, r);
  linie(m, x + s, y, x, y + s, cc, r);
  linie(m, x, y + s, x + s, y + s, cc, r);
}

// ---------- Posen ----------
// liegend, eingerollt, Kopf links. augenAuf 0..1, ohrZucken 0..1, atem = Phase in Sekunden
inline void liegend(Maler& m, float ox, float oy, float t, uint16_t c, float augenAuf, float ohrZucken) {
  float atem = 1.0f + 0.05f * sinf(t * 2 * PI_F / 4.0f);       // ein Atemzug alle 4 s
  float kx = ox - 34, ky = oy + 6;                               // Kopf
  // Koerper
  bogen(m, ox + 8, oy + 2, 42, 22 * atem, 0, 360, c);
  // Schwanz legt sich vorne um den Koerper
  kurve(m, ox + 48, oy + 8, ox + 46, oy + 34, ox + 2, oy + 27, c);
  kurve(m, ox + 2, oy + 27, ox - 14, oy + 26, ox - 18, oy + 20, c);
  // Vorderpfote unter dem Kinn
  ellipseVoll(m, kx + 14, ky + 15, 8, 4.5f, 0);
  bogen(m, kx + 14, ky + 15, 8, 4.5f, 180, 360 + 180, c);
  // Kopf freiraeumen und zeichnen
  ellipseVoll(m, kx, ky, 17, 15, 0);
  bogen(m, kx, ky, 17, 15, 0, 360, c);
  float z = ohrZucken * 4;
  ohr(m, kx - 14, ky - 6, kx - 13 - z, ky - 24 + z, kx - 4, ky - 13, c);
  ohr(m, kx + 1, ky - 14, kx + 9, ky - 27, kx + 13, ky - 9, c);
  // Augen
  for (int s = -1; s <= 1; s += 2) {
    float ax = kx + s * 6.5f, ay = ky + 1;
    if (augenAuf < 0.2f) bogen(m, ax, ay, 3.2f, 2.2f, 10, 170, c, 1.1f);   // geschlossen: kleiner Bogen
    else ellipseVoll(m, ax, ay, 2.2f, 3.0f * augenAuf, c);
  }
  m.dreieck(kx - 1.8f, ky + 6, kx + 1.8f, ky + 6, kx, ky + 8, c);         // Nase
}

// sitzend, schaut nach vorn. blinzeln 0..1 (1 = zu), schwanzWinkel in Grad, putzen 0..1
inline void sitzend(Maler& m, float ox, float oy, float t, uint16_t c, float blinzeln, float schwanzWinkel, float putzen) {
  float kx = ox, ky = oy - 30;
  // Schwanz (hinter dem Koerper, nach rechts und oben)
  float a = (-60 + schwanzWinkel) * PI_F / 180.0f;
  float sx = ox + 26, sy = oy + 28;
  float ex = sx + 22 + cosf(a) * 18, ey = sy - 8 + sinf(a) * 26;
  kurve(m, sx, sy, sx + 30, sy + 6, ex, ey, c);
  // Koerper
  ellipseVoll(m, ox, oy + 12, 27, 30, 0);
  bogen(m, ox, oy + 12, 27, 30, 0, 360, c);
  // Vorderpfoten
  for (int s = -1; s <= 1; s += 2) {
    ellipseVoll(m, ox + s * 10, oy + 40, 7.5f, 4.5f, 0);
    bogen(m, ox + s * 10, oy + 40, 7.5f, 4.5f, 180, 360 + 180, c);
  }
  // Brustlinie
  kurve(m, ox - 10, oy - 8, ox, oy + 6, ox + 10, oy - 8, dimmen(c, 0.55f), 1.1f);
  // Kopf
  ellipseVoll(m, kx, ky, 21, 18, 0);
  bogen(m, kx, ky, 21, 18, 0, 360, c);
  ohr(m, kx - 19, ky - 6, kx - 16, ky - 30, kx - 5, ky - 17, c);
  ohr(m, kx + 5, ky - 17, kx + 16, ky - 30, kx + 19, ky - 6, c);
  // Augen
  bool zu = putzen > 0.05f;
  for (int s = -1; s <= 1; s += 2) {
    float ax = kx + s * 8, ay = ky - 1;
    if (zu) bogen(m, ax, ay, 3.5f, 2.4f, 10, 170, c, 1.1f);
    else {
      float h = 4.2f * (1 - blinzeln);
      if (h < 0.7f) linie(m, ax - 3, ay, ax + 3, ay, c, 1.0f);
      else ellipseVoll(m, ax, ay, 2.6f, h, c);
    }
  }
  // Nase, Mund, Schnurrhaare
  m.dreieck(kx - 2, ky + 5, kx + 2, ky + 5, kx, ky + 7.5f, c);
  bogen(m, kx - 2.5f, ky + 8, 2.5f, 2, 0, 180, c, 0.9f);
  bogen(m, kx + 2.5f, ky + 8, 2.5f, 2, 0, 180, c, 0.9f);
  uint16_t sh = dimmen(c, 0.6f);
  for (int s = -1; s <= 1; s += 2) {
    linie(m, kx + s * 9, ky + 6, kx + s * 27, ky + 3, sh, 0.8f);
    linie(m, kx + s * 9, ky + 8, kx + s * 27, ky + 10, sh, 0.8f);
  }
  // Putzen: rechte Pfote am Mund, bewegt sich auf und ab
  if (zu) {
    float py = ky + 14 - 4 * fabsf(sinf(t * 2 * PI_F * 1.5f));
    ellipseVoll(m, kx + 13, py, 6.5f, 5, 0);
    bogen(m, kx + 13, py, 6.5f, 5, 0, 360, c);
    linie(m, kx + 16, py + 5, ox + 14, oy + 6, c);
  }
}

// gestreckt (Aufwachen): vorne tief, hinten hoch. s = 0..1 Staerke
inline void strecken(Maler& m, float ox, float oy, float t, uint16_t c, float s) {
  float hinten = oy - 4 - 14 * s, vorne = oy + 18;
  // Ruecken und Bauch
  kurve(m, ox + 42, hinten, ox + 5, oy - 20 * s, ox - 30, vorne - 14, c);
  kurve(m, ox + 40, hinten + 26, ox + 5, oy + 26, ox - 26, vorne + 6, c);
  // Hinterbeine
  linie(m, ox + 40, hinten + 26, ox + 38, oy + 40, c);
  linie(m, ox + 46, hinten + 6, ox + 48, oy + 40, c);
  // Vorderbeine lang nach vorn
  linie(m, ox - 26, vorne + 6, ox - 66, oy + 38, c);
  linie(m, ox - 30, vorne + 2, ox - 70, oy + 32, c);
  // Schwanz senkrecht hoch
  kurve(m, ox + 44, hinten, ox + 60, hinten - 26, ox + 50, hinten - 46, c);
  // Kopf tief, Augen zu (genuesslich)
  float kx = ox - 44, ky = oy + 14;
  ellipseVoll(m, kx, ky, 16, 14, 0);
  bogen(m, kx, ky, 16, 14, 0, 360, c);
  ohr(m, kx - 14, ky - 4, kx - 15, ky - 24, kx - 4, ky - 12, c);
  ohr(m, kx + 2, ky - 13, kx + 11, ky - 25, kx + 14, ky - 6, c);
  bogen(m, kx - 6, ky + 1, 3.2f, 2.2f, 10, 170, c, 1.1f);
  bogen(m, kx + 6, ky + 1, 3.2f, 2.2f, 10, 170, c, 1.1f);
  m.dreieck(kx - 1.8f, ky + 6, kx + 1.8f, ky + 6, kx, ky + 8, c);
}

// spiegelt/staucht in x um die Achse ax (fx = 1 normal, -1 gespiegelt, 0 = flach beim Umdrehen)
struct XMaler : Maler {
  Maler& m; float ax, fx, dy;
  XMaler(Maler& mm, float a, float f, float d) : m(mm), ax(a), fx(f), dy(d) {}
  void scheibe(float x, float y, float r, uint16_t c) override { m.scheibe(ax + (x - ax) * fx, y + dy, r, c); }
  void dreieck(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t c) override {
    m.dreieck(ax + (x0 - ax) * fx, y0 + dy, ax + (x1 - ax) * fx, y1 + dy, ax + (x2 - ax) * fx, y2 + dy, c);
  }
};
// Schnurr-Wellen ueber dem Ruecken
inline void schnurren(Maler& m, float ox, float oy, float t, uint16_t c, float f) {
  for (int i = 0; i < 3; i++) {
    float p = fmodf(t * 1.5f + i / 3.0f, 1.0f);
    uint16_t cc = dimmen(c, f * fminf(1, (1 - p) * 1.6f));
    float r = 6 + p * 16;                                   // Wellen laufen vom Ruecken nach aussen
    bogen(m, ox + 8, oy + 2, 42 + r, 22 + r, 235, 305, cc, 1.2f);
  }
}

inline float fenster(float t, float periode, float start, float dauer) {   // 0..1 innerhalb eines Zeitfensters
  float p = fmodf(t, periode) - start;
  if (p < 0 || p > dauer) return 0;
  return sinf(p / dauer * PI_F);
}

} // namespace katze

// Hauptfunktion. t = Sekunden seit Start (fuer Wiederholungen), tModus = Sekunden im aktuellen Modus.
// ox/oy = Mitte der Katze im logischen Bild.
// seite: +1 Kopf links, -1 Kopf rechts. tReaktion: Sekunden seit dem Winken (< 0 = keine Reaktion).
// Reaktion im Schlaf: 0-2.5 s schnurren, 2.5-3.7 s umdrehen, danach weiterschlafen (auf der anderen Seite).
inline void katzeZeichnen(Maler& m, KatzenModus modus, float t, float tModus, uint16_t c, float ox, float oy,
                          int seite = 1, float tReaktion = -1) {
  using namespace katze;
  bool schlaeft = (modus == K_SCHLAF || modus == K_BALD);
  if (schlaeft && tReaktion >= 0 && tReaktion < 4.5f) {
    float fx = seite, hub = 0, auge = 0;
    if (tReaktion < 2.5f) {
      auge = (tReaktion > 0.6f && tReaktion < 1.4f) ? 0.5f : 0;          // blinzelt einmal zufrieden
      schnurren(m, ox, oy + 10, t, c, 1);
    } else if (tReaktion < 3.7f) {
      float p = (tReaktion - 2.5f) / 1.2f;                                // 0..1
      fx = seite * cosf(p * katze::PI_F);                                  // dreht sich ueber den Ruecken
      hub = -6 * sinf(p * katze::PI_F);
    } else fx = -seite;
    XMaler xm(m, ox, fx, hub);
    liegend(xm, ox, oy + 10, t * 3, c, auge, 0);                           // schnelleres Atmen = Schnurren
    return;
  }
  XMaler xm(m, ox, (float)seite, 0);
  Maler& mm = schlaeft ? (Maler&)xm : m;
  switch (modus) {
    case K_SCHLAF: {
      liegend(mm, ox, oy + 10, t, c, 0, 0);
      for (int i = 0; i < 3; i++) {                       // drei z steigen nacheinander auf
        float p = fmodf(t / 3.0f + i / 3.0f, 1.0f);
        float f = p < 0.2f ? p / 0.2f : (1 - p) / 0.8f;
        zett(m, ox - seite * (58 + p * 14) - (seite < 0 ? 9 : 0), oy - 14 - p * 30, 4 + p * 5, c, f * 0.8f);
      }
      break;
    }
    case K_BALD: {
      float auge = fenster(t, 20, 6, 1.6f);               // alle 20 s kurz ein Auge auf
      float ohrz = fenster(t, 9, 2, 0.35f);               // alle 9 s Ohrzucken
      liegend(mm, ox, oy + 10, t, c, auge, ohrz);
      break;
    }
    case K_AUFWACHEN: {
      if (tModus < 2.5f) liegend(m, ox, oy + 10, t, c, fminf(1, tModus / 1.2f), 0);
      else if (tModus < 6.5f) strecken(m, ox, oy, t, c, fminf(1, (tModus - 2.5f) / 1.0f));
      else sitzend(m, ox, oy, t, c, 0, sinf(t * 2 * PI_F * 1.2f) * 25, 0);    // froehliches Wedeln
      break;
    }
    case K_WACH: default: {
      float blink = fenster(t, 4.5f, 0, 0.18f);
      float putz = fenster(t, 90, 40, 5);                 // alle 90 s kurz putzen
      sitzend(m, ox, oy, t, c, blink, sinf(t * 2 * PI_F * 0.25f) * 15, putz);
      break;
    }
  }
}

// tiere.h  -  weitere Tiere fuer die Decken-Uhr: Hund, Hase, Eule, T-Rex
// Jedes Tier hat dieselben drei Posen wie die Katze (siehe katze.h):
//   liegend(...)  schlafen / blinzeln          (augenAuf 0..1, zucken 0..1)
//   strecken(...) aufwachen                    (s = 0..1 Staerke)
//   sitzend(...)  wach                         (blinzeln 0..1, wedeln in Grad, extra 0..1)
// Alles ist Strichgrafik in einem 240x240-Bild, Mitte etwa ox/oy.
#pragma once
#include "katze.h"

enum Tier { T_KATZE, T_HUND, T_HASE, T_EULE, T_TREX, T_ANZAHL };

namespace tiere {
using namespace katze;

// gedrehte Ellipse: Umriss (Strich) und optional innen schwarz freiraeumen
inline void ellipseRot(Maler& m, float cx, float cy, float rx, float ry, float grad, uint16_t c, bool frei = true, float r = STRICH, uint16_t fuell = 0) {
  float w = grad * PI_F / 180, cw = cosf(w), sw = sinf(w);
  const int N = 28;
  float px[N + 1], py[N + 1];
  for (int i = 0; i <= N; i++) {
    float a = i * 2 * PI_F / N, x = cosf(a) * rx, y = sinf(a) * ry;
    px[i] = cx + x * cw - y * sw; py[i] = cy + x * sw + y * cw;
  }
  if (frei) for (int i = 0; i < N; i++) m.dreieck(cx, cy, px[i], py[i], px[i + 1], py[i + 1], fuell);
  for (int i = 0; i < N; i++) linie(m, px[i], py[i], px[i + 1], py[i + 1], c, r);
}
inline void kreis(Maler& m, float cx, float cy, float rx, float ry, uint16_t c) {   // freiraeumen + Umriss
  ellipseVoll(m, cx, cy, rx, ry, 0);
  bogen(m, cx, cy, rx, ry, 0, 360, c);
}
inline void augeZu(Maler& m, float x, float y, float s, uint16_t c) { bogen(m, x, y, 3.2f * s, 2.2f * s, 10, 170, c, 1.1f); }

// ================= HUND =================
namespace hund {
// Kopf im Profil, schaut nach links
inline void kopfProfil(Maler& m, float kx, float ky, uint16_t c, float augenAuf, float ohrHoch) {
  kreis(m, kx - 21, ky + 6, 15, 8, c);                          // Schnauze zuerst ...
  kreis(m, kx, ky, 17, 15, c);                                  // ... Kopf darueber
  ellipseVoll(m, kx - 34, ky + 3, 3.8f, 3.2f, c);               // Nase
  kurve(m, kx - 31, ky + 10, kx - 24, ky + 14, kx - 15, ky + 12, c, 1.0f);   // Maul
  ellipseRot(m, kx + 6, ky + 5 - ohrHoch * 6, 6.5f, 13, 15 - ohrHoch * 40, c, true, STRICH, dimmen(c, 0.35f));   // Schlappohr
  float ax = kx - 7, ay = ky - 4;
  if (augenAuf < 0.2f) augeZu(m, ax, ay, 0.9f, c);
  else ellipseVoll(m, ax, ay, 2.2f, 2.8f * augenAuf, c);
}
inline void liegend(Maler& m, float ox, float oy, float t, uint16_t c, float augenAuf, float zucken) {
  float atem = 1.0f + 0.05f * sinf(t * 2 * PI_F / 4.0f);
  bogen(m, ox + 10, oy + 2, 44, 21 * atem, 0, 360, c);
  bogen(m, ox + 30, oy + 10, 13, 10, 200, 340, dimmen(c, 0.6f), 1.2f);           // Oberschenkel
  kurve(m, ox + 52, oy + 2, ox + 66, oy - 4, ox + 64, oy - 16, c);                 // Schwanz
  float kx = ox - 32, ky = oy + 4;
  for (int i = 0; i < 2; i++) {                                                    // Vorderpfoten nach vorn
    kreis(m, kx - 6 + i * 7, ky + 18 + i * 1.5f, 9, 4.5f, c);
  }
  kopfProfil(m, kx, ky, c, augenAuf, zucken);
}
inline void sitzend(Maler& m, float ox, float oy, float t, uint16_t c, float blinzeln, float wedeln, float zunge) {
  float kx = ox, ky = oy - 30;
  float a = (-70 + wedeln * 1.6f) * PI_F / 180.0f;                                 // Schwanz wedelt kraeftig
  float sx = ox + 24, sy = oy + 30;
  kurve(m, sx, sy, sx + 22, sy - 2, sx + 18 + cosf(a) * 22, sy - 10 + sinf(a) * 22, c);
  kreis(m, ox, oy + 12, 27, 30, c);
  for (int s = -1; s <= 1; s += 2) kreis(m, ox + s * 11, oy + 40, 8, 5, c);
  kreis(m, kx, ky, 20, 18, c);
  for (int s = -1; s <= 1; s += 2)                                                 // Schlappohren haengen von oben
    ellipseRot(m, kx + s * 19, ky + 4, 7, 17, s * 18, c, true, STRICH, dimmen(c, 0.35f));
  ellipseVoll(m, kx, ky + 6, 4.5f, 3.2f, c);                                       // Nase
  linie(m, kx, ky + 9, kx, ky + 12, c, 1.0f);
  bogen(m, kx - 3.5f, ky + 12, 3.5f, 2.5f, 0, 180, c, 0.9f);
  bogen(m, kx + 3.5f, ky + 12, 3.5f, 2.5f, 0, 180, c, 0.9f);
  if (zunge > 0.05f) {                                                             // hecheln
    float l = 5 + 3 * fabsf(sinf(t * 2 * PI_F * 2.5f));
    ellipseVoll(m, kx, ky + 15 + l / 2, 3.5f, l / 2, dimmen(c, 0.7f));
  }
  for (int s = -1; s <= 1; s += 2) {
    float ax = kx + s * 8, ay = ky - 4, h = 4.0f * (1 - blinzeln);
    if (h < 0.7f) linie(m, ax - 3, ay, ax + 3, ay, c, 1.0f); else ellipseVoll(m, ax, ay, 2.6f, h, c);
  }
}
inline void strecken(Maler& m, float ox, float oy, float t, uint16_t c, float s) {   // Spielverbeugung
  float hinten = oy - 4 - 14 * s, vorne = oy + 18;
  kurve(m, ox + 42, hinten, ox + 5, oy - 18 * s, ox - 28, vorne - 14, c);
  kurve(m, ox + 40, hinten + 26, ox + 5, oy + 26, ox - 24, vorne + 6, c);
  linie(m, ox + 40, hinten + 26, ox + 38, oy + 40, c);
  linie(m, ox + 46, hinten + 6, ox + 48, oy + 40, c);
  linie(m, ox - 24, vorne + 6, ox - 64, oy + 38, c);
  linie(m, ox - 28, vorne + 2, ox - 68, oy + 33, c);
  float a = sinf(t * 2 * PI_F * 2) * 0.5f;                                         // Schwanz wedelt
  kurve(m, ox + 44, hinten, ox + 58, hinten - 14, ox + 58 + a * 14, hinten - 30, c);
  kopfProfil(m, ox - 42, oy + 14, c, 0, 0);
}
} // namespace hund

// ================= HASE =================
namespace hase {
inline void liegend(Maler& m, float ox, float oy, float t, uint16_t c, float augenAuf, float zucken) {
  float atem = 1.0f + 0.05f * sinf(t * 2 * PI_F / 4.0f);
  bogen(m, ox + 8, oy + 4, 40, 22 * atem, 0, 360, c);
  kreis(m, ox + 49, oy + 2, 6, 6, c);                                              // Pueschelschwanz
  float kx = ox - 30, ky = oy - 2;
  kreis(m, kx + 10, ky + 22, 9, 4.5f, c);                                          // Pfote
  kreis(m, kx, ky, 16, 14, c);
  // Ohren flach nach hinten ueber den Ruecken, Spitze zuckt
  ellipseRot(m, kx + 26, ky - 12 - zucken * 3, 22, 6, -8 - zucken * 18, c);
  ellipseRot(m, kx + 22, ky - 6, 21, 5.5f, 2, c);
  ellipseVoll(m, kx - 14, ky + 3, 2.4f, 2, c);                                     // Nase
  float ax = kx - 5, ay = ky - 2;
  if (augenAuf < 0.2f) augeZu(m, ax, ay, 0.9f, c);
  else ellipseVoll(m, ax, ay, 2.2f, 3.0f * augenAuf, c);
  linie(m, kx - 14, ky + 5, kx - 26, ky + 2, dimmen(c, 0.6f), 0.8f);               // Schnurrhaare
  linie(m, kx - 14, ky + 6, kx - 26, ky + 9, dimmen(c, 0.6f), 0.8f);
}
inline void sitzend(Maler& m, float ox, float oy, float t, uint16_t c, float blinzeln, float wedeln, float extra) {
  float kx = ox, ky = oy - 22;
  kreis(m, ox, oy + 16, 26, 28, c);
  for (int s = -1; s <= 1; s += 2) kreis(m, ox + s * 13, oy + 42, 9, 4.5f, c);    // Fuesse
  kreis(m, ox, oy + 18, 12, 14, dimmen(c, 0.5f));                                 // Bauch
  // Ohren hoch, eins kippt beim Wedeln
  float w = wedeln * 0.6f;
  ellipseRot(m, kx - 9, ky - 30, 22, 7, -100 + w, c);
  ellipseRot(m, kx + 9, ky - 30, 22, 7, -80 + extra * 35, c);
  linie(m, kx - 9, ky - 18, kx - 10 - w * 0.2f, ky - 42, dimmen(c, 0.5f), 1.0f);
  kreis(m, kx, ky, 19, 16, c);
  for (int s = -1; s <= 1; s += 2) {
    float ax = kx + s * 7, ay = ky - 2, h = 4.0f * (1 - blinzeln);
    if (h < 0.7f) linie(m, ax - 3, ay, ax + 3, ay, c, 1.0f); else ellipseVoll(m, ax, ay, 2.5f, h, c);
  }
  m.dreieck(kx - 2.2f, ky + 5, kx + 2.2f, ky + 5, kx, ky + 7.5f, c);
  bogen(m, kx - 2.5f, ky + 8.5f, 2.5f, 2, 0, 180, c, 0.9f);
  bogen(m, kx + 2.5f, ky + 8.5f, 2.5f, 2, 0, 180, c, 0.9f);
  linie(m, kx - 1.3f, ky + 11, kx - 1.3f, ky + 14, c, 1.0f);                       // Zaehnchen
  linie(m, kx + 1.3f, ky + 11, kx + 1.3f, ky + 14, c, 1.0f);
  uint16_t sh = dimmen(c, 0.6f);
  for (int s = -1; s <= 1; s += 2) {
    linie(m, kx + s * 8, ky + 7, kx + s * 25, ky + 4, sh, 0.8f);
    linie(m, kx + s * 8, ky + 9, kx + s * 25, ky + 11, sh, 0.8f);
  }
}
inline void strecken(Maler& m, float ox, float oy, float t, uint16_t c, float s) {   // Freudenspruenge
  float hop = -18 * s * fabsf(sinf(t * PI_F * 1.6f));
  XMaler hm(m, ox, 1, hop);
  hase::sitzend(hm, ox, oy, t, c, 1, 0, 0);
}
} // namespace hase

// ================= EULE =================
namespace eule {
inline void ast(Maler& m, float ox, float y, uint16_t c) {
  linie(m, ox - 62, y, ox + 62, y, c);
  kurve(m, ox + 40, y, ox + 50, y - 10, ox + 60, y - 12, c, 1.2f);
  ellipseRot(m, ox + 56, y - 16, 6, 3, -30, dimmen(c, 0.7f), true, 1.1f);          // Blatt
}
// Koerper mit Gesicht. auge0/auge1 = 0 zu .. 1 auf, fluegel = 0..1 angehoben
inline void koerper(Maler& m, float ox, float oy, float t, uint16_t c, float auge0, float auge1, float fluegel, float tuff, float neig) {
  float by = oy + 6;
  ellipseRot(m, ox, by, 29, 34, 0, c);
  for (int i = 0; i < 2; i++) for (int j = -1 + i; j <= 1; j += 2)                 // Federn am Bauch
    bogen(m, ox + j * 7, by + 12 + i * 8, 4, 3, 20, 160, dimmen(c, 0.5f), 1.0f);
  for (int s = -1; s <= 1; s += 2) {                                               // Fluegel
    float a = s * (8 + fluegel * 40);
    ellipseRot(m, ox + s * (24 + fluegel * 8), by + 6 - fluegel * 8, 9, 22, a, c);
  }
  float fx = ox + neig * 4;
  for (int s = -1; s <= 1; s += 2) {                                               // Federohren
    float bx = fx + s * 18;
    m.dreieck(bx - s * 9, by - 28, bx + s * 3 + s * tuff * 3, by - 44 - tuff * 3, bx + s * 2, by - 26, 0);
    linie(m, bx - s * 9, by - 28, bx + s * 3 + s * tuff * 3, by - 44 - tuff * 3, c);
    linie(m, bx + s * 3 + s * tuff * 3, by - 44 - tuff * 3, bx + s * 2, by - 26, c);
  }
  for (int s = -1; s <= 1; s += 2) {                                               // Augen mit Gesichtsscheibe
    float ax = fx + s * 11, ay = by - 14, a = s < 0 ? auge0 : auge1;
    kreis(m, ax, ay, 11, 11, c);
    if (a < 0.2f) augeZu(m, ax, ay, 1.4f, c);
    else { ellipseVoll(m, ax, ay, 5, 5 * a, c); m.scheibe(ax + 1.5f, ay - 1.5f * a, 1.3f, 0); }
  }
  m.dreieck(fx - 3.5f, by - 8, fx + 3.5f, by - 8, fx, by - 1, c);                   // Schnabel
  for (int s = -1; s <= 1; s += 2) for (int k = -1; k <= 1; k++)                   // Krallen
    linie(m, ox + s * 9 + k * 3, by + 34, ox + s * 9 + k * 4, by + 39, c, 1.1f);
}
inline void liegend(Maler& m, float ox, float oy, float t, uint16_t c, float augenAuf, float zucken) {
  float atem = sinf(t * 2 * PI_F / 4.0f);
  XMaler am(m, ox, 1, atem * 1.2f);
  koerper(am, ox, oy - 22, t, c, 0, augenAuf, 0, zucken, 0);                       // bald: ein Auge blinzelt
  ast(m, ox, oy + 23, c);
}
inline void sitzend(Maler& m, float ox, float oy, float t, uint16_t c, float blinzeln, float wedeln, float extra) {
  float a = 1 - blinzeln;
  koerper(m, ox, oy - 22, t, c, a, a, extra, 0, wedeln / 15.0f);
  ast(m, ox, oy + 23, c);
}
inline void strecken(Maler& m, float ox, float oy, float t, uint16_t c, float s) {   // Fluegel ausbreiten
  float f = s * (0.75f + 0.25f * sinf(t * 2 * PI_F * 2));
  koerper(m, ox, oy - 22, t, c, 0, 0, f, s, 0);
  ast(m, ox, oy + 23, c);
}
} // namespace eule

// ================= T-REX =================
namespace trex {
inline void qp(float x0, float y0, float cx, float cy, float x1, float y1, float t, float& x, float& y) {
  float u = 1 - t; x = u * u * x0 + 2 * u * t * cx + t * t * x1; y = u * u * y0 + 2 * u * t * cy + t * t * y1;
}
// Rueckenzacken entlang einer Kurve
inline void zackenKurve(Maler& m, float x0, float y0, float cx, float cy, float x1, float y1, int n, float h, uint16_t c) {
  for (int i = 0; i < n; i++) {
    float t = (i + 0.5f) / n, x, y, xa, ya, xb, yb;
    qp(x0, y0, cx, cy, x1, y1, t, x, y);
    qp(x0, y0, cx, cy, x1, y1, t - 0.04f, xa, ya); qp(x0, y0, cx, cy, x1, y1, t + 0.04f, xb, yb);
    float dx = xb - xa, dy = yb - ya, d = hypotf(dx, dy); dx /= d; dy /= d;
    float hh = h * (1 - fabsf(t - 0.4f));
    m.dreieck(x - dx * 4, y - dy * 4, x + dx * 4, y + dy * 4, x + dy * hh, y - dx * hh, c);
  }
}
// Kopf im Profil nach links. maul 0..1 offen
inline void kopf(Maler& m, float kx, float ky, uint16_t c, float augenAuf, float maul) {
  float o = 3 + maul * 13;
  ellipseVoll(m, kx + 2, ky - 4, 16, 12, 0);
  m.dreieck(kx - 30, ky - 6, kx + 4, ky - 15, kx + 4, ky + 4, 0);
  m.dreieck(kx - 30, ky - 6, kx - 30, ky + 2, kx + 4, ky + 4, 0);
  // Schaedel: Schnauze flach und lang, Stirn rund
  kurve(m, kx - 31, ky - 4, kx - 30, ky - 11, kx - 18, ky - 11, c);
  kurve(m, kx - 18, ky - 11, kx - 6, ky - 20, kx + 8, ky - 15, c);
  kurve(m, kx + 8, ky - 15, kx + 20, ky - 8, kx + 14, ky + 6, c);
  linie(m, kx - 31, ky - 4, kx - 30, ky + 2, c);
  linie(m, kx - 30, ky + 2, kx + 2, ky + 3, c);                                    // Oberkiefer
  for (int i = 0; i < 5; i++) {                                                    // obere Zaehne
    float zx = kx - 27 + i * 6;
    m.dreieck(zx, ky + 2, zx + 3.4f, ky + 2, zx + 1.7f, ky + 6, c);
  }
  // Unterkiefer, kuerzer als die Schnauze
  ellipseVoll(m, kx - 8, ky + 4 + o * 0.6f, 16, o * 0.5f + 1, 0);
  linie(m, kx + 2, ky + 3, kx - 25, ky + 3 + o, c);
  kurve(m, kx - 25, ky + 3 + o, kx - 6, ky + 13 + o, kx + 14, ky + 6, c);
  if (maul > 0.2f) for (int i = 0; i < 4; i++) {                                   // untere Zaehne
    float t = (i + 0.5f) / 4, zx = kx - 23 + t * 22, zy = ky + 3 + o * (1 - t) + 0.5f;
    m.dreieck(zx, zy, zx + 3, zy, zx + 1.5f, zy - 3.5f, c);
  }
  ellipseVoll(m, kx - 27, ky - 7, 1.6f, 1.2f, c);                                  // Nasenloch
  float ax = kx + 1, ay = ky - 9;
  if (augenAuf < 0.2f) augeZu(m, ax, ay, 0.9f, c);
  else ellipseVoll(m, ax, ay, 2.4f, 3.0f * augenAuf, c);
  linie(m, ax - 5, ay - 6, ax + 4, ay - 4, c, 1.3f);                               // Braue
}
inline void liegend(Maler& m, float ox, float oy, float t, uint16_t c, float augenAuf, float zucken) {
  float atem = 1.0f + 0.05f * sinf(t * 2 * PI_F / 4.0f);
  float ry = 18 * atem;
  // Schwanz nach rechts auf dem Boden
  kurve(m, ox + 36, oy - 10, ox + 62, oy - 2, ox + 80, oy + 19, c);
  kurve(m, ox + 36, oy + 18, ox + 60, oy + 20, ox + 80, oy + 19, c);
  ellipseVoll(m, ox + 6, oy + 2, 38, ry, 0);
  bogen(m, ox + 6, oy + 2, 38, ry, 0, 360, c);
  zackenKurve(m, ox - 22, oy - ry + 8, ox + 6, oy - ry - 10, ox + 70, oy + 6, 8, 8, c);
  kreis(m, ox + 18, oy + 6, 14, 11, dimmen(c, 0.6f));                              // Oberschenkel
  kreis(m, ox + 16, oy + 20, 12, 3.5f, c);                                         // Fuss
  linie(m, ox - 16, oy + 8, ox - 22, oy + 15, c, 1.3f);                            // Mini-Arm
  linie(m, ox - 22, oy + 15, ox - 26, oy + 14, c, 1.0f);
  // Kopf liegt vorn auf dem Boden
  XMaler km(m, ox, 1, -zucken * 2);
  kopf(km, ox - 40, oy + 7, c, augenAuf, 0.05f + zucken * 0.2f);
}
// stehend im Profil, schaut nach links. arme = Winkel der Mini-Arme, maul 0..1
inline void stehend(Maler& m, float ox, float oy, float t, uint16_t c, float augenAuf, float arme, float maul, float kopfHoch) {
  float sw = sinf(t * 2 * PI_F * 0.4f) * 4;                                        // Schwanz pendelt
  float kx = ox - 24, ky = oy - 30 - kopfHoch * 6;
  float tx = ox + 76, ty = oy + 22 + sw;
  // Ruecken: Nacken -> Schwanzspitze, Bauch: Hals -> Bein
  kurve(m, kx + 12, ky - 8, ox + 2, oy - 34, ox + 22, oy - 18, c);
  kurve(m, ox + 22, oy - 18, ox + 48, oy - 2, tx, ty, c);
  kurve(m, tx, ty, ox + 46, oy + 14, ox + 24, oy + 22, c);
  kurve(m, kx + 6, ky + 12, ox - 22, oy + 6, ox - 4, oy + 24, c);
  linie(m, ox - 4, oy + 24, ox + 6, oy + 26, c);
  zackenKurve(m, ox - 8, oy - 30, ox + 30, oy - 14, ox + 60, oy + 10, 7, 8, c);
  // Bein: Oberschenkel + Fuss
  ellipseRot(m, ox + 12, oy + 10, 13, 17, -15, c);
  linie(m, ox + 12, oy + 26, ox + 8, oy + 42, c, 2.0f);
  linie(m, ox - 2, oy + 42, ox + 14, oy + 42, c, 2.0f);
  linie(m, ox - 6, oy + 24, ox - 8, oy + 42, c, 1.6f);                             // hinteres Bein
  linie(m, ox - 16, oy + 42, ox - 6, oy + 42, c, 1.6f);
  // Mini-Arme
  float a = arme * PI_F / 180;
  for (int i = 0; i < 2; i++) {
    float sx = ox - 16 + i * 4, sy = oy - 2 + i * 2;
    float ex = sx - 10 * cosf(a), ey = sy + 10 * sinf(a);
    linie(m, sx, sy, ex, ey, c, 1.3f);
    linie(m, ex, ey, ex - 3, ey + 1.5f, c, 1.0f);
    linie(m, ex, ey, ex - 1, ey + 3.5f, c, 1.0f);
  }
  kopf(m, kx, ky, c, augenAuf, maul);
}
inline void sitzend(Maler& m, float ox, float oy, float t, uint16_t c, float blinzeln, float wedeln, float extra) {
  float arme = 20 + wedeln * 2;                                                    // Aermchen winken
  float maul = extra * (0.5f + 0.5f * fabsf(sinf(t * 2 * PI_F * 1.5f)));          // ab und zu schnappen
  stehend(m, ox + 4, oy, t, c, 1 - blinzeln, arme, maul, 0);
}
inline void strecken(Maler& m, float ox, float oy, float t, uint16_t c, float s) {   // Gaehnen/Bruellen
  stehend(m, ox + 4, oy, t, c, 0, 20 + 50 * s, s, s);
}
} // namespace trex

} // namespace tiere

// ---------- gemeinsame Posen-Weiche ----------
inline void tierLiegend(Tier w, Maler& m, float ox, float oy, float t, uint16_t c, float a, float z) {
  switch (w) {
    case T_HUND: tiere::hund::liegend(m, ox, oy, t, c, a, z); break;
    case T_HASE: tiere::hase::liegend(m, ox, oy, t, c, a, z); break;
    case T_EULE: tiere::eule::liegend(m, ox, oy, t, c, a, z); break;
    case T_TREX: tiere::trex::liegend(m, ox, oy, t, c, a, z); break;
    default:     katze::liegend(m, ox, oy, t, c, a, z); break;
  }
}
inline void tierStrecken(Tier w, Maler& m, float ox, float oy, float t, uint16_t c, float s) {
  switch (w) {
    case T_HUND: tiere::hund::strecken(m, ox, oy, t, c, s); break;
    case T_HASE: tiere::hase::strecken(m, ox, oy, t, c, s); break;
    case T_EULE: tiere::eule::strecken(m, ox, oy, t, c, s); break;
    case T_TREX: tiere::trex::strecken(m, ox, oy, t, c, s); break;
    default:     katze::strecken(m, ox, oy, t, c, s); break;
  }
}
inline void tierSitzend(Tier w, Maler& m, float ox, float oy, float t, uint16_t c, float b, float wd, float x) {
  switch (w) {
    case T_HUND: tiere::hund::sitzend(m, ox, oy, t, c, b, wd, x); break;
    case T_HASE: tiere::hase::sitzend(m, ox, oy, t, c, b, wd, x); break;
    case T_EULE: tiere::eule::sitzend(m, ox, oy, t, c, b, wd, x); break;
    case T_TREX: tiere::trex::sitzend(m, ox, oy, t, c, b, wd, x); break;
    default:     katze::sitzend(m, ox, oy, t, c, b, wd, x); break;
  }
}

// Hauptfunktion fuer alle Tiere (gleicher Ablauf wie katzeZeichnen)
inline void tierZeichnen(Maler& m, Tier w, KatzenModus modus, float t, float tModus, uint16_t c, float ox, float oy,
                         int seite = 1, float tReaktion = -1) {
  using namespace katze;
  bool schlaeft = (modus == K_SCHLAF || modus == K_BALD);
  if (schlaeft && tReaktion >= 0 && tReaktion < 4.5f) {
    float fx = seite, hub = 0, auge = 0;
    if (tReaktion < 2.5f) {
      auge = (tReaktion > 0.6f && tReaktion < 1.4f) ? 0.5f : 0;
      schnurren(m, ox, oy + 10, t, c, 1);
    } else if (tReaktion < 3.7f) {
      float p = (tReaktion - 2.5f) / 1.2f;
      fx = seite * cosf(p * PI_F);
      hub = -6 * sinf(p * PI_F);
    } else fx = -seite;
    XMaler xm(m, ox, fx, hub);
    tierLiegend(w, xm, ox, oy + 10, t * 3, c, auge, 0);
    return;
  }
  XMaler xm(m, ox, (float)seite, 0);
  Maler& mm = schlaeft ? (Maler&)xm : m;
  switch (modus) {
    case K_SCHLAF: {
      tierLiegend(w, mm, ox, oy + 10, t, c, 0, 0);
      for (int i = 0; i < 3; i++) {
        float p = fmodf(t / 3.0f + i / 3.0f, 1.0f);
        float f = p < 0.2f ? p / 0.2f : (1 - p) / 0.8f;
        zett(m, ox - seite * (58 + p * 14) - (seite < 0 ? 9 : 0), oy - 14 - p * 30, 4 + p * 5, c, f * 0.8f);
      }
      break;
    }
    case K_BALD: {
      float auge = fenster(t, 20, 6, 1.6f);
      float ohrz = fenster(t, 9, 2, 0.35f);
      tierLiegend(w, mm, ox, oy + 10, t, c, auge, ohrz);
      break;
    }
    case K_AUFWACHEN: {
      if (tModus < 2.5f) tierLiegend(w, m, ox, oy + 10, t, c, fminf(1, tModus / 1.2f), 0);
      else if (tModus < 6.5f) tierStrecken(w, m, ox, oy, t, c, fminf(1, (tModus - 2.5f) / 1.0f));
      else tierSitzend(w, m, ox, oy, t, c, 0, sinf(t * 2 * PI_F * 1.2f) * 25, w == T_KATZE ? 0 : 1);
      break;
    }
    case K_WACH: default: {
      float blink = fenster(t, 4.5f, 0, 0.18f);
      float extra = fenster(t, 90, 40, 5);
      tierSitzend(w, m, ox, oy, t, c, blink, sinf(t * 2 * PI_F * 0.25f) * 15, extra);
      break;
    }
  }
}

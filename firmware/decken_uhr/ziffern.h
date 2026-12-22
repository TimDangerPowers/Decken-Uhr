// ziffern.h  -  Ziffern-Stile und Analoguhren fuer die Decken-Uhr
// Zeichnet ueber die Maler-Schnittstelle aus katze.h, damit Spiegeln/Drehen
// automatisch passt und die Vorschau am PC denselben Code nutzt.
#pragma once
#include "katze.h"

namespace ziff {

// dicker Strich mit runden Enden (zwei Dreiecke + zwei Scheiben)
inline void strich(Maler& m, float x0, float y0, float x1, float y1, float r, uint16_t c) {
  float dx = x1 - x0, dy = y1 - y0, d = hypotf(dx, dy);
  if (r < 1.2f) { katze::linie(m, x0, y0, x1, y1, c, r); return; }
  if (d > 0.01f) {
    float nx = -dy / d * r, ny = dx / d * r;
    m.dreieck(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, c);
    m.dreieck(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
  }
  m.scheibe(x0, y0, r, c);
  m.scheibe(x1, y1, r, c);
}
// Ellipsenbogen als dicker Strich (Grad, 0 = rechts, 90 = unten)
inline void bogenDick(Maler& m, float cx, float cy, float rx, float ry, float a0, float a1, float r, uint16_t c) {
  int n = (int)(fabsf(a1 - a0) / 9) + 2;
  float px = 0, py = 0;
  for (int i = 0; i <= n; i++) {
    float a = (a0 + (a1 - a0) * i / n) * katze::PI_F / 180.0f;
    float x = cx + cosf(a) * rx, y = cy + sinf(a) * ry;
    if (i) strich(m, px, py, x, y, r, c);
    px = x; py = y;
  }
}
inline void kurveDick(Maler& m, float x0, float y0, float cx, float cy, float x1, float y1, float r, uint16_t c) {
  float lx = x0, ly = y0;
  for (int i = 1; i <= 14; i++) {
    float t = i / 14.0f, u = 1 - t;
    float x = u * u * x0 + 2 * u * t * cx + t * t * x1, y = u * u * y0 + 2 * u * t * cy + t * t * y1;
    strich(m, lx, ly, x, y, r, c);
    lx = x; ly = y;
  }
}

// Ziffer aus Strichen. Kasten: x,y links oben, Breite w, Hoehe h, Strichradius r.
inline void ziffer(Maler& m, float x, float y, float w, float h, int z, float r, uint16_t c) {
  float ix = x + r, iy = y + r, iw = w - 2 * r, ih = h - 2 * r;
  auto X = [&](float u) { return ix + u * iw; };
  auto Y = [&](float v) { return iy + v * ih; };
  auto L = [&](float u0, float v0, float u1, float v1) { strich(m, X(u0), Y(v0), X(u1), Y(v1), r, c); };
  auto B = [&](float u, float v, float ru, float rv, float a0, float a1) { bogenDick(m, X(u), Y(v), ru * iw, rv * ih, a0, a1, r, c); };
  auto K = [&](float u0, float v0, float uc, float vc, float u1, float v1) { kurveDick(m, X(u0), Y(v0), X(uc), Y(vc), X(u1), Y(v1), r, c); };
  switch (z) {
    case 0: B(0.5f, 0.5f, 0.5f, 0.5f, 0, 360); break;
    case 1: L(0.6f, 0, 0.6f, 1); L(0.6f, 0, 0.18f, 0.28f); break;
    case 2: B(0.5f, 0.27f, 0.5f, 0.27f, 190, 385); L(0.97f, 0.39f, 0, 1); L(0, 1, 1, 1); break;
    case 3: B(0.5f, 0.24f, 0.46f, 0.24f, 195, 450); B(0.5f, 0.73f, 0.5f, 0.27f, 270, 520); break;
    case 4: L(0.75f, 0, 0.75f, 1); L(0.75f, 0, 0, 0.68f); L(0, 0.68f, 1, 0.68f); break;
    case 5: L(0.95f, 0, 0.12f, 0); L(0.12f, 0, 0.06f, 0.47f); B(0.5f, 0.68f, 0.5f, 0.32f, 212, 495); break;
    case 6: B(0.5f, 0.68f, 0.5f, 0.32f, 0, 360); K(0.88f, 0.02f, 0.05f, 0.1f, 0, 0.68f); break;
    case 7: L(0, 0, 1, 0); L(1, 0, 0.35f, 1); break;
    case 8: B(0.5f, 0.24f, 0.42f, 0.24f, 0, 360); B(0.5f, 0.73f, 0.5f, 0.27f, 0, 360); break;
    case 9: B(0.5f, 0.32f, 0.5f, 0.32f, 0, 360); K(1, 0.32f, 0.95f, 0.9f, 0.12f, 1); break;
  }
}

enum Analog { A_KLASSISCH, A_MINIMAL, A_ZIFFERN };

// Analoguhr: Mittelpunkt cx/cy, Radius R
inline void analogUhr(Maler& m, float cx, float cy, float R, int hh, int mm, int design, uint16_t c, bool weckerPunkt) {
  const float P = katze::PI_F;
  auto pol = [&](float frac, float rr, float& x, float& y) {        // frac 0..1 ab 12 Uhr im Uhrzeigersinn
    float a = frac * 2 * P - P / 2;
    x = cx + cosf(a) * rr; y = cy + sinf(a) * rr;
  };
  float x0, y0, x1, y1;
  uint16_t dim = katze::dimmen(c, 0.55f);
  if (design == A_KLASSISCH) {
    katze::bogen(m, cx, cy, R, R, 0, 360, c, fmaxf(1.0f, R / 60));
    for (int i = 0; i < 60; i++) {
      if (i % 5 == 0) { pol(i / 60.0f, R * 0.78f, x0, y0); pol(i / 60.0f, R * 0.92f, x1, y1); strich(m, x0, y0, x1, y1, fmaxf(1.3f, R / 32), c); }
      else if (R > 50) { pol(i / 60.0f, R * 0.9f, x0, y0); m.scheibe(x0, y0, fmaxf(0.7f, R / 90), dim); }
    }
  } else if (design == A_MINIMAL) {
    for (int i = 0; i < 12; i++) {
      pol(i / 12.0f, R * 0.9f, x0, y0);
      m.scheibe(x0, y0, (i % 3 == 0) ? fmaxf(2.0f, R / 18) : fmaxf(1.2f, R / 34), i % 3 == 0 ? c : dim);
    }
  } else {   // Ziffern 12 3 6 9
    katze::bogen(m, cx, cy, R, R, 0, 360, dim, fmaxf(0.9f, R / 80));
    float zh = R * 0.26f, zw = zh * 0.55f, zr = fmaxf(1.0f, zh / 11), gap = zh * 0.12f;
    for (int i = 0; i < 12; i++) {
      if (i % 3) { pol(i / 12.0f, R * 0.82f, x0, y0); m.scheibe(x0, y0, fmaxf(1.0f, R / 40), c); continue; }
      pol(i / 12.0f, R * 0.74f, x0, y0);
      if (i == 0) { ziffer(m, x0 - zw - gap / 2, y0 - zh / 2, zw, zh, 1, zr, c); ziffer(m, x0 + gap / 2, y0 - zh / 2, zw, zh, 2, zr, c); }
      else ziffer(m, x0 - zw / 2, y0 - zh / 2, zw, zh, i / 3 * 3, zr, c);
    }
  }
  // Zeiger
  float fh = ((hh % 12) + mm / 60.0f) / 12.0f, fm = mm / 60.0f;
  float rh = design == A_MINIMAL ? fmaxf(1.4f, R / 30) : fmaxf(2.0f, R / 17);
  float rm = design == A_MINIMAL ? fmaxf(1.1f, R / 45) : fmaxf(1.4f, R / 26);
  pol(fh, R * 0.5f, x1, y1); strich(m, cx, cy, x1, y1, rh, c);
  pol(fm, design == A_ZIFFERN ? R * 0.62f : R * 0.8f, x1, y1); strich(m, cx, cy, x1, y1, rm, c);
  m.scheibe(cx, cy, rh * 1.4f, c);
  (void)weckerPunkt;   // Weckersymbol zeichnet jetzt der Aufrufer in der Ecke
}

// kleiner Wecker (Symbol): Mittelpunkt cx/cy, Radius s des Zifferblatts
inline void weckerSymbol(Maler& m, float cx, float cy, float s, uint16_t c) {
  float t = fmaxf(1.2f, s * 0.16f);                       // Strichstaerke
  // Fuesse
  strich(m, cx - s * 0.55f, cy + s * 0.75f, cx - s * 0.85f, cy + s * 1.15f, t, c);
  strich(m, cx + s * 0.55f, cy + s * 0.75f, cx + s * 0.85f, cy + s * 1.15f, t, c);
  // Glocken oben links/rechts
  m.scheibe(cx - s * 0.78f, cy - s * 0.82f, s * 0.38f, c);
  m.scheibe(cx + s * 0.78f, cy - s * 0.82f, s * 0.38f, c);
  // Gehaeuse: Ring
  m.scheibe(cx, cy, s, c);
  m.scheibe(cx, cy, s - 2 * t, 0x0000);
  // Zeiger (10 nach 2 sieht freundlich aus)
  strich(m, cx, cy, cx, cy - s * 0.55f, t * 0.6f, c);
  strich(m, cx, cy, cx + s * 0.42f, cy + s * 0.12f, t * 0.6f, c);
}

} // namespace ziff

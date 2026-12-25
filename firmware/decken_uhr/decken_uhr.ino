// Decken-Uhr v0.9  (ESP32 + 1,3" ST7789 240x240 + Lupe als Objektiv)
// - Uhrzeit gespiegelt an die Decke, Farbe/Helligkeit/Groesse per Webseite
// - Gestensensor PAJ7620U2: nur bewusste Gesten zaehlen (Winken oder 2x gleich wischen)
// - Wecker mit passivem Buzzer: leise Melodie, wird langsam lauter
// - Tier ueber der Uhrzeit (Katze, Hund, Hase, Eule, T-Rex): schlaeft zur Schlafenszeit, wacht zur Aufstehzeit auf
// - Ziffern Segment/Rund/Duenn oder Analoguhr (3 Designs), Farbe je Phase (Schlafen, bald, Aufstehen, Tag)
// Einstellungen im Browser: http://decken-uhr.local  (oder IP, die beim Start angezeigt wird)
//
// Bibliotheken (Arduino IDE > Bibliotheksverwalter):
//   "Adafruit ST7735 and ST7789 Library", "Adafruit GFX Library", "RevEng PAJ7620"
// Board: "ESP32 Dev Module"
//
// UPDATES UEBER WLAN: Einmal per USB mit eingetragenem WLAN flashen, das WLAN wird gespeichert.
// Danach holt sich die Uhr neue Versionen selbst von GitHub (beim Start, jeden Mittag um 12 Uhr
// und mit dem Knopf auf der Webseite). Im Repo bleiben WLAN_NAME und WLAN_PASSWORT leer.

#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <HTTPUpdate.h>
#include <sys/time.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <time.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <RevEng_PAJ7620.h>
#include "katze.h"
#include "tiere.h"
#include "ziffern.h"

// ---------- HIER DEIN WLAN EINTRAGEN (nur beim ersten Flashen per USB) ----------
// Leer lassen = gespeichertes WLAN verwenden. Eingetragen = wird gespeichert und ab dann benutzt.
const char* WLAN_NAME     = "";
const char* WLAN_PASSWORT = "";
// --------------------------------------------------------------------------------

const char* FIRMWARE_VERSION = "2.1";   // bei jeder neuen Version hochzaehlen
const char* UPDATE_URL = "https://raw.githubusercontent.com/TimDangerPowers/Decken-Uhr/main/firmware/";
String wlanName, wlanPass, githubToken, updateStatus = "noch nicht gesucht";

// Display -> ESP32
#define PIN_DIN  23
#define PIN_CLK  18
#define PIN_CS    5
#define PIN_DC   16
#define PIN_RST  17
#define PIN_BL    4
// Gestensensor -> ESP32 (I2C)
#define PIN_SDA  21
#define PIN_SCL  22
// Buzzer -> ESP32
#define PIN_BUZ  25

#define CH_BL   0
#define CH_BUZ  2

const int W = 240, H = 240;
Adafruit_ST7789 tft(PIN_CS, PIN_DC, PIN_RST);
GFXcanvas16* bild = nullptr;
int bandH = H;      // Hoehe des Zwischenbilds; reicht der Speicher nicht fuer 240x240, wird in Streifen gezeichnet
int bandY = 0;      // oberste Zeile des Streifens, der gerade gezeichnet wird
WebServer server(80);
Preferences prefs;
RevEng_PAJ7620 gesten;
bool sensorDa = false;
String i2cInfo = "";
// sucht den Gestensensor: erst SDA 21 / SCL 22, dann vertauscht (falls die Kabel verdreht sind)
String i2cScan() {
  String f = "";
  for (uint8_t a = 1; a < 127; a++) { Wire.beginTransmission(a); if (Wire.endTransmission() == 0) f += " 0x" + String(a, HEX); }
  return f.length() ? f : " keine Geraete";
}
void sensorSuchen() {
  const int P[2][2] = {{PIN_SDA, PIN_SCL}, {PIN_SCL, PIN_SDA}};
  i2cInfo = "";
  for (int i = 0; i < 2 && !sensorDa; i++) {
    Wire.end(); Wire.begin(P[i][0], P[i][1]); Wire.setTimeOut(5); delay(20);
    String f = i2cScan();
    i2cInfo += String(i ? " | " : "") + "SDA " + P[i][0] + "/SCL " + P[i][1] + ":" + f;
    if (f.indexOf("0x73") >= 0) sensorDa = gesten.begin();
    if (sensorDa && i == 1) i2cInfo += " (SDA und SCL sind vertauscht, laeuft trotzdem)";
  }
  Serial.println("I2C: " + i2cInfo);
}

// ---------- Einstellungen ----------
int  helligkeit = 40;          // 1..100 %, Schlafenszeit (nachts)
int  hellTag = 40;             // tagsueber
int  hellBald = 40, hellAuf = 40;   // 30 Min. vor dem Aufstehen / Aufstehzeit
int  aktPhase = 3;
int  stil = 0;                 // 0 Segment, 1 Rund, 2 Duenn, 3-5 Analog (klassisch, minimal, Ziffern)
int  gr   = 1;                 // Groesse 0 klein, 1 mittel, 2 gross
// Farben je Phase: 0 Schlafenszeit, 1 bald aufstehen (30 Min. vorher), 2 Aufstehzeit (1 Std.), 3 Tag
String fHex[4] = { "#c02010", "#ff8c00", "#40ff60", "#ffffff" };
uint16_t fPh[4];
bool gestenAn = true;
bool gestenUmkehr = false;     // links/rechts tauschen (Uhr steht hinter einem)
int  wischAnzahl = 2;          // 1x oder 2x wischen, damit etwas passiert
bool spiegeln   = true;
int  drehung    = 0;            // 0..3 = 0/90/180/270 Grad im Uhrzeigersinn
int  boostHell  = 100;         // Helligkeit nach Winken
struct Wecker { bool an; int hh; int mm; uint8_t tage; };   // tage: Bit0=So .. Bit6=Sa (wie tm_wday)
Wecker wecker[2] = { {false, 6, 30, 0b0111110}, {false, 8, 0, 0b1000001} };
int  weckerLautMax = 60;       // 10..100 %
int  tierWahl = T_KATZE;       // 0..4 = Tier, 5 = jeden Tag ein anderes, 6 = aus
const int TIER_WECHSEL = 5, TIER_AUS = 6;
bool katzeAn = true;           // = gerade ein Tier sichtbar (wird laufend gesetzt)
Tier tierJetzt = T_KATZE;
int  schlafWT = 19*60+30, schlafWE = 19*60+30;   // Schlafenszeit (Minuten), Werktag / Fr+Sa-Abend
int  aufWT = 6*60+45,     aufWE = 7*60+30;       // Aufstehzeit, Mo-Fr / Sa+So
const int GELB_MIN = 60;                         // so lange nach der Aufstehzeit gilt die Aufsteh-Farbe

// ---------- Zustand ----------
enum Anzeige { UHR, DATUM, WECKZEIT };
Anzeige anzeige = UHR;
unsigned long anzeigeBis = 0;
unsigned long boostBis = 0;
bool klingelt = false;
unsigned long klingelStart = 0;
unsigned long schlummerBis = 0;
int  letzteWeckMinute = -1;
String gezeichnet = "";
uint16_t zeichenFarbe = 0xFFFF;   // aktuelle Farbe (normal oder warmgelb)
KatzenModus kModus = K_WACH;
unsigned long kModusSeit = 0;
int letzterAufwachTag = -1;
int katzenSeite = 1;                 // dreht sich nach jedem Winken im Schlaf um
unsigned long reaktionSeit = 0;      // 0 = keine Reaktion

// ---------- Hilfsfunktionen fuer PWM (Core 2.x und 3.x) ----------
void pwmEinrichten() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  // feste Kanaele auf getrennten Timern (0 und 2), sonst teilen sich Licht und Buzzer einen Timer
  ledcAttachChannel(PIN_BL, 20000, 11, CH_BL);   // 11 Bit = feine Stufen ganz unten
  ledcAttachChannel(PIN_BUZ, 2000, 10, CH_BUZ);
  ledcWrite(PIN_BUZ, 0);
#else
  ledcSetup(CH_BL, 20000, 11);   ledcAttachPin(PIN_BL, CH_BL);
  ledcSetup(CH_BUZ, 2000, 10); ledcAttachPin(PIN_BUZ, CH_BUZ);
  ledcWrite(CH_BUZ, 0);
#endif
}
void blSetzen(int prozent) {
  static int zuletzt = -1;                       // nur bei Aenderung schreiben, sonst kann das Licht flackern
  prozent = constrain(prozent, 0, 100);
  if (prozent == zuletzt) return;
  zuletzt = prozent;
  // Kurve statt gerade Linie: unten sehr fein (1 % = 1/2047), oben wie gewohnt hell
  int duty = prozent >= 100 ? 2048 : prozent <= 0 ? 0 : max(1, (int)lroundf(2047.0f * powf(prozent / 100.0f, 2.2f)));
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_BL, duty);
#else
  ledcWrite(CH_BL, duty);
#endif
}
// Lautstaerke ueber das Tastverhaeltnis: 0 = still, 100 = laut (50 % Duty)
void ton(int freq, int laut) {
  int duty = freq > 0 ? map(constrain(laut, 0, 100), 0, 100, 0, 512) : 0;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  if (freq > 0) ledcChangeFrequency(PIN_BUZ, freq, 10);
  ledcWrite(PIN_BUZ, duty);
#else
  if (freq > 0) ledcSetup(CH_BUZ, freq, 10);
  ledcWrite(CH_BUZ, duty);
#endif
}

// ---------- Zeichnen ----------
void rechteck(int x, int y, int w, int h, int r) {
  if (spiegeln) x = W - x - w;
  for (int i = 0; i < drehung; i++) { int nx = W - y - h; y = x; x = nx; int t = w; w = h; h = t; }   // 90 Grad
  bild->fillRoundRect(x, y - bandY, w, h, r, zeichenFarbe);
}
void punkt(int cx, int cy, int r) {
  if (spiegeln) cx = W - 1 - cx;
  for (int i = 0; i < drehung; i++) { int nx = W - 1 - cy; cy = cx; cx = nx; }
  bild->fillCircle(cx, cy - bandY, r, zeichenFarbe);
}

// zeichnet eine Szene: bei wenig Speicher mehrmals, je ein Streifen
template <typename F> void bildZeigen(F malen) {
  for (bandY = 0; bandY < H; bandY += bandH) {
    bild->fillScreen(0x0000);
    malen();
    tft.drawRGBBitmap(0, bandY, bild->getBuffer(), W, min(bandH, H - bandY));
  }
  bandY = 0;
}

struct BildMaler : Maler {
  void tx(float& x, float& y) {
    if (spiegeln) x = W - 1 - x;
    for (int i = 0; i < drehung; i++) { float nx = W - 1 - y; y = x; x = nx; }
    y -= bandY;
  }
  void scheibe(float x, float y, float r, uint16_t c) override {
    tx(x, y);
    if (r < 0.9f) bild->drawPixel((int)lroundf(x), (int)lroundf(y), c);
    else bild->fillCircle((int)lroundf(x), (int)lroundf(y), (int)lroundf(r), c);
  }
  void dreieck(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t c) override {
    tx(x0, y0); tx(x1, y1); tx(x2, y2);
    bild->fillTriangle(lroundf(x0), lroundf(y0), lroundf(x1), lroundf(y1), lroundf(x2), lroundf(y2), c);
  }
};
BildMaler maler;

const uint8_t SEG[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
void ziffer(int x, int y, int dh, int z) {
  int dw = dh * 55 / 100, t = max(3, dh / 9), r = t / 2, half = dh / 2;
  uint8_t s = SEG[z];
  if (s & 0x01) rechteck(x + t, y, dw - 2*t, t, r);
  if (s & 0x02) rechteck(x + dw - t, y + t, t, half - t - t/2, r);
  if (s & 0x04) rechteck(x + dw - t, y + half + t/2, t, half - t - t/2, r);
  if (s & 0x08) rechteck(x + t, y + dh - t, dw - 2*t, t, r);
  if (s & 0x10) rechteck(x, y + half + t/2, t, half - t - t/2, r);
  if (s & 0x20) rechteck(x, y + t, t, half - t - t/2, r);
  if (s & 0x40) rechteck(x + t, y + half - t/2, dw - 2*t, t, r);
}

const int ZH_OHNE[3] = {50, 65, 80};     // Ziffernhoehe ohne Tier (80 = volle Breite)
const int ZH_MIT[3]  = {40, 52, 64};     // mit Tier (Ziffern unten)
const int AR_OHNE[3] = {70, 92, 114};    // Radius Analoguhr ohne Tier
const int AR_MIT[3]  = {40, 48, 56};     // mit Tier (unten)

// kleines Weckersymbol oben rechts = Wecker aktiv
void weckerEcke() { ziff::weckerSymbol(maler, W - 24, 26, 12, zeichenFarbe); }

// zeigt "AB:CD" (trenner ':') oder "AB.CD" (trenner '.'); fuehrendeNull=false laesst 0 bei A weg
void vierZiffern(int a, int b, char trenner, bool fuehrendeNull, bool trennerAn, bool weckerPunkt) {
  int g = constrain(gr, 0, 2);
  int dh = ZH_OHNE[g], y = (H - dh) / 2;
  if (katzeAn) { dh = ZH_MIT[g]; y = H - dh - 14; }   // mit Tier: Ziffern unten
  int dw = dh * 55 / 100, gap = dh / 7, mitte = dh / 4;
  int x = (W - (4 * dw + 3 * gap + mitte)) / 2;
  int st = stil >= 3 ? 1 : stil;                       // Datum/Weckzeit bei Analog in "Rund"
  float r = st == 1 ? dh / 11.0f : dh / 30.0f;
  auto zf = [&](int xx, int z) {
    if (st == 0) ziffer(xx, y, dh, z);
    else ziff::ziffer(maler, xx, y, dw, dh, z, r, zeichenFarbe);
  };
  if (a >= 10 || fuehrendeNull) zf(x, a / 10);
  x += dw + gap;  zf(x, a % 10);
  x += dw + gap;
  int pr = max(2, dh / 16), px = x + mitte / 2 - gap / 2;
  if (st == 2) pr = max(2, dh / 24);
  if (trennerAn) {
    if (trenner == ':') { punkt(px, y + dh * 30 / 100, pr); punkt(px, y + dh * 70 / 100, pr); }
    else                  punkt(px, y + dh - pr, pr);
  }
  x += mitte;     zf(x, b / 10);
  x += dw + gap;  zf(x, b % 10);
  if (weckerPunkt) weckerEcke();
}

void analogZeichnen(int hh, int mm, bool weckerPunkt) {
  int g = constrain(gr, 0, 2);
  float R = katzeAn ? AR_MIT[g] : AR_OHNE[g];
  float cy = katzeAn ? H - R - 6 : H / 2;
  ziff::analogUhr(maler, W / 2, cy, R, hh, mm, stil - 3, zeichenFarbe, weckerPunkt);
  if (weckerPunkt) weckerEcke();
}

// ---------- Katze: welcher Modus gerade? ----------
KatzenModus katzenModusFuer(const struct tm& t, bool& gelb) {
  int jetzt = t.tm_hour * 60 + t.tm_min;
  bool wochenendMorgen = (t.tm_wday == 0 || t.tm_wday == 6);
  bool wochenendAbend  = (t.tm_wday == 5 || t.tm_wday == 6);
  int auf = wochenendMorgen ? aufWE : aufWT;
  int schlaf = wochenendAbend ? schlafWE : schlafWT;
  gelb = false;
  if (jetzt < auf) return (jetzt >= auf - 30) ? K_BALD : K_SCHLAF;
  if (jetzt >= schlaf) return K_SCHLAF;
  if (jetzt < auf + GELB_MIN) {
    gelb = true;
    if (letzterAufwachTag != t.tm_yday && jetzt < auf + 2) {   // Aufwachen einmal pro Tag abspielen
      letzterAufwachTag = t.tm_yday;
      kModusSeit = millis();
      return K_AUFWACHEN;
    }
    if (kModus == K_AUFWACHEN && millis() - kModusSeit < 30000) return K_AUFWACHEN;
  }
  return K_WACH;
}

void textZeigen(const char* z1, const char* z2) {     // ungespiegelt, nur fuer Start/Fehler
  tft.fillScreen(0x0000);
  tft.setTextColor(0xFFFF); tft.setTextSize(2);
  tft.setCursor(10, 90);  tft.print(z1);
  tft.setCursor(10, 120); tft.print(z2);
}

// ---------- Speichern ----------
uint16_t hexZu565(const String& h) {
  long v = strtol(h.c_str() + 1, nullptr, 16);
  uint8_t r = (v >> 16) & 0xFF, g = (v >> 8) & 0xFF, b = v & 0xFF;
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
void wlanLaden() {
  Preferences p;
  p.begin("wlan", false);
  if (WLAN_NAME[0]) { p.putString("ssid", WLAN_NAME); p.putString("pass", WLAN_PASSWORT); }
  wlanName = p.getString("ssid", "");
  wlanPass = p.getString("pass", "");
  githubToken = p.getString("token", "");   // nur noetig, falls das Repo privat ist
  p.end();
}

void laden() {
  wlanLaden();
  prefs.begin("uhr", true);
  helligkeit = prefs.getInt("hell", 40);
  hellTag = prefs.getInt("hTag", helligkeit);
  hellBald = prefs.getInt("hBald", helligkeit); hellAuf = prefs.getInt("hAuf", helligkeit);
  fHex[3]    = prefs.getString("farbe", fHex[3]);           // alte Einzelfarbe = Tagesfarbe
  for (int i = 0; i < 4; i++) fHex[i] = prefs.getString(("f" + String(i)).c_str(), fHex[i]);
  stil       = prefs.getInt("stil", 0);
  gr         = prefs.getInt("gr", 1);
  gestenAn   = prefs.getBool("gesten", true);
  gestenUmkehr = prefs.getBool("gUmkehr", false);
  wischAnzahl  = prefs.getInt("wisch", 2);
  spiegeln   = prefs.getBool("spiegeln", true);
  drehung    = prefs.getInt("drehung", prefs.getBool("drehen", false) ? 2 : 0);
  boostHell  = prefs.getInt("boost", 100);
  weckerLautMax = prefs.getInt("laut", 60);
  tierWahl = prefs.getInt("tier", prefs.getBool("katze", true) ? T_KATZE : TIER_AUS);
  schlafWT = prefs.getInt("schlafWT", schlafWT); schlafWE = prefs.getInt("schlafWE", schlafWE);
  aufWT    = prefs.getInt("aufWT", aufWT);       aufWE    = prefs.getInt("aufWE", aufWE);
  for (int i = 0; i < 2; i++) {
    String k = String(i);
    wecker[i].an   = prefs.getBool(("w_an" + k).c_str(), wecker[i].an);
    wecker[i].hh   = prefs.getInt(("w_hh" + k).c_str(), wecker[i].hh);
    wecker[i].mm   = prefs.getInt(("w_mm" + k).c_str(), wecker[i].mm);
    wecker[i].tage = prefs.getUChar(("w_tg" + k).c_str(), wecker[i].tage);
  }
  prefs.end();
  for (int i = 0; i < 4; i++) fPh[i] = hexZu565(fHex[i]);
}
void speichern() {
  prefs.begin("uhr", false);
  prefs.putInt("hell", helligkeit); prefs.putInt("hBald", hellBald); prefs.putInt("hAuf", hellAuf); prefs.putInt("hTag", hellTag);
  for (int i = 0; i < 4; i++) prefs.putString(("f" + String(i)).c_str(), fHex[i]);
  prefs.putInt("stil", stil);           prefs.putInt("gr", gr);
  prefs.putBool("gUmkehr", gestenUmkehr); prefs.putInt("wisch", wischAnzahl);
  prefs.putBool("gesten", gestenAn);    prefs.putBool("spiegeln", spiegeln);
  prefs.putInt("drehung", drehung);      prefs.putInt("boost", boostHell);
  prefs.putInt("laut", weckerLautMax);
  prefs.putInt("tier", tierWahl);
  prefs.putInt("schlafWT", schlafWT); prefs.putInt("schlafWE", schlafWE);
  prefs.putInt("aufWT", aufWT);       prefs.putInt("aufWE", aufWE);
  for (int i = 0; i < 2; i++) {
    String k = String(i);
    prefs.putBool(("w_an" + k).c_str(), wecker[i].an);
    prefs.putInt(("w_hh" + k).c_str(), wecker[i].hh);
    prefs.putInt(("w_mm" + k).c_str(), wecker[i].mm);
    prefs.putUChar(("w_tg" + k).c_str(), wecker[i].tage);
  }
  prefs.end();
}

// ---------- Wecker ----------
// Melodie: sanfter Dreiklang aufwaerts, dann Pause
const int MEL_F[] = {784, 988, 1175, 1568, 0};
const int MEL_D[] = {180, 180, 180, 400, 900};
const int MEL_N = 5;
int melIdx = 0;
unsigned long melNaechste = 0;

void klingelnStarten() {
  klingelt = true; klingelStart = millis(); melIdx = 0; melNaechste = 0;
  schlummerBis = 0;
}
unsigned long testEnde = 0;            // Wecker-Test endet nach 10 s
void klingelnStoppen() {
  klingelt = false; ton(0, 0); testEnde = 0;
}
void klingelnSchlummern() {
  klingelt = false; ton(0, 0);
  schlummerBis = millis() + 9UL * 60UL * 1000UL;
}
void weckerAbarbeiten(const struct tm& t) {
  int jetzt = t.tm_hour * 60 + t.tm_min;
  if (!klingelt && jetzt != letzteWeckMinute) {
    for (int i = 0; i < 2; i++) {
      if (wecker[i].an && (wecker[i].tage & (1 << t.tm_wday)) &&
          wecker[i].hh == t.tm_hour && wecker[i].mm == t.tm_min && t.tm_sec < 5) {
        letzteWeckMinute = jetzt; klingelnStarten();
      }
    }
  }
  if (schlummerBis && millis() > schlummerBis) klingelnStarten();
  if (!klingelt) return;
  if (testEnde && millis() > testEnde) { klingelnStoppen(); return; }
  unsigned long dauer = millis() - klingelStart;
  if (dauer > 10UL * 60UL * 1000UL) { klingelnStoppen(); return; }   // nach 10 Min. aufhoeren
  if (millis() >= melNaechste) {
    // Lautstaerke steigt in 60 s von 10 % auf das Maximum
    int laut = map(min(dauer, 60000UL), 0, 60000, 10, weckerLautMax);
    ton(MEL_F[melIdx], laut);
    melNaechste = millis() + MEL_D[melIdx];
    melIdx = (melIdx + 1) % MEL_N;
  }
}
bool weckerAktiv() { return wecker[0].an || wecker[1].an; }

// ---------- Gesten ----------
// Gegen versehentliches Ausloesen: Sensor reicht nur ca. 5-15 cm weit,
// und es zaehlen nur "Winken" oder zweimal dieselbe Wischrichtung innerhalb von 2 Sekunden.
Gesture letzteGeste = GES_NONE;
unsigned long letzteGesteZeit = 0;
Gesture rohGeste = GES_NONE;           // jede erkannte Bewegung, fuer Anzeige + Webseite
unsigned long rohZeit = 0;
const char* GESTENNAME(Gesture g) {
  switch (g) { case GES_WAVE: return "Winken"; case GES_LEFT: return "links"; case GES_RIGHT: return "rechts";
    case GES_UP: return "hoch"; case GES_DOWN: return "runter"; case GES_FORWARD: return "nach vorn";
    case GES_BACKWARD: return "zurueck"; case GES_CLOCKWISE: return "Kreis rechts"; case GES_ANTICLOCKWISE: return "Kreis links";
    default: return "?"; }
}
bool gesteSichtbar() { return rohZeit && millis() - rohZeit < 1500; }
// kleines Zeichen oben links: Pfeil in Wischrichtung, Kreis beim Winken
void gesteZeichnen() {
  float cx = 24, cy = 26, s = 11, t = 2.2f;
  uint16_t c = zeichenFarbe;
  float dx = 0, dy = 0;
  switch (rohGeste) {
    case GES_LEFT: dx = -1; break; case GES_RIGHT: dx = 1; break;
    case GES_UP: dy = -1; break;   case GES_DOWN: dy = 1; break;
    default: break;
  }
  if (dx == 0 && dy == 0) { maler.scheibe(cx, cy, s, c); maler.scheibe(cx, cy, s - 2 * t, 0x0000); return; }
  float ex = cx + dx * s, ey = cy + dy * s;
  ziff::strich(maler, cx - dx * s, cy - dy * s, ex, ey, t, c);
  ziff::strich(maler, ex, ey, ex - dx * s * 0.6f - dy * s * 0.6f, ey - dy * s * 0.6f - dx * s * 0.6f, t, c);
  ziff::strich(maler, ex, ey, ex - dx * s * 0.6f + dy * s * 0.6f, ey - dy * s * 0.6f + dx * s * 0.6f, t, c);
}

void bestaetigteGeste(Gesture g) {
  if (klingelt) {
    if (g == GES_WAVE) klingelnSchlummern(); else klingelnStoppen();
    return;
  }
  if (schlummerBis) { schlummerBis = 0; return; }   // Schlummern abbrechen = Wecker aus fuer heute
  switch (g) {
    case GES_WAVE:
      boostBis = millis() + 10000;                                            // 10 s heller
      if ((kModus == K_SCHLAF || kModus == K_BALD) &&
          (reaktionSeit == 0 || millis() - reaktionSeit > 4500)) reaktionSeit = millis();   // schnurren + umdrehen
      break;
    case GES_LEFT: case GES_RIGHT:
      break;                                          // nur heller, kein Datum mehr
    case GES_UP: case GES_DOWN:
      anzeige = WECKZEIT; anzeigeBis = millis() + 5000; break;
    default: break;
  }
}
void gestenAbfragen() {
  if (!sensorDa || !gestenAn) return;
  static unsigned long zuletzt = 0;
  if (millis() - zuletzt < 60) return;
  zuletzt = millis();
  Gesture g = gesten.readGesture();
  if (g == GES_NONE) return;
  if (gestenUmkehr) { if (g == GES_LEFT) g = GES_RIGHT; else if (g == GES_RIGHT) g = GES_LEFT; }
  rohGeste = g; rohZeit = millis();
  if (!klingelt) boostBis = millis() + 10000;                     // jede erkannte Bewegung: 10 s heller
  Serial.printf("Geste: %s\n", GESTENNAME(g));
  if (g == GES_WAVE) { bestaetigteGeste(g); letzteGeste = GES_NONE; return; }
  if (g == GES_FORWARD || g == GES_BACKWARD || g == GES_CLOCKWISE || g == GES_ANTICLOCKWISE) return;
  if (wischAnzahl == 1 || (g == letzteGeste && millis() - letzteGesteZeit < 2000)) {
    bestaetigteGeste(g); letzteGeste = GES_NONE;
  } else {
    letzteGeste = g; letzteGesteZeit = millis();
  }
}

// ---------- Webseite ----------
const char* TAGNAME[7] = {"So","Mo","Di","Mi","Do","Fr","Sa"};
String zwei(int v) { return (v < 10 ? "0" : "") + String(v); }

String seite() {
  String s = F("<!doctype html><html lang=de><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'><title>Decken-Uhr</title><style>"
    "body{background:#000;color:#ddd;font-family:system-ui;max-width:440px;margin:20px auto;padding:0 16px}"
    "h1{font-weight:500;font-size:22px}h2{font-weight:500;font-size:17px;margin-top:28px;color:#aaa}"
    "label{display:block;margin:14px 0 6px}input[type=range]{width:100%}"
    ".tage label{display:inline-block;margin:6px 10px 0 0}"
    "select{width:100%;padding:8px;font-size:15px;background:#111;color:#ddd;border:1px solid #444;border-radius:6px}"
    ".f input{width:56px;height:36px;vertical-align:middle;margin-right:10px;border:0;background:none}"
    "button{margin-top:22px;width:100%;padding:12px;font-size:16px;background:#222;color:#fff;border:1px solid #444;border-radius:8px}"
    "</style><h1>Decken-Uhr</h1><form action=/speichern><h2>Anzeige</h2>");
  s += "<label>Helligkeit nachts (Schlafenszeit): <span id=hv>" + String(helligkeit) + "</span> %</label><input type=range name=hell min=1 max=100 value=" +
       String(helligkeit) + " oninput=\"hv.textContent=this.value;fetch('/hell?v='+this.value)\">";
  s += "<label>Helligkeit 30 Min. vor dem Aufstehen: <span id=hb>" + String(hellBald) + "</span> %</label><input type=range name=hBald min=1 max=100 value=" +
       String(hellBald) + " oninput=\"hb.textContent=this.value\">";
  s += "<label>Helligkeit zur Aufstehzeit: <span id=ha>" + String(hellAuf) + "</span> %</label><input type=range name=hAuf min=1 max=100 value=" +
       String(hellAuf) + " oninput=\"ha.textContent=this.value\">";
  s += "<label>Helligkeit tagsüber: <span id=ht>" + String(hellTag) + "</span> %</label><input type=range name=hTag min=1 max=100 value=" +
       String(hellTag) + " oninput=\"ht.textContent=this.value\">";
  s += "<label>Helligkeit nach Winken oder Wischen (10 s): <span id=bv>" + String(boostHell) + "</span> %</label><input type=range name=boost min=1 max=100 value=" +
       String(boostHell) + " oninput=\"bv.textContent=this.value\">";
  auto auswahl = [](const char* name, int wert, const char* const* texte, int n) {
    String o = String("<select name=") + name + ">";
    for (int i = 0; i < n; i++) o += "<option value=" + String(i) + (i == wert ? " selected" : "") + ">" + texte[i] + "</option>";
    return o + "</select>";
  };
  static const char* const STILE[] = {"Ziffern Segment (Wecker-Look)", "Ziffern Rund", "Ziffern Dünn",
                                      "Analog klassisch", "Analog minimal", "Analog mit 12 3 6 9"};
  static const char* const GROESSEN[] = {"klein", "mittel", "groß"};
  s += "<label>Uhr-Design</label>" + auswahl("stil", stil, STILE, 6);
  s += "<label>Größe</label>" + auswahl("gr", gr, GROESSEN, 3);
  s += String("<label><input type=checkbox name=spiegeln") + (spiegeln ? " checked" : "") + "> gespiegelt (für die Decke)</label>";
  static const char* const DREH[] = {"nicht drehen", "90° drehen", "180° drehen", "270° drehen"};
  s += "<label>Drehung</label>" + auswahl("drehung", drehung, DREH, 4);
  s += String("<label><input type=checkbox name=gesten") + (gestenAn ? " checked" : "") + "> Gestensensor an</label>";
  s += String("<label><input type=checkbox name=gUmkehr") + (gestenUmkehr ? " checked" : "") + "> Richtung links/rechts umdrehen (Uhr steht hinter mir)</label>";
  s += String("<label>Wischen bis etwas passiert</label><select name=wisch><option value=1") + (wischAnzahl == 1 ? " selected" : "") + ">1× wischen</option><option value=2" + (wischAnzahl == 2 ? " selected" : "") + ">2× wischen</option></select>";
  static const char* const PHASE[] = {"Schlafenszeit", "30 Minuten vor dem Aufstehen", "Aufstehzeit (1 Stunde)", "Tagsüber"};
  s += "<h2>Farben</h2>";
  for (int i = 0; i < 4; i++)
    s += "<label class=f><input type=color name=f" + String(i) + " value='" + fHex[i] + "'> " + PHASE[i] + "</label>";
  for (int i = 0; i < 2; i++) {
    String k = String(i);
    s += "<h2>Wecker " + String(i + 1) + "</h2>";
    s += "<label><input type=checkbox name=w_an" + k + (wecker[i].an ? " checked" : "") + "> aktiv</label>";
    s += "<input type=time name=w_zeit" + k + " value='" + zwei(wecker[i].hh) + ":" + zwei(wecker[i].mm) + "'><div class=tage>";
    for (int d = 1; d <= 7; d++) {         // Mo..So anzeigen
      int wd = d % 7;
      s += "<label><input type=checkbox name=w_t" + k + "_" + String(wd) + ((wecker[i].tage & (1 << wd)) ? " checked" : "") + ">" + TAGNAME[wd] + "</label>";
    }
    s += "</div>";
  }
  s += "<label>Weckerlautstärke (Maximum): <span id=lv>" + String(weckerLautMax) + "</span> %</label><input type=range name=laut min=10 max=100 value=" +
       String(weckerLautMax) + " oninput=\"lv.textContent=this.value\">";
  auto zeitFeld = [](const char* name, int min) {
    return String("<input type=time name=") + name + " value='" + zwei(min / 60) + ":" + zwei(min % 60) + "'>";
  };
  static const char* const TIERE[] = {"Katze", "Hund", "Hase", "Eule", "T-Rex", "Jeden Tag ein anderes", "Kein Tier"};
  s += "<h2>Tier für die Kinder</h2>";
  s += "<label>Tier</label>" + auswahl("tier", tierWahl, TIERE, 7);
  s += "<label>Schlafenszeit So–Do</label>" + zeitFeld("schlafWT", schlafWT);
  s += "<label>Schlafenszeit Fr + Sa</label>" + zeitFeld("schlafWE", schlafWE);
  s += "<label>Aufstehen Mo–Fr</label>" + zeitFeld("aufWT", aufWT);
  s += "<label>Aufstehen Sa + So</label>" + zeitFeld("aufWE", aufWE);
  s += F("<p style='color:#777;font-size:13px'>Das Tier schläft bis zur Aufstehzeit, 30 Minuten vorher blinzelt es. "
         "Zur Aufstehzeit wacht es auf und streckt sich. Die Farben oben wechseln mit diesen Zeiten, auch ohne Tier.</p>");
  s += F("<button>Speichern</button></form><button onclick=\"fetch('/test')\">Wecker 10 Sekunden testen</button> <button onclick=\"fetch('/aus')\">Wecker aus</button>"
         "<h2>Gestensensor</h2><p id=gs style='font-size:14px'>...</p><p style='color:#777;font-size:13px'>Jede erkannte Bewegung zeigt die Uhr 1,5 s lang oben links als Pfeil (Wischen) oder Kreis (Winken).</p>"
         "<script>setInterval(()=>fetch('/geste').then(r=>r.text()).then(t=>gs.textContent=t),1000)</script>");
  s += "<h2>Software</h2><p style='font-size:14px'>Version " + String(FIRMWARE_VERSION) + " · Update: " + updateStatus + "</p>";
  s += F("<button onclick=\"this.textContent='Suche ... (bei Update startet die Uhr neu)';fetch('/update').then(()=>setTimeout(()=>location.reload(),1500))\">Jetzt nach Update suchen</button>"
         "<p style='color:#777;font-size:13px;margin-top:24px'>Gesten: einmal winken = 10 s heller (schläft das Tier, schnurrt es, dreht sich um und schläft weiter) · "
         "jede Bewegung = 10 s heller · hoch/runter wischen = nächste Weckzeit (1× oder 2×, siehe Einstellung). "
         "Wecker klingelt: winken = 9 Min. schlummern, 2× wischen = aus.</p></html>");
  return s;
}

void webEinrichten() {
  server.on("/", [] { server.send(200, "text/html", seite()); });
  server.on("/hell", [] {
    helligkeit = constrain(server.arg("v").toInt(), 1, 100);
    server.send(200, "text/plain", "ok");
  });
  server.on("/update", [] {
    server.send(200, "text/plain", "ok");
    delay(100);
    updateSuchen();
  });
  server.on("/aus", [] { klingelnStoppen(); schlummerBis = 0; server.send(200, "text/plain", "ok"); });
  server.on("/geste", [] {
    String t = !sensorDa ? "nicht gefunden. I2C-Suche: " + i2cInfo : !gestenAn ? "ausgeschaltet"
             : rohZeit == 0 ? "gefunden, noch keine Geste erkannt"
             : "gefunden, zuletzt: " + String(GESTENNAME(rohGeste)) + " vor " + String((millis() - rohZeit) / 1000) + " s";
    server.send(200, "text/plain", t);
  });
  server.on("/test", [] {
    klingelnStarten(); klingelStart = millis() - 50000;   // sofort fast volle Lautstaerke
    testEnde = millis() + 10000;
    server.send(200, "text/plain", "ok");
  });
  server.on("/speichern", [] {
    helligkeit = constrain(server.arg("hell").toInt(), 1, 100);
    if (server.hasArg("hTag"))  hellTag  = constrain(server.arg("hTag").toInt(), 1, 100);
    if (server.hasArg("hBald")) hellBald = constrain(server.arg("hBald").toInt(), 1, 100);
    if (server.hasArg("hAuf"))  hellAuf  = constrain(server.arg("hAuf").toInt(), 1, 100);
    boostHell  = constrain(server.arg("boost").toInt(), 1, 100);
    for (int i = 0; i < 4; i++) {
      String h = server.arg("f" + String(i));
      if (h.length() == 7 && h[0] == '#') { fHex[i] = h; fPh[i] = hexZu565(h); }
    }
    stil = constrain(server.arg("stil").toInt(), 0, 5);
    gr   = constrain(server.arg("gr").toInt(), 0, 2);
    gestenAn = server.hasArg("gesten");
    gestenUmkehr = server.hasArg("gUmkehr");
    wischAnzahl = server.arg("wisch").toInt() == 1 ? 1 : 2;
    spiegeln = server.hasArg("spiegeln");
    drehung  = constrain(server.arg("drehung").toInt(), 0, 3);
    weckerLautMax = constrain(server.arg("laut").toInt(), 10, 100);
    tierWahl = constrain(server.arg("tier").toInt(), 0, 6);
    auto zeit = [](const String& z, int alt) { return z.length() >= 5 ? z.substring(0, 2).toInt() * 60 + z.substring(3, 5).toInt() : alt; };
    schlafWT = zeit(server.arg("schlafWT"), schlafWT); schlafWE = zeit(server.arg("schlafWE"), schlafWE);
    aufWT    = zeit(server.arg("aufWT"), aufWT);       aufWE    = zeit(server.arg("aufWE"), aufWE);
    for (int i = 0; i < 2; i++) {
      String k = String(i);
      wecker[i].an = server.hasArg("w_an" + k);
      String z = server.arg("w_zeit" + k);
      if (z.length() >= 5) { wecker[i].hh = z.substring(0, 2).toInt(); wecker[i].mm = z.substring(3, 5).toInt(); }
      uint8_t m = 0;
      for (int wd = 0; wd < 7; wd++) if (server.hasArg("w_t" + k + "_" + String(wd))) m |= (1 << wd);
      wecker[i].tage = m;
    }
    speichern();
    gezeichnet = "";
    server.sendHeader("Location", "/");
    server.send(303);
  });
  server.begin();
}

// naechste Weckzeit (fuer Anzeige per Geste); -1 wenn keine
int naechsteWeckzeit(const struct tm& t) {
  int jetzt = t.tm_wday * 1440 + t.tm_hour * 60 + t.tm_min, best = -1, bestAbst = 99999;
  for (int i = 0; i < 2; i++) {
    if (!wecker[i].an) continue;
    for (int wd = 0; wd < 7; wd++) {
      if (!(wecker[i].tage & (1 << wd))) continue;
      int z = wd * 1440 + wecker[i].hh * 60 + wecker[i].mm;
      int abst = (z - jetzt + 7 * 1440) % (7 * 1440);
      if (abst == 0) abst = 7 * 1440;
      if (abst < bestAbst) { bestAbst = abst; best = wecker[i].hh * 60 + wecker[i].mm; }
    }
  }
  return best;
}


// ---------- Uhrzeit ----------
// Ausweichweg, falls NTP (Port 123) im Netz nicht durchkommt: Uhrzeit aus dem
// "Date"-Kopf einer normalen Webseite holen (Port 80).
long tageSeit1970(int j, int m, int t) {
  j -= m <= 2;
  long era = (j >= 0 ? j : j - 399) / 400;
  long yoe = j - era * 400;
  long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + t - 1;
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

bool zeitPerHttp() {
  const char* seiten[] = { "http://www.google.com/", "http://www.msftconnecttest.com/connecttest.txt", "http://neverssl.com/" };
  for (const char* url : seiten) {
    HTTPClient http;
    http.setTimeout(4000);
    if (!http.begin(url)) continue;
    const char* koepfe[] = { "Date" };
    http.collectHeaders(koepfe, 1);
    int code = http.GET();
    String d = http.header("Date");      // z.B. "Fri, 18 Dec 2026 12:30:00 GMT"
    http.end();
    Serial.printf("HTTP-Zeit %s -> %d '%s'\n", url, code, d.c_str());
    if (code <= 0 || d.length() < 25) continue;
    int tag, jahr, hh, mi, ss; char mon[4] = {0};
    if (sscanf(d.c_str() + 5, "%d %3s %d %d:%d:%d", &tag, mon, &jahr, &hh, &mi, &ss) != 6) continue;
    const char* mn = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char* f = strstr(mn, mon);
    if (!f || jahr < 2024) continue;
    int monat = (f - mn) / 3 + 1;
    time_t e = (time_t)tageSeit1970(jahr, monat, tag) * 86400L + hh * 3600L + mi * 60L + ss;
    struct timeval tv = { e, 0 };
    settimeofday(&tv, nullptr);
    return true;
  }
  return false;
}

bool zeitDa() { struct tm t; return getLocalTime(&t, 10); }

void zeitHolen() {
  textZeigen("Hole Uhrzeit", "...");
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "de.pool.ntp.org", "pool.ntp.org", "time.google.com");
  for (int i = 0; i < 40 && !zeitDa(); i++) delay(250);           // 10 s NTP
  if (!zeitDa() && WiFi.status() == WL_CONNECTED) {
    // 2. Versuch: Router als Zeitserver
    String gw = WiFi.gatewayIP().toString();
    static char gwPuffer[20]; strncpy(gwPuffer, gw.c_str(), sizeof(gwPuffer) - 1);
    configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", gwPuffer, "time.google.com", "ptbtime1.ptb.de");
    for (int i = 0; i < 20 && !zeitDa(); i++) delay(250);
  }
  if (!zeitDa() && WiFi.status() == WL_CONNECTED) zeitPerHttp();
  Serial.println(zeitDa() ? "5 Uhrzeit OK" : "5 Keine Uhrzeit");
  if (!zeitDa()) textZeigen("Keine Uhrzeit", "versuche weiter");
}

// ---------- Update ueber WLAN ----------
long versionsZahl(const String& v) {            // "1.12" -> 1012
  int p = v.indexOf('.');
  if (p < 0) return v.toInt() * 1000;
  return v.substring(0, p).toInt() * 1000 + v.substring(p + 1).toInt();
}
void updateSuchen() {
  if (WiFi.status() != WL_CONNECTED) { updateStatus = "kein WLAN"; return; }
  WiFiClientSecure client;
  client.setInsecure();                          // kein Zertifikats-Check, reicht fuer eine Uhr
  HTTPClient http;
  http.setTimeout(8000);
  http.begin(client, String(UPDATE_URL) + "version.txt?t=" + String(millis()));
  if (githubToken.length()) http.addHeader("Authorization", "token " + githubToken);
  int code = http.GET();
  String neu = code == 200 ? http.getString() : "";
  http.end();
  neu.trim();
  Serial.printf("Update: GitHub-Version '%s', eigene %s (HTTP %d)\n", neu.c_str(), FIRMWARE_VERSION, code);
  if (code != 200) { updateStatus = "GitHub nicht erreichbar (HTTP " + String(code) + ")"; return; }
  if (versionsZahl(neu) <= versionsZahl(FIRMWARE_VERSION)) { updateStatus = "aktuell (GitHub " + neu + ")"; return; }
  textZeigen("Update auf", (String("Version ") + neu + " ...").c_str());
  blSetzen(max(helligkeit, 20));
  ton(0, 0);
  httpUpdate.rebootOnUpdate(true);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  if (githubToken.length()) httpUpdate.setAuthorization("token " + githubToken);
#endif
  t_httpUpdate_return r = httpUpdate.update(client, String(UPDATE_URL) + "decken_uhr.bin?v=" + neu);
  if (r == HTTP_UPDATE_FAILED) {
    updateStatus = "Update fehlgeschlagen: " + httpUpdate.getLastErrorString();
    Serial.println(updateStatus);
    gezeichnet = "";
  }
}

// ---------- Start ----------
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nDecken-Uhr v0.9 startet");
  laden();
  Serial.println("1 Einstellungen geladen");
  pwmEinrichten();
  blSetzen(helligkeit);
  Serial.println("2 Hintergrundlicht an");

  // 240x240 braucht 115 KB am Stueck; gibt es die nicht, in Streifen zeichnen
  const int BAENDER[] = {240, 120, 80, 60, 40};
  for (int bh : BAENDER) {
    bild = new GFXcanvas16(W, bh);
    if (bild->getBuffer()) { bandH = bh; break; }
    delete bild; bild = nullptr;
  }
  Serial.printf("Zwischenbild %d Zeilen, freier Speicher %u, groesster Block %u\n",
                bild ? bandH : 0, ESP.getFreeHeap(), ESP.getMaxAllocHeap());
  if (!bild) { textZeigen("Fehler:", "kein Speicher"); while (true) delay(1000); }
  SPI.begin(PIN_CLK, -1, PIN_DIN, PIN_CS);
  tft.init(240, 240);
  tft.setRotation(0);
  textZeigen("Decken-Uhr v0.9", "WLAN ...");
  Serial.println("3 Display bereit");

  sensorSuchen();
  Serial.println(sensorDa ? "Gestensensor OK" : "Kein Gestensensor gefunden");

  Serial.printf("4 WLAN verbinden mit '%s' ...\n", wlanName.c_str());
  if (wlanName.length() == 0) Serial.println("  Kein WLAN gespeichert! Oben im Sketch WLAN_NAME/WLAN_PASSWORT eintragen und per USB flashen.");
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                          // kein WLAN-Stromsparen: vermeidet Strompulse, die das Licht flackern lassen
  WiFi.setHostname("decken-uhr");
  WiFi.setAutoReconnect(true);
  WiFi.begin(wlanName.c_str(), wlanPass.c_str());
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(250);
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("IP: "); Serial.println(WiFi.localIP());
    textZeigen("IP:", WiFi.localIP().toString().c_str());
    MDNS.begin("decken-uhr");
    delay(3000);
  } else {
    textZeigen("Kein WLAN", "Name/Passwort?");
    delay(5000);
  }
  webEinrichten();                               // Webseite immer starten, auch wenn das WLAN erst spaeter kommt
  zeitHolen();
  updateSuchen();
}

// WLAN weg? alle 30 s neu verbinden; die Uhr laeuft dabei weiter. Neustart nur, wenn nach 10 Min. auch keine Uhrzeit da ist
void wlanPruefen() {
  static unsigned long wegSeit = 0, versuch = 0;
  static bool warWeg = false;
  if (wlanName.length() == 0) return;
  if (WiFi.status() == WL_CONNECTED) {
    if (warWeg) { Serial.println("WLAN wieder da"); MDNS.end(); MDNS.begin("decken-uhr"); warWeg = false; }
    wegSeit = 0; return;
  }
  if (!wegSeit) { wegSeit = millis(); versuch = millis(); warWeg = true; Serial.println("WLAN weg"); }
  if (millis() - versuch > 30000) {
    versuch = millis();
    Serial.println("WLAN: neuer Verbindungsversuch");
    WiFi.disconnect();
    WiFi.begin(wlanName.c_str(), wlanPass.c_str());
  }
  if (millis() - wegSeit > 600000UL && !klingelt && !zeitDa()) {   // nur wenn auch keine Uhrzeit da ist Serial.println("WLAN: Neustart"); delay(100); ESP.restart(); }
}

void loop() {
  server.handleClient();
  wlanPruefen();
  static unsigned long sensorVersuch = 0;              // Sensor nachstecken geht ohne Neustart
  if (!sensorDa && millis() - sensorVersuch > 30000) { sensorVersuch = millis(); sensorSuchen(); }
  gestenAbfragen();

  struct tm t;
  if (!getLocalTime(&t, 10)) {
    static unsigned long letzterVersuch = 0;
    if (WiFi.status() == WL_CONNECTED && millis() - letzterVersuch > 30000) {
      letzterVersuch = millis();
      zeitPerHttp();
    }
    delay(20); return;
  }
  weckerAbarbeiten(t);
  static int updateTag = -1;                     // jeden Mittag um 12 Uhr nach Updates schauen
  if (t.tm_hour == 12 && t.tm_min == 0 && updateTag != t.tm_yday && !klingelt) { updateTag = t.tm_yday; updateSuchen(); }

  if (anzeige != UHR && millis() > anzeigeBis) anzeige = UHR;
  bool hell = klingelt || millis() < boostBis;
  int grund = aktPhase == 1 ? hellBald : aktPhase == 2 ? hellAuf : aktPhase == 3 ? hellTag : helligkeit;
  blSetzen(hell ? max(grund, boostHell) : grund);

  // Inhalt bestimmen, nur neu zeichnen wenn sich etwas aendert
  String soll; int a, b; char tr = ':'; bool nullVorn = false, trAn = true;
  if (anzeige == DATUM) { a = t.tm_mday; b = t.tm_mon + 1; tr = '.'; nullVorn = false; }
  else if (anzeige == WECKZEIT) {
    int n = naechsteWeckzeit(t);
    if (n < 0) { a = 0; b = 0; trAn = false; nullVorn = true; }   // 00 00 = kein Wecker
    else { a = n / 60; b = n % 60; }
  } else {
    a = t.tm_hour; b = t.tm_min;
    if (klingelt) trAn = (t.tm_sec % 2 == 0);                       // Doppelpunkt blinkt beim Klingeln
  }
  bool gelb = false;
  KatzenModus m = katzenModusFuer(t, gelb);
  if (m != kModus) { if (m != K_AUFWACHEN) kModusSeit = millis(); kModus = m; }
  int phase = gelb ? 2 : (m == K_SCHLAF ? 0 : (m == K_BALD ? 1 : 3));
  zeichenFarbe = fPh[phase]; aktPhase = phase;
  // welches Tier? "jeden Tag ein anderes" wechselt morgens zur Aufstehzeit
  if (tierWahl == TIER_AUS) katzeAn = false;
  else {
    katzeAn = true;
    if (tierWahl == TIER_WECHSEL) {
      int auf = (t.tm_wday == 0 || t.tm_wday == 6) ? aufWE : aufWT;
      int tag = t.tm_yday + t.tm_year * 366 - ((t.tm_hour * 60 + t.tm_min) < auf ? 1 : 0);
      tierJetzt = (Tier)(tag % T_ANZAHL);
    } else tierJetzt = (Tier)tierWahl;
  }
  bool analog = stil >= 3 && anzeige == UHR;

  if (katzeAn) {
    // Animation: etwa 12 Bilder pro Sekunde
    static unsigned long letztesBild = 0;
    if (millis() - letztesBild < 80) { delay(2); return; }
    letztesBild = millis();
    float tR = -1;
    if (reaktionSeit) {
      tR = (millis() - reaktionSeit) / 1000.0f;
      if (tR >= 4.5f) { katzenSeite = -katzenSeite; reaktionSeit = 0; tR = -1; }
    }
    float oy = (analog && gr == 2) ? 70 : 78;
    float tS = millis() / 1000.0f, tM = (millis() - kModusSeit) / 1000.0f;
    bildZeigen([&] {
      tierZeichnen(maler, tierJetzt, kModus, tS, tM, zeichenFarbe, 120, oy, katzenSeite, tR);
      if (analog) analogZeichnen(a, b, weckerAktiv());
      else vierZiffern(a, b, tr, nullVorn, trAn, anzeige == UHR && weckerAktiv());
      if (gesteSichtbar()) gesteZeichnen();
    });
    static bool ersteMeldung = true;
    if (ersteMeldung) { Serial.printf("6 erstes Bild gezeichnet (%lu ms)\n", millis() - letztesBild); ersteMeldung = false; }
    return;
  }
  soll = String(anzeige) + "|" + a + "|" + b + "|" + trAn + "|" + phase + "|" + stil + "|" + gr + "|" + drehung + "|" + spiegeln
       + "|" + (gesteSichtbar() ? (int)rohGeste : -1);
  if (soll != gezeichnet) {
    bildZeigen([&] {
      if (analog) analogZeichnen(a, b, weckerAktiv());
      else vierZiffern(a, b, tr, nullVorn, trAn, anzeige == UHR && weckerAktiv());
      if (gesteSichtbar()) gesteZeichnen();
    });
    gezeichnet = soll;
    Serial.println("6 Bild gezeichnet");
  }
  delay(10);
}

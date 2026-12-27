// Projekt:  The Bo Twins (Base und Orbit), FELDTEST-Firmware v14 (Update per Bluetooth, Landungsmarke, Aufzeichnung ohne Handy, Kurznachrichten, Helligkeit, Dunkelmodus, Ladeanzeige)
// Autor:    Claude im Auftrag von Erich
// Letzte Aenderung: 2026-12-27 18:45
// Historie:
//   v1 2026-11-05 17:40  Erste Version: Feldtest-Anzeige (LED-Leisten) plus Bluetooth-Datenstrom ans Handy
//                        (BME280, GPS, Akku, USB) und LoRa-Test (jedes Geraet sendet alle 5 s ein Paket und hoert sonst zu)
//   v2 2026-11-05 21:30  Hoertest eingebaut, ein Sketch statt zwei: Standard ist nur Hoeren (wechselt zwischen 5 Funkprofilen),
//                        gesendet wird nur, wenn ein anderes Bo-Twins-Geraet gehoert wurde oder das Handy "Senden" einschaltet;
//                        Fremdpakete (Meshtastic, LoRaWAN) gehen per Bluetooth ans Handy
//   v3 2026-11-05 22:10  BME280-Suche: I2C-Scan beim Start, Adresse 0x76 und 0x77, Wire mit 100 kHz
//   v4 2026-11-06 08:40  Neue Daten: GPS-Geschwindigkeit und Kurs (RMC), HDOP, Paketnummern, Position des Gegenstuecks im LoRa-Paket,
//                        Firmware-Version; groessere Bluetooth-Pakete (MTU), damit die Datenzeile nicht blockiert
//   v5 2026-11-06 09:30  Geschwindigkeit und Kurs zusaetzlich aus den Positionen der letzten 1 bis 3,5 s berechnet (das GPS-Modul
//                        glaettet stark und hinkt hinterher); Bluetooth-Signalstaerke (RSSI der Verbindung) in der Datenzeile
//   v6 2026-11-06 10:05  Fremdpakete mit falscher Pruefsumme werden nur noch als Signal gezaehlt (ohne Inhalt; in der ersten Fahrt zeigten sie
//                        denselben Inhalt und dieselben Werte wie ein frueheres Paket, vermutlich ein veralteter Puffer); Fremdpakete mit gleichem Inhalt und gleichen Werten wie das letzte werden unterdrueckt
//   v7 2026-11-25 19:10  Feldtest Tempelhofer Feld: (1) BME280 im Forced Mode 1x pro Sekunde, Filter aus (weniger Eigenerwaermung,
//                        schnellere Reaktion); (2) LoRa-Paket enthaelt jetzt Hoehe, Temperatur, Feuchte, Druck und Akku, damit das Handy an
//                        der Base das Vertikalprofil des Orbits sieht; (3) Dauersenden (AUTO_SEND): beide Geraete senden von Anfang an alle
//                        5 s, kein Hoeren auf Fremdprofilen mehr; (4) Fehler behoben: das Sendeende loeste einen Scheinempfang aus
//                        (alter Puffer, Gegenstueck erschien als gehoert und Zaehler stimmten nicht); (5) Bluetooth-Datenzeile um
//                        Werte des Gegenstuecks erweitert (Felder 34 bis 38, am Ende angehaengt, alte Felder unveraendert)
//   v7a 2026-11-26 15:45 Akku-Dauertest: alles wie v7, dazu Protokoll im internen Flash (LittleFS, alle 30 s eine Zeile mit Akku-
//                        spannung, USB, Temperatur, Funkzaehler; jede Zeile wird sofort gesichert), Serial-Befehle dump / clear / status,
//                        Abschaltung bei leerem Akku (unter 3000 mV 60 s lang ohne USB: Eintrag im Protokoll, dann Tiefschlaf)
//   v7b 2026-11-27 18:20 Akku-LED-Leiste nach der gemessenen Entladekurve (Orbit, 0 Grad, 20,9 h): jede LED steht etwa 3 h
//                        (Stufen 3980/3900/3780/3670/3560/3470/3360 mV statt linear 3300 bis 4200 mV), mit 20 mV Hysterese
//                        gegen Flackern beim Hochgehen; Farben: 4 bis 8 LEDs gruen, 3 LEDs orange (ca. 9 h Rest), 1 bis 2 LEDs rot
//   v11  2026-12-17 22:00 Geraetename (bis 12 Zeichen, im Geraet gespeichert, Befehl NM<Name> vom Handy): erscheint im Bluetooth-Namen (BoTwins-Orbit <Name>), wird dem Gegenstueck per Funkpaket NM mitgeteilt (alle 2 min), Datenzeile Feld 41 eigener Name, Feld 42 Name des Gegenstuecks
//   v13  2026-12-27 17:00 Befehl MK (Marke "Landung"): die App schickt ihn bei "Boden neu setzen" (Zwischenlandung); das Geraet schreibt eine Zeile "# Landung,<Sekunden>" in den laufenden Track
//   v14  2026-12-27 18:45 Firmware-Update per Bluetooth (OTA): Befehle OB<Groesse>,<CRC32> (Beginn), danach rohe Datenbytes, OX (Abbruch); das Geraet
//                        antwortet OR (bereit/abgelehnt), OA (Fortschritt), OE (Ende). Pruefsumme (CRC32) wird vor dem Umschalten geprueft; bei Fehler,
//                        Abbruch, Verbindungsverlust oder 20 s Stille bleibt die alte Firmware aktiv. Abgelehnt wird in Bewegung (ueber 3 km/h) und bei leerem Akku.
//   v12  2026-12-27 15:30 Fahrt-Aufzeichnung im Flash ohne Handy (DAT-09): ab dem ersten GPS-Fix jede Sekunde eine Zeile (GPS-Zeit im Kopf, Position, Hoehe, kmh, Temperatur, Feuchte, Druck, Akku, RSSI) in /trk_<Nr>.csv; die Zeilen werden im Speicher gesammelt und alle 5 min in den Flash geschrieben;
//                        jedes Einschalten beginnt einen neuen Track; ist der Flash voll, wird der aelteste Track geloescht; Abruf per Bluetooth (TL Liste, TG<Nr> laden, TD<Nr> loeschen) und per USB (tracks, dumptrk <Nr>); Datenzeile Feld 43 = laufende Track-Nummer
//   v10b 2026-12-15 16:10 Bluetooth-Name (BoTwins-Base / BoTwins-Orbit) steht jetzt im Werbepaket, Dienst-UUID in der Scan-Antwort
//   v10a 2026-11-30 13:55 Compilerfehler behoben: sendRaw() uebergab const String an radio.transmit(String&); jetzt lokale Kopie
//   v10 2026-11-29 21:10 Kurznachrichten bis 200 Byte (160 Zeichen) zwischen Base und Orbit per LoRa: Handy -> Geraet "M<id>,<Text>", Funkpaket
//                        "MG,Rolle,Id,Text", Empfangsbestaetigung "AK,Rolle,Id" vom Gegenstueck, Lesebestaetigung "RD,Rolle,Id" (Handy -> "R<id>");
//                        bis zu 8 Sendeversuche mit wachsendem Abstand (3, 6, 12, 24, dann 30 s), danach Meldung "nicht zugestellt"; Doppelte werden
//                        erkannt (nur einmal angezeigt, aber wieder bestaetigt); die letzten 5 empfangenen Nachrichten merkt sich das Geraet und
//                        liefert sie nach dem Verbinden des Handys (Handy-Seite: Zeile "N,Id,Rolle,Text"); LEDs blitzen bei neuer Nachricht
//                        magenta (nicht im Dunkelmodus)
//   v9  2026-11-29 19:40 Helligkeit der LEDs in 4 Stufen (hell 26, mittel 10, wenig 3, aus 0), per Handy-Befehl L0..L3, im Geraet gespeichert (bleibt nach
//                        Neustart); Dunkelmodus: alle LEDs aus, nur bei fast leerem Akku (1 bis 2 LEDs) blinkt alle 5 s kurz eine rote LED;
//                        Farben: Rot nur noch fuer letzte Akku-LED (blinkt) und fuer kein GPS (Lauflicht), 2 und 3 LEDs orange;
//                        Ladeanzeige: mit USB bleibt die Akku-Leiste gruen und die oberste LED blinkt gruen (bei vollem Akku Dauerlicht);
//                        Abschaltung bei leerem Akku abgeschaltet (SHUTDOWN_MV 0, die Schutzschaltung der Zelle uebernimmt); Datenzeile um Feld 40
//                        (LED-Stufe 0..3) erweitert
//   v8  2026-11-27 19:30 Satellitenzahl des Gegenstuecks: LoRa-Paket um ein Feld erweitert (Anzahl Satelliten am Ende), Bluetooth-Datenzeile
//                        um Feld 39 (gegenSats) am Ende erweitert, alte Felder unveraendert; aeltere Geraete ohne das Feld bleiben kompatibel ("-")
//
// AKKU-DAUERTEST: Akku voll laden, USB abstecken (es darf nur der Akku versorgen), Board neu starten (Reset), aufhaengen.
//   Danach das Board laeuft von allein, Handy und Bluetooth sind nicht noetig. Ende: Board an USB, Serial Monitor 115200 Baud,
//   dann "dump" eintippen (Enter). Die Tabelle in eine Datei kopieren. "clear" loescht das Protokoll, "status" zeigt Fuellstand.
//   Update per Bluetooth (ab v14): braucht ein Partitionsschema MIT zwei Programmplaetzen (OTA). "8M with spiffs (3MB APP/1.5MB SPIFFS)" hat sie.
//   Beim ersten Aufspielen von v14 per USB bitte genau dieses Schema einstellen und Flash Size = 8MB. Danach geht das Update ueber die Feld-App
//   (Einstellungen -> Tracker Firmware Update, Datei: in der Arduino IDE "Sketch -> Kompilierte Binaerdatei exportieren", die Datei *.ino.bin, NICHT *.merged.bin).
//   Arduino IDE: Tools -> Partition Scheme -> "8M with spiffs (3MB APP/1.5MB SPIFFS)" (oder ein anderer Eintrag mit SPIFFS)
//   Nach der Abschaltung: Reset-Taste druecken oder Akku abstecken und neu stecken, dann laeuft es wieder.
//
// Board:  XIAO_ESP32S3, Tools -> USB CDC On Boot = Enabled
// Bibliotheken (Library Manager):
//   FastLED, NimBLE-Arduino (h2zero), RadioLib (jgromes),
//   Adafruit BME280 Library (mit Adafruit Unified Sensor und Adafruit BusIO)
//
// NimBLE-Arduino ab Version 2.0 (Callback-Signaturen mit NimBLEConnInfo).
// ACHTUNG: Das Wio-SX1262 darf nie ohne angeschlossene 868-MHz-Antenne senden.
//
// LoRa-Verhalten: nur Hoeren, solange kein anderes Bo-Twins-Geraet gehoert wird. Alle 10 s wechselt das Profil:
//   Bo Twins (869,525 MHz SF7), Meshtastic EU868 LongFast, LoRaWAN 868,1 / 868,3 / 868,5 MHz SF7.
//   Wird ein Bo-Twins-Paket gehoert, bleibt das Geraet auf dem Bo-Twins-Profil, antwortet alle 5 s und sendet weiter,
//   solange das Gegenstueck in den letzten 30 s zu hoeren war. Mit dem Knopf "Senden" auf der Testseite kann man das
//   erste Geraet manuell zum Senden bringen (sonst finden sich zwei Geraete nie).
// Rolle: D0 mit GND gebrueckt = BASE, offen = ORBIT (nur Name und Anzeige, beide machen dasselbe).
// LED-Leisten wie im Feldtest: Leiste 1 Akku, Leiste 2 GPS.
//   LoRa: Leiste 1 leuchtet kurz cyan, wenn ein Paket von dem anderen Geraet empfangen wurde.
// Bluetooth: Name BoTwins-Base oder BoTwins-Orbit, Nordic-UART-Dienst, eine Datenzeile pro Sekunde:
//   D,ms,temp,feuchte,druck,fix,sats,lat,lon,hoehe,akkumV,usb,rolle,loraTx,loraRx,rssi,snr,alterRxS,rolleGegenstelle,profil,sendemodus,
//     kmh,kurs,hdop,txSeq,rxSeq,gegenLat,gegenLon,fremdGesamt,version,kmhPos,kursPos,bleRssi,
//     gegenHoehe,gegenTemp,gegenFeuchte,gegenDruck,gegenAkkumV,gegenSats,ledStufe,eigenerName,GegenName,trackNr (0 = keine Aufzeichnung)     (Werte des Gegenstuecks aus dem letzten LoRa-Paket)
//   F,ms,profil,laenge,rssi,snr,crcOk,hexAnfang       (Fremdpaket gehoert)
// Befehle vom Handy (Zeichen auf der RX-Eigenschaft): S1 = Senden einschalten, S0 = ausschalten,
//   L0 = LEDs hell, L1 = mittel, L2 = wenig, L3 = aus (Dunkelmodus), wird im Geraet gespeichert,
//   TL = Liste der Tracks im Geraet (Antwort TL,nr,bytes,laeuft  je Track, dann TE), TG<nr> = Track laden (Antwort G,nr,zeile ... dann GE,nr,anzahl), TD<nr> = Track loeschen (Antwort TX,nr,1 oder 0),
//   M<id>,<Text> = Nachricht senden (Id 1..65535 vom Handy vergeben), R<id> = Nachricht der Gegenstelle als gelesen melden
// Zeilen ans Handy zusaetzlich: N,id,rolle,text (neue Nachricht von Gegenstelle B oder O),
//   A,id,code (Zustand einer gesendeten Nachricht: 0 per Funk gesendet, 1 beim Gegenstueck angekommen, 2 dort gelesen, 9 nicht zugestellt)

#include <Wire.h>
#include <SPI.h>
#include <FastLED.h>
#include <NimBLEDevice.h>
#include <RadioLib.h>
#include <Adafruit_BME280.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <Update.h>                // Schreiben des neuen Programms in den zweiten Programmplatz (OTA)

// ---------- Pins ----------
#define FW_VERSION  "v14"

#define PIN_ROLE    D0
#define LED_GPIO    2      // D1 = GPIO2
#define PIN_BAT     D2
#define PIN_USB     D3
#define PIN_SDA     D4
#define PIN_SCL     D5
#define PIN_GPS_TX  D6
#define PIN_GPS_RX  D7
// Wio-SX1262 auf dem XIAO ESP32-S3 (Seeed): SPI D8..D10, Rest ueber den B2B-Stecker
#define LORA_SCK    7      // D8
#define LORA_MISO   8      // D9
#define LORA_MOSI   9      // D10
#define LORA_NSS    41
#define LORA_DIO1   39
#define LORA_RST    42
#define LORA_BUSY   40
#define LORA_RXEN   38

// ---------- LoRa-Parameter ----------
#define LORA_POWER_DBM  10         // niedrig halten, zum Testen reicht das
#define AUTO_SEND       1          // 1 = beide Geraete senden von Anfang an (Feldtest), 0 = erst hoeren wie in v6
#define LORA_PERIOD_MS  5000       // plus 0..1000 ms Zufall, damit beide nicht im Gleichtakt senden
#define DWELL_MS        10000UL    // so lange hoert jedes Profil beim reinen Hoeren
#define PEER_TIMEOUT_MS 30000UL    // so lange gilt ein Bo-Twins-Gegenstueck als aktiv

struct Profile { const char* name; float mhz; float bw; uint8_t sf; uint8_t sync; uint16_t preamble; };
const Profile PROFILES[] = {
  { "Bo Twins 869,525 MHz SF7", 869.525f, 125.0f,  7, 0x12,  8 },   // Profil 0, eigenes Protokoll im Band 869,4 bis 869,65 MHz
  { "Meshtastic EU868 LongFast", 869.525f, 250.0f, 11, 0x2B, 16 },
  { "LoRaWAN 868,1 MHz SF7",     868.100f, 125.0f,  7, 0x34,  8 },
  { "LoRaWAN 868,3 MHz SF7",     868.300f, 125.0f,  7, 0x34,  8 },
  { "LoRaWAN 868,5 MHz SF7",     868.500f, 125.0f,  7, 0x34,  8 },
};
const int NPROF = sizeof(PROFILES) / sizeof(PROFILES[0]);

// ---------- LEDs ----------
#define LEDS_PER_BAR   8
#define NUM_LEDS       (2 * LEDS_PER_BAR)
const uint8_t LED_BRIGHT_LEVEL[4] = {26, 10, 3, 0};   // 0 hell, 1 mittel, 2 wenig, 3 aus (Dunkelmodus)
#define LED_BLINK_BRIGHT 10         // Helligkeit des Akku-Blitzes im Dunkelmodus
#define CHASE_STEP_MS  50
// Stufen nach der gemessenen Entladekurve: mindestens so viele mV braucht es fuer 2, 3, ... 8 LEDs (eine LED immer darunter).
// Jede Stufe entspricht etwa 3 h Laufzeit (Orbit, ca. 0 Grad, Dauersenden, ohne USB).
const int BAT_STEP_MV[LEDS_PER_BAR - 1] = {3360, 3470, 3560, 3670, 3780, 3900, 3980};
#define BAT_HYST_MV    20          // Hochschalten erst 20 mV ueber der Stufe (kein Flackern)

CRGB leds[NUM_LEDS];
Preferences prefs;
String devName = "";          // eigener Geraetename (bis 12 Zeichen), im Flash gespeichert
String peerName = "";         // Name des Gegenstuecks (aus Funkpaket NM)
uint32_t nameTxAt = 15000;     // naechster Sendezeitpunkt des Namenspakets
bool nameChanged = false;
int ledLevel = 0;            // 0..3, im Geraet gespeichert

// ---------- Zustand ----------
bool isBase = false;
Adafruit_BME280 bme;
bool bmeOk = false;
float tempC = NAN, humP = NAN, pressHpa = NAN;

uint32_t lastNmeaMs = 0, lastGgaMs = 0;
int fixQuality = 0, satellites = 0;
double gpsLat = 0, gpsLon = 0, gpsAlt = 0;
String gpsUtc = "";          // GPS-Datum und -Uhrzeit (UTC) aus dem RMC-Satz, z. B. "2026-12-27 12:03:44"
struct PosS { uint32_t t; double la, lo; };
PosS posBuf[6]; int posN = 0;
double posKmh = NAN, posCourse = NAN;
double gpsKmh = NAN, gpsCourse = NAN, gpsHdop = NAN;
double peerLat = 0, peerLon = 0; bool peerFix = false; uint16_t peerSeq = 0;
double peerAlt = NAN, peerTemp = NAN, peerHum = NAN, peerPress = NAN, peerBat = NAN;   // Werte des Gegenstuecks aus dem LoRa-Paket
int peerSats = -1;   // Satelliten des Gegenstuecks, -1 = unbekannt
uint16_t bleConn = 0;
String nmea;

uint32_t batMv = 0, usbMv = 0;
int batLeds = 0;

SX1262 radio = new Module(LORA_NSS, LORA_DIO1, LORA_RST, LORA_BUSY);
bool loraOk = false;
volatile bool rxFlag = false;
uint32_t loraTx = 0, loraRx = 0, lastRxMs = 0, nextTxMs = 0, rxFlashUntil = 0;
float lastRssi = 0, lastSnr = 0;
char peerRole = '-';
uint16_t txSeq = 0;
int curProf = 0;
uint32_t profStart = 0, foreignFlashUntil = 0;
uint32_t foreignCnt[NPROF] = {0};
bool manualSend = false;
int prevMode = 0;

NimBLEServer* bleServer = nullptr;
NimBLECharacteristic* bleTx = nullptr;
bool bleConnected = false;
volatile bool otaActive = false;      // Firmware-Update (v14): true = eingehende Bluetooth-Daten sind Dateibytes, keine Befehlszeilen
volatile bool otaAbortReq = false;    // Abbruch des Updates angefordert (Verbindung weg oder Befehl OX)

// ---------- Nachrichten (v10) ----------
#define MSG_MAX_BYTES   200
#define OUTQ_N          4
#define MSG_MAX_TRIES   8
const uint16_t MSG_BACKOFF_S[MSG_MAX_TRIES] = {3, 6, 12, 24, 30, 30, 30, 30};   // Wartezeit nach dem n-ten Versuch
struct OutMsg { bool used; uint16_t id; String text; uint8_t tries; uint32_t next; };
OutMsg outq[OUTQ_N];
String ctlq[6]; int ctlN = 0; uint32_t ctlAt = 0;                 // Bestaetigungen (AK, RD), gehen vor
struct InMsg { uint16_t id; char role; String text; };
InMsg inbox[5]; int inboxN = 0;                                    // die letzten 5 empfangenen Nachrichten
uint32_t seenKeys[16]; int seenN = 0, seenPos = 0;                 // schon gesehene (Rolle, Id)
uint32_t msgFlashUntil = 0;
volatile bool replayPending = false; volatile uint32_t replayAt = 0;
String bleIn[6]; volatile int bleInHead = 0, bleInTail = 0;        // Zeilen vom Handy (vom Bluetooth-Task zur Hauptschleife)

#define NUS_SERVICE "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_TX      "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_RX      "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

class SrvCb : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer*, NimBLEConnInfo& ci) override { bleConnected = true; bleConn = ci.getConnHandle(); replayPending = true; replayAt = millis() + 2500; }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
    bleConnected = false;
    otaAbortReq = true;                      // laufendes Update abbrechen (alte Firmware bleibt aktiv)
    NimBLEDevice::startAdvertising();
  }
};

void IRAM_ATTR onRadioRx() { rxFlag = true; }

// ---------- GPS ----------
String field(const String &s, int idx) {
  int start = 0;
  for (int i = 0; i < idx; i++) { start = s.indexOf(',', start); if (start < 0) return ""; start++; }
  int end = s.indexOf(',', start);
  return end < 0 ? s.substring(start) : s.substring(start, end);
}

double nmeaToDeg(const String &v, const String &hemi) {
  if (v.length() < 4) return 0;
  double raw = v.toDouble();
  int deg = (int)(raw / 100);
  double d = deg + (raw - deg * 100) / 60.0;
  return (hemi == "S" || hemi == "W") ? -d : d;
}

void updatePosSpeed() {
  uint32_t now = millis();
  if (posN == 6) { for (int i = 1; i < 6; i++) posBuf[i - 1] = posBuf[i]; posN = 5; }
  posBuf[posN++] = { now, gpsLat, gpsLon };
  int ref = -1;                                   // aeltester Punkt, der noch hoechstens 3,5 s zurueckliegt
  for (int i = 0; i < posN - 1; i++) if (now - posBuf[i].t <= 3500 && now - posBuf[i].t >= 900) { ref = i; break; }
  if (ref < 0) { posKmh = NAN; posCourse = NAN; return; }
  double dt = (now - posBuf[ref].t) / 1000.0;
  double dLat = (gpsLat - posBuf[ref].la) * 111320.0;
  double dLon = (gpsLon - posBuf[ref].lo) * 111320.0 * cos(gpsLat * M_PI / 180.0);
  double d = sqrt(dLat * dLat + dLon * dLon);
  posKmh = d / dt * 3.6;
  if (posKmh >= 3.0) {
    double c = atan2(dLon, dLat) * 180.0 / M_PI;
    posCourse = c < 0 ? c + 360.0 : c;
  } else posCourse = NAN;
}

void readGps() {
  while (Serial1.available()) {
    char c = Serial1.read();
    if (c == '\n') {
      nmea.trim();
      if (nmea.startsWith("$")) {
        lastNmeaMs = millis();
        if (nmea.indexOf("RMC") == 3) {
          if (field(nmea, 2) == "A") {
            String tm = field(nmea, 1), dt = field(nmea, 9);              // hhmmss.ss und ddmmyy
            if (tm.length() >= 6 && dt.length() == 6)
              gpsUtc = "20" + dt.substring(4, 6) + "-" + dt.substring(2, 4) + "-" + dt.substring(0, 2) + " " + tm.substring(0, 2) + ":" + tm.substring(2, 4) + ":" + tm.substring(4, 6);
            gpsKmh = field(nmea, 7).toDouble() * 1.852;
            String c = field(nmea, 8);
            gpsCourse = c.length() ? c.toDouble() : NAN;
          } else { gpsKmh = NAN; gpsCourse = NAN; }
        }
        if (nmea.indexOf("GGA") == 3) {
          fixQuality = field(nmea, 6).toInt();
          satellites = field(nmea, 7).toInt();
          gpsHdop = field(nmea, 8).toDouble();
          lastGgaMs = millis();
          if (fixQuality > 0) {
            gpsLat = nmeaToDeg(field(nmea, 2), field(nmea, 3));
            gpsLon = nmeaToDeg(field(nmea, 4), field(nmea, 5));
            gpsAlt = field(nmea, 9).toDouble();
            updatePosSpeed();
          }
        }
      }
      nmea = "";
    } else if (c != '\r' && nmea.length() < 120) {
      nmea += c;
    }
  }
}

// ---------- Akku und USB ----------
uint32_t readMv(int pin) {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) { sum += analogReadMilliVolts(pin); delay(1); }
  return sum / 16;
}

void updatePower() {
  batMv = readMv(PIN_BAT) * 2;
  usbMv = readMv(PIN_USB) * 2;
  if (batMv < 2500) { batLeds = 0; return; }
  int n = 1;                                          // Zielwert ohne Hysterese
  for (int i = 0; i < LEDS_PER_BAR - 1; i++) if ((int)batMv >= BAT_STEP_MV[i]) n = i + 2;
  if (batLeds == 0 || n < batLeds) batLeds = n;       // runter sofort
  else if (n > batLeds && (int)batMv >= BAT_STEP_MV[batLeds - 1] + BAT_HYST_MV) batLeds++;   // hoch nur mit Abstand
}

// ---------- Akku-Protokoll im Flash ----------
#define LOG_FILE        "/akku.csv"
#define LOG_PERIOD_S    30         // alle 30 s eine Zeile
#define SHUTDOWN_MV     0          // 0 = keine Abschaltung (ab v9 aus: die Schutzschaltung der Zelle schaltet ab)
#define SHUTDOWN_SEC    60         // so lange muss die Spannung darunter liegen
bool fsOk = false;
uint32_t shutdownCnt = 0;

void logLine(const String &l) {
  if (!fsOk) return;
  if (LittleFS.totalBytes() - LittleFS.usedBytes() < 20000) return;   // voll: nichts mehr schreiben
  File f = LittleFS.open(LOG_FILE, FILE_APPEND);
  if (!f) return;
  f.println(l);
  f.close();                                                           // schliessen sichert die Zeile sofort
}

void logInit() {
  fsOk = LittleFS.begin(true);
  Serial.println(fsOk ? F("Flash-Protokoll ok") : F("Flash-Protokoll FEHLER (Partition Scheme mit SPIFFS gewaehlt?)"));
  if (!fsOk) return;
  if (!LittleFS.exists(LOG_FILE)) logLine("sek_seit_start,akku_mV,usb_mV,temp_C,loraTx,loraRx");
  logLine(String("# Start Version ") + FW_VERSION + ", Rolle " + (isBase ? "BASE" : "ORBIT") + ", Akku " + String(batMv) + " mV, USB " + String(usbMv) + " mV");
}

void logTick() {                      // einmal pro Sekunde aufrufen
  static uint32_t lastLog = 0;
  uint32_t sec = millis() / 1000;
  bool onUsb = usbMv > 4000;
  if (sec - lastLog >= LOG_PERIOD_S) {
    lastLog = sec;
    logLine(String(sec) + "," + String(batMv) + "," + String(usbMv) + "," + (isnan(tempC) ? String("") : String(tempC, 1)) + "," + String(loraTx) + "," + String(loraRx));
  }
  // Abschaltung bei leerem Akku (nur ohne USB, mit USB ist die Akkuspannung nicht aussagekraeftig)
  if (SHUTDOWN_MV > 0 && !onUsb && batMv > 2000 && batMv < SHUTDOWN_MV) shutdownCnt++; else shutdownCnt = 0;
  if (shutdownCnt >= SHUTDOWN_SEC) {
    logLine(String("# ABSCHALTUNG bei ") + String(batMv) + " mV nach " + String(sec) + " s");
    FastLED.clear(true);
    if (loraOk) radio.sleep();
    Serial.println(F("Akku leer, Abschaltung"));
    delay(200);
    esp_deep_sleep_start();
  }
}

// ---------- Fahrt-Aufzeichnung im Flash (v12, DAT-09) ----------
// Ab dem ersten GPS-Fix nach dem Einschalten entsteht eine neue Datei /trk_<Nr>.csv. Jede Sekunde mit Fix kommt eine Zeile in einen Puffer im Arbeitsspeicher;
// der Puffer wird alle TRK_FLUSH_S Sekunden (Vorgabe 5 min) in den Flash geschrieben. Faellt der Strom aus, gehen hoechstens die letzten 5 min verloren.
// Jedes Aus- und Einschalten beginnt einen neuen Track. Ist der Speicher knapp, wird der aelteste Track geloescht (der laufende nie).
#define TRK_SAMPLE_MS   1000UL     // Abstand der Zeilen (Aufruf einmal pro Sekunde aus loop)
#define TRK_FLUSH_S     300UL      // alle 5 min den Puffer in den Flash schreiben
#define TRK_BUF_MAX     14000      // ist der Puffer voller, wird frueher geschrieben
#define TRK_MIN_FREE    30000      // weniger freier Platz: aeltesten Track loeschen (mehr als die 20000 Byte, die das Akku-Protokoll braucht)
void bleSendLine(const String &s);          // weiter unten definiert

String trkBuf;                              // gesammelte Zeilen, noch nicht im Flash
int trkNo = 0;                              // Nummer des laufenden Tracks
bool trkOpen = false;                       // laeuft eine Aufzeichnung?
bool trkGaveUp = false;                     // Speicher nicht nutzbar: nicht weiter versuchen
uint32_t trkStartMs = 0, trkLastFlush = 0;
bool dlActive = false; int dlNo = 0; uint32_t dlLines = 0; File dlFile;   // Track-Abruf per Bluetooth laeuft

String trkName(int n) { return String("/trk_") + String(n) + ".csv"; }

// Nummer des aeltesten Tracks (kleinste Nummer), ausser "skip"; -1 wenn keiner da ist
int trkOldest(int skip) {
  int best = -1;
  File root = LittleFS.open("/");
  File f = root.openNextFile();
  while (f) {
    String nm = String(f.name());
    int p = nm.indexOf("trk_");
    if (p >= 0) { int n = nm.substring(p + 4).toInt(); if (n > 0 && n != skip && (best < 0 || n < best)) best = n; }
    f.close();
    f = root.openNextFile();
  }
  root.close();
  return best;
}

void trkMakeRoom() {                        // Platz schaffen: aelteste Tracks loeschen, bis genug frei ist
  while (LittleFS.totalBytes() - LittleFS.usedBytes() < TRK_MIN_FREE) {
    int o = trkOldest(trkOpen ? trkNo : -1);
    if (o < 0) break;
    LittleFS.remove(trkName(o));
    Serial.print(F("Speicher knapp: Track ")); Serial.print(o); Serial.println(F(" geloescht"));
  }
}

void trkFlush() {                           // Puffer in den Flash schreiben
  if (!fsOk || !trkOpen || trkBuf.length() == 0) return;
  trkMakeRoom();
  if (LittleFS.totalBytes() - LittleFS.usedBytes() < TRK_MIN_FREE / 2) {          // auch nach dem Loeschen kein Platz: Aufzeichnung beenden
    trkOpen = false; trkGaveUp = true; trkBuf = "";
    Serial.println(F("Flash voll: Aufzeichnung beendet"));
    return;
  }
  File f = LittleFS.open(trkName(trkNo), FILE_APPEND);
  if (f) { f.print(trkBuf); f.close(); }
  trkBuf = "";
  trkLastFlush = millis();
}

void trkTick() {                            // einmal pro Sekunde aufrufen
  if (!fsOk || trkGaveUp) return;
  uint32_t now = millis();
  bool haveFix = lastNmeaMs && (now - lastNmeaMs < 3000) && fixQuality > 0 && (now - lastGgaMs < 3000);
  if (!trkOpen) {                           // noch kein Track: beim ersten Fix einen neuen anlegen
    if (!haveFix) return;
    trkNo = (int)prefs.getUInt("trk", 0) + 1;
    prefs.putUInt("trk", (uint32_t)trkNo);
    trkOpen = true;                         // vor trkMakeRoom, damit der neue Track nicht geloescht wird
    trkMakeRoom();
    File f = LittleFS.open(trkName(trkNo), FILE_WRITE);
    if (!f) { trkOpen = false; trkGaveUp = true; return; }
    f.println(String("# Track ") + String(trkNo) + ", Start " + (gpsUtc.length() ? gpsUtc : String("unbekannt")) + " UTC, Version " + FW_VERSION +
              ", Rolle " + (isBase ? "BASE" : "ORBIT") + (devName.length() ? String(", Name ") + devName : String("")));
    f.println("s,lat,lon,alt_m,kmh,temp_C,feuchte_pct,druck_hPa,akku_mV,rssi");
    f.close();
    trkStartMs = now; trkLastFlush = now; trkBuf = ""; trkBuf.reserve(TRK_BUF_MAX + 200);
    Serial.print(F("Aufzeichnung gestartet: Track ")); Serial.println(trkNo);
  }
  if (!haveFix) return;                     // ohne Fix keine Zeile (Luecke, die Sekunden laufen weiter)
  String l = String((now - trkStartMs) / 1000) + "," + String(gpsLat, 6) + "," + String(gpsLon, 6) + "," + String(gpsAlt, 1) + ",";
  l += isnan(gpsKmh) ? String("") : String(gpsKmh, 1); l += ",";
  l += isnan(tempC) ? String("") : String(tempC, 2); l += ",";
  l += isnan(humP) ? String("") : String(humP, 1); l += ",";
  l += isnan(pressHpa) ? String("") : String(pressHpa, 1); l += ",";
  l += String(batMv); l += ",";
  l += lastRxMs ? String(lastRssi, 0) : String("");
  l += "\n";
  trkBuf += l;
  if (now - trkLastFlush >= TRK_FLUSH_S * 1000UL || trkBuf.length() > TRK_BUF_MAX) trkFlush();
}

// Marke "Landung" in den laufenden Track schreiben (Befehl MK von der App bei Zwischenlandung).
// Die Zeile beginnt mit "#", die App erkennt sie daran und zeigt in der Auswertung eine Markierung; die Spaltenzeilen bleiben unveraendert.
void trkMarker() {
  if (!fsOk || !trkOpen) return;                         // ohne laufenden Track gibt es nichts zu markieren
  trkBuf += String("# Landung,") + String((millis() - trkStartMs) / 1000) + "\n";
}

// Befehle vom Handy: TL (Liste), TG<Nr> (laden), TD<Nr> (loeschen)
void trkCmd(const String &l) {
  if (!fsOk) { bleSendLine("TE\n"); return; }
  if (l[1] == 'L') {
    trkFlush();
    File root = LittleFS.open("/");
    File f = root.openNextFile();
    while (f) {
      String nm = String(f.name());
      int p = nm.indexOf("trk_");
      if (p >= 0) {
        int n = nm.substring(p + 4).toInt();
        bleSendLine(String("TL,") + String(n) + "," + String((uint32_t)f.size()) + "," + String((trkOpen && n == trkNo) ? 1 : 0) + "\n");
      }
      f.close();
      f = root.openNextFile();
    }
    root.close();
    bleSendLine("TE\n");
  } else if (l[1] == 'G') {
    int n = l.substring(2).toInt();
    trkFlush();
    if (dlActive) { dlFile.close(); dlActive = false; }
    if (n <= 0 || !LittleFS.exists(trkName(n))) { bleSendLine(String("GE,") + String(n) + ",-1\n"); return; }
    dlFile = LittleFS.open(trkName(n), FILE_READ);
    dlActive = (bool)dlFile; dlNo = n; dlLines = 0;
    if (!dlActive) bleSendLine(String("GE,") + String(n) + ",-1\n");
  } else if (l[1] == 'D') {
    int n = l.substring(2).toInt();
    bool ok = false;
    if (n > 0 && !(trkOpen && n == trkNo) && !(dlActive && n == dlNo) && LittleFS.exists(trkName(n))) ok = LittleFS.remove(trkName(n));
    bleSendLine(String("TX,") + String(n) + "," + String(ok ? 1 : 0) + "\n");
  }
}

void trkSendStep() {                        // Track-Abruf in kleinen Schritten, damit Funk und Messung weiterlaufen
  if (!dlActive) return;
  if (!bleConnected) { dlFile.close(); dlActive = false; return; }
  for (int i = 0; i < 6 && dlFile.available(); i++) {
    String s = dlFile.readStringUntil('\n');
    s.trim();
    if (s.length() == 0) continue;
    bleSendLine(String("G,") + String(dlNo) + "," + s + "\n");
    dlLines++;
  }
  if (!dlFile.available()) {
    dlFile.close(); dlActive = false;
    bleSendLine(String("GE,") + String(dlNo) + "," + String(dlLines) + "\n");
  }
}

void serialCmd() {
  static String cmd;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') { cmd += c; if (cmd.length() > 20) cmd = ""; continue; }
    cmd.trim(); cmd.toLowerCase();
    if (cmd == "dump" && fsOk) {
      Serial.println(F("--- Anfang ---"));
      File f = LittleFS.open(LOG_FILE, FILE_READ);
      if (f) { while (f.available()) Serial.write(f.read()); f.close(); }
      Serial.println(F("--- Ende ---"));
    } else if (cmd == "clear" && fsOk) {
      LittleFS.remove(LOG_FILE);
      logLine("sek_seit_start,akku_mV,usb_mV,temp_C,loraTx,loraRx");
      Serial.println(F("Protokoll geloescht"));
    } else if (cmd == "tracks" && fsOk) {                               // Liste der Tracks
      trkFlush();
      File root = LittleFS.open("/");
      File f = root.openNextFile();
      while (f) {
        String nm = String(f.name());
        if (nm.indexOf("trk_") >= 0) { Serial.print(nm); Serial.print(F("  ")); Serial.print((uint32_t)f.size()); Serial.println(F(" Byte")); }
        f.close(); f = root.openNextFile();
      }
      root.close();
    } else if (cmd.startsWith("dumptrk ") && fsOk) {                    // Track ausgeben, z. B. "dumptrk 3"
      int n = cmd.substring(8).toInt();
      trkFlush();
      File f = LittleFS.open(trkName(n), FILE_READ);
      if (!f) Serial.println(F("Track nicht gefunden"));
      else { Serial.println(F("--- Anfang ---")); while (f.available()) Serial.write(f.read()); f.close(); Serial.println(F("--- Ende ---")); }
    } else if (cmd == "status" && fsOk) {
      Serial.print(F("Protokoll: ")); Serial.print(LittleFS.usedBytes()); Serial.print(F(" von ")); Serial.print(LittleFS.totalBytes());
      Serial.print(F(" Byte belegt, Akku ")); Serial.print(batMv); Serial.print(F(" mV, USB ")); Serial.print(usbMv); Serial.println(F(" mV"));
    }
    cmd = "";
  }
}

// ---------- LoRa ----------
void bleSendLine(const String &s);

char myRole() { return isBase ? 'B' : 'O'; }
void bleAck(uint16_t id, int code) { bleSendLine(String("A,") + String(id) + "," + String(code) + "\n"); }
void pushCtl(const String &s) { if (ctlN < 6) ctlq[ctlN++] = s; }
String cleanText(String t) { t.replace("\n", " "); t.replace("\r", " "); t.trim(); return t; }
String cleanName(const String &in) {                       // nur Buchstaben, Ziffern, Leerzeichen, - _ . ; hoechstens 12 Zeichen
  String o = "";
  for (size_t i = 0; i < in.length() && o.length() < 12; i++) {
    char c = in[i];
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_' || c == '.') o += c;
  }
  o.trim();
  return o;
}
String advName() { return String(isBase ? "BoTwins-Base" : "BoTwins-Orbit") + (devName.length() ? String(" ") + devName : String("")); }
void bleAdvData();

void sendRaw(const String &msgIn) {
  String msg = msgIn;                                   // RadioLib transmit() verlangt String& (nicht const)
  radio.clearPacketReceivedAction();                 // sonst loest das Sendeende einen Scheinempfang aus
  radio.transmit(msg);
  radio.setPacketReceivedAction(onRadioRx);
  rxFlag = false;
  radio.startReceive();
}

bool seenBefore(char role, uint16_t id) {
  uint32_t key = ((uint32_t)(uint8_t)role << 16) | id;
  for (int i = 0; i < seenN; i++) if (seenKeys[i] == key) return true;
  seenKeys[seenPos] = key; seenPos = (seenPos + 1) % 16; if (seenN < 16) seenN++;
  return false;
}

void sendInboxLine(const InMsg &m) { bleSendLine(String("N,") + String(m.id) + "," + m.role + "," + m.text + "\n"); }

void handleLoraMsg(const String &pl) {               // MG,R,id,text  |  AK,R,id  |  RD,R,id
  char r = pl.charAt(3);
  if (r == myRole()) return;                         // gleiche Rolle: ignorieren
  if (pl.startsWith("MG,")) {
    int c3 = pl.indexOf(',', 5); if (c3 < 0) return;
    uint16_t id = pl.substring(5, c3).toInt();
    String text = pl.substring(c3 + 1);
    pushCtl(String("AK,") + myRole() + "," + String(id));         // immer bestaetigen, auch Wiederholungen
    if (!seenBefore(r, id)) {
      InMsg m = { id, r, text };
      if (inboxN == 5) { for (int i = 1; i < 5; i++) inbox[i - 1] = inbox[i]; inboxN = 4; }
      inbox[inboxN++] = m;
      msgFlashUntil = millis() + 2000;
      Serial.print(F("Nachricht von ")); Serial.print(r); Serial.print(F(": ")); Serial.println(text);
      sendInboxLine(m);
    }
  } else if (pl.startsWith("NM,")) {                   // NM,R,Name
    peerName = cleanName(pl.substring(5));
  } else if (pl.startsWith("AK,")) {
    uint16_t id = pl.substring(5).toInt();
    for (int i = 0; i < OUTQ_N; i++) if (outq[i].used && outq[i].id == id) { outq[i].used = false; bleAck(id, 1); }
  } else if (pl.startsWith("RD,")) {
    bleAck(pl.substring(5).toInt(), 2);
  }
}

void applyProfile(int i) {
  const Profile &p = PROFILES[i];
  radio.standby();
  radio.setFrequency(p.mhz);
  radio.setBandwidth(p.bw);
  radio.setSpreadingFactor(p.sf);
  radio.setCodingRate(5);
  radio.setSyncWord(p.sync);
  radio.setPreambleLength(p.preamble);
  radio.setCRC(true);
  radio.startReceive();
  curProf = i;
  profStart = millis();
  Serial.print(F("LoRa Profil: ")); Serial.println(p.name);
}

// 0 = nur hoeren, 1 = Gegenstueck gehoert (antworten), 2 = manuell vom Handy
int sendMode() {
  if (AUTO_SEND) return 3;                       // 3 = Dauersenden
  if (manualSend) return 2;
  if (lastRxMs && millis() - lastRxMs < PEER_TIMEOUT_MS) return 1;
  return 0;
}

void loraInit() {
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_NSS);
  const Profile &p = PROFILES[0];
  int st = radio.begin(p.mhz, p.bw, p.sf, 5, p.sync, LORA_POWER_DBM, p.preamble, 1.8f, false);
  if (st != RADIOLIB_ERR_NONE) {            // zweiter Versuch ohne TCXO-Spannung (falls die Variante keinen hat)
    Serial.print(F("LoRa begin mit TCXO 1.8 V fehlgeschlagen, Code ")); Serial.println(st);
    st = radio.begin(p.mhz, p.bw, p.sf, 5, p.sync, LORA_POWER_DBM, p.preamble, 0.0f, false);
  }
  if (st != RADIOLIB_ERR_NONE) {
    Serial.print(F("LoRa begin fehlgeschlagen, Code ")); Serial.println(st);
    Serial.println(F("Pruefen: Wio-SX1262 richtig aufgesteckt? Antenne dran?"));
    loraOk = false;
    return;
  }
  radio.setDio2AsRfSwitch(true);
  radio.setRfSwitchPins(LORA_RXEN, RADIOLIB_NC);
  radio.setPacketReceivedAction(onRadioRx);
  loraOk = true;
  applyProfile(0);
  Serial.println(AUTO_SEND ? F("LoRa bereit, es wird gesendet und gehoert.") : F("LoRa bereit, es wird nur gehoert."));
}

void loraLoop() {
  if (!loraOk) return;
  uint32_t now = millis();

  if (rxFlag) {
    rxFlag = false;
    uint8_t buf[256];
    int len = radio.getPacketLength();
    if (len <= 0) { radio.startReceive(); return; }      // Scheinalarm ohne Paket
    int st = radio.readData(buf, min(len, 255));
    if (st == RADIOLIB_ERR_NONE || st == RADIOLIB_ERR_CRC_MISMATCH) {
      bool crcOk = (st == RADIOLIB_ERR_NONE);
      float rssi = radio.getRSSI(), snr = radio.getSNR();
      bool isBT = crcOk && curProf == 0 && len >= 4 && buf[0] == 'B' && buf[1] == 'T' && buf[2] == ',';
      bool isMsg = crcOk && curProf == 0 && len >= 7 && buf[2] == ',' &&
                   ((buf[0] == 'M' && buf[1] == 'G') || (buf[0] == 'A' && buf[1] == 'K') || (buf[0] == 'R' && buf[1] == 'D'));
      if (isMsg) {
        String pl; for (int i = 0; i < len; i++) pl += (char)buf[i];
        handleLoraMsg(pl);
      } else if (isBT) {
        loraRx++;
        lastRxMs = now;
        lastRssi = rssi; lastSnr = snr;
        peerRole = (char)buf[3];                // 'B' oder 'O'
        {   // Format: BT,Rolle,Nummer,Fix,Breite*1e5,Laenge*1e5
          String pl; for (int i = 0; i < len; i++) pl += (char)buf[i];
          peerSeq = field(pl, 2).toInt();
          peerFix = field(pl, 3) == "1";
          peerLat = field(pl, 4).toInt() / 1e5;
          peerLon = field(pl, 5).toInt() / 1e5;
          auto pf = [&](int idx, double div) { String v = field(pl, idx); return (v.length() == 0 || v == "-") ? NAN : v.toDouble() / div; };
          peerAlt = pf(6, 10.0); peerTemp = pf(7, 100.0); peerHum = pf(8, 10.0); peerPress = pf(9, 10.0); peerBat = pf(10, 1.0);
          { String sv = field(pl, 11); peerSats = (sv.length() == 0 || sv == "-") ? -1 : sv.toInt(); }
        }
        rxFlashUntil = now + 300;
        Serial.print(F("LoRa RX von Bo Twins ")); Serial.print(peerRole);
        Serial.print(F(" RSSI ")); Serial.print(rssi, 0);
        Serial.print(F(" dBm, SNR ")); Serial.println(snr, 1);
      } else {
        String hex;
        if (crcOk) for (int i = 0; i < min(len, 8); i++) { char h[3]; snprintf(h, sizeof(h), "%02X", buf[i]); hex += h; }
        else hex = "-";                                   // Pruefsumme falsch: Inhalt ist nicht verlaesslich, nur das Signal zaehlt
        static String lastHex; static float lastR = 0, lastS = 0; static int lastProf = -1;
        if (crcOk && hex == lastHex && rssi == lastR && snr == lastS && curProf == lastProf) { radio.startReceive(); return; }   // doppelte Meldung
        lastHex = crcOk ? hex : String("-"); lastR = rssi; lastS = snr; lastProf = curProf;
        foreignCnt[curProf]++;
        foreignFlashUntil = now + 300;
        String l = "F," + String(now) + "," + String(curProf) + "," + String(len) + "," + String(rssi, 0) + "," +
                   String(snr, 1) + "," + String(crcOk ? 1 : 0) + "," + hex + "\n";
        Serial.print(l);
        bleSendLine(l);
      }
    }
    radio.startReceive();
  }

  int mode = sendMode();
  if (mode > 0) {
    if (curProf != 0) applyProfile(0);          // beim Senden oder Antworten auf dem Bo-Twins-Profil bleiben
    if (prevMode == 0) nextTxMs = now + 500 + random(0, 1000);   // schnell antworten
  } else if (now - profStart >= DWELL_MS) {
    applyProfile((curProf + 1) % NPROF);        // reines Hoeren: Profile reihum
  }
  prevMode = mode;

  // Nachrichten: Bestaetigungen zuerst, dann die Warteschlange mit Wiederholungen
  bool msgPending = ctlN > 0;
  for (int i = 0; i < OUTQ_N; i++) if (outq[i].used) msgPending = true;
  if (msgPending && curProf != 0) applyProfile(0);
  if (curProf == 0 && (int32_t)(now - ctlAt) >= 0) {
    if (ctlN > 0) {
      sendRaw(ctlq[0]);
      for (int i = 1; i < ctlN; i++) ctlq[i - 1] = ctlq[i];
      ctlN--; ctlAt = millis() + 200;
    } else {
      for (int i = 0; i < OUTQ_N; i++) {
        if (!outq[i].used || (int32_t)(now - outq[i].next) < 0) continue;
        if (outq[i].tries >= MSG_MAX_TRIES) { bleAck(outq[i].id, 9); outq[i].used = false; continue; }
        sendRaw(String("MG,") + myRole() + "," + String(outq[i].id) + "," + outq[i].text);
        if (outq[i].tries == 0) bleAck(outq[i].id, 0);
        outq[i].next = millis() + MSG_BACKOFF_S[outq[i].tries] * 1000UL + random(0, 500);
        outq[i].tries++; ctlAt = millis() + 200;
        break;
      }
    }
  }

  if (mode > 0 && curProf == 0 && (int32_t)(now - nextTxMs) >= 0) {
    uint32_t nowT = millis();
    bool fixNow = lastNmeaMs && (nowT - lastNmeaMs < 3000) && fixQuality > 0 && (nowT - lastGgaMs < 3000);
    // Format: BT,Rolle,Nummer,Fix,Breite*1e5,Laenge*1e5,Hoehe*10,Temp*100,Feuchte*10,Druck*10,AkkumV,Satelliten   ("-" = kein Wert)
    String msg = String("BT,") + (isBase ? 'B' : 'O') + "," + String(txSeq) + "," + String(fixNow ? 1 : 0) + "," +
                 String(fixNow ? (long)lround(gpsLat * 1e5) : 0L) + "," + String(fixNow ? (long)lround(gpsLon * 1e5) : 0L) + "," +
                 (fixNow ? String((long)lround(gpsAlt * 10)) : String("-")) + "," +
                 (isnan(tempC) ? String("-") : String((long)lround(tempC * 100))) + "," +
                 (isnan(humP) ? String("-") : String((long)lround(humP * 10))) + "," +
                 (isnan(pressHpa) ? String("-") : String((long)lround(pressHpa * 10))) + "," + String(batMv) + "," + String(fixNow ? satellites : 0);
    txSeq++;
    radio.clearPacketReceivedAction();                 // sonst loest das Sendeende einen Scheinempfang aus
    int st = radio.transmit(msg);
    if (st == RADIOLIB_ERR_NONE) loraTx++;
    else { Serial.print(F("LoRa TX Fehler ")); Serial.println(st); }
    radio.setPacketReceivedAction(onRadioRx);
    rxFlag = false;
    radio.startReceive();
    nextTxMs = millis() + LORA_PERIOD_MS + random(0, 1000);
  }
}

// ---------- Bluetooth ----------
void setLedLevel(int lv) {
  ledLevel = constrain(lv, 0, 3);
  prefs.putUChar("led", ledLevel);
  Serial.print(F("LED-Stufe: ")); Serial.println(ledLevel);
}

// ---------- Firmware-Update per Bluetooth (v14) ----------
// Ablauf: Handy sendet "OB<Groesse>,<CRC32 hex>\n". Das Geraet prueft die Bedingungen und antwortet "OR,0,<MTU>" (bereit) oder "OR,<Code>".
// Danach schickt das Handy die Datei als rohe Bytes (keine Zeilen). Das Geraet quittiert alle 4096 Bytes mit "OA,<empfangen>" und am Ende
// mit "OE,0" (Erfolg, Neustart in 2 s) oder "OE,<Fehlercode>". Das Handy sendet hoechstens OTA_WINDOW Bytes ohne Quittung voraus.
// Codes OR: 1 laeuft schon, 2 kein Platz / kein Update-Programmplatz (falsches Partitionsschema), 3 in Bewegung, 4 Akku zu schwach, 5 ungueltige Angaben
// Codes OE: 11 Pruefsumme falsch, 12 Schreibfehler, 13 Abschluss fehlgeschlagen (Datei kein gueltiges Programm), 14 Abbruch, 15 Zeitueberschreitung, 16 Verbindung weg
#define OTA_RING        16384       // Zwischenspeicher fuer die empfangenen Bytes (Bluetooth-Task -> Hauptschleife)
#define OTA_ACK_EVERY   4096        // Quittung alle so viele Bytes
#define OTA_TIMEOUT_MS  20000       // so lange darf keine Datenbyte kommen
uint8_t otaRing[OTA_RING]; volatile uint32_t otaHead = 0, otaTail = 0;
uint32_t otaSize = 0, otaGot = 0, otaCrcWant = 0, otaCrc = 0xFFFFFFFF, otaLastAck = 0, otaLastRx = 0, otaRebootAt = 0;

uint32_t crc32Update(uint32_t crc, const uint8_t* d, size_t n) {   // CRC32 wie zlib/PNG (bitweise, klein und langsam genug: 1 MB < 0,2 s)
  for (size_t i = 0; i < n; i++) { crc ^= d[i]; for (int b = 0; b < 8; b++) crc = (crc >> 1) ^ (0xEDB88320UL & (0 - (crc & 1))); }
  return crc;
}

void otaFinish(int code) {            // beendet das Update (code 0 = Erfolg) und meldet das Ergebnis ans Handy
  otaActive = false; otaAbortReq = false; otaHead = otaTail = 0;
  if (code != 0) Update.abort();
  bleSendLine(String("OE,") + String(code) + "\n");
  Serial.print(F("OTA Ende, Code ")); Serial.println(code);
  if (code == 0) otaRebootAt = millis() + 2000;
}

void otaBegin(const String& l) {      // l = "OB<Groesse>,<CRC hex>"
  int c = l.indexOf(',');
  uint32_t size = (c > 2) ? (uint32_t)l.substring(2, c).toInt() : 0;
  uint32_t crc = (c > 2) ? (uint32_t)strtoul(l.substring(c + 1).c_str(), nullptr, 16) : 0;
  int code = 0;
  if (otaActive) code = 1;
  else if (size < 100000 || size > 3200000) code = 5;
  else if (!isnan(gpsKmh) && gpsKmh > 3.0) code = 3;                       // nicht in Fahrt oder im Flug
  else if (batMv < 3600 && usbMv < 4000) code = 4;                         // Akku zu schwach und kein USB
  else if (!Update.begin(size, U_FLASH)) code = 2;                         // kein zweiter Programmplatz oder zu gross
  if (code) { bleSendLine(String("OR,") + String(code) + "\n"); Serial.print(F("OTA abgelehnt, Code ")); Serial.println(code); return; }
  trkFlush();                                                              // laufende Aufzeichnung sichern, bevor das Geraet neu startet
  otaSize = size; otaGot = 0; otaCrcWant = crc; otaCrc = 0xFFFFFFFF; otaLastAck = 0; otaHead = otaTail = 0; otaAbortReq = false;
  otaLastRx = millis(); otaActive = true;
  uint16_t mtu = bleServer ? bleServer->getPeerMTU(bleConn) : 23;
  bleSendLine(String("OR,0,") + String(mtu) + "\n");
  Serial.print(F("OTA Beginn, Groesse ")); Serial.println(size);
}

void otaLoop() {                      // jede Runde der Hauptschleife: Bytes aus dem Zwischenspeicher in den Flash schreiben
  if (otaRebootAt && (int32_t)(millis() - otaRebootAt) >= 0) ESP.restart();
  if (!otaActive) return;
  if (otaAbortReq) { otaFinish(bleConnected ? 14 : 16); return; }
  if (millis() - otaLastRx > OTA_TIMEOUT_MS) { otaFinish(15); return; }
  uint8_t buf[512];
  while (otaTail != otaHead) {
    size_t n = 0;
    while (otaTail != otaHead && n < sizeof(buf)) { buf[n++] = otaRing[otaTail]; otaTail = (otaTail + 1) % OTA_RING; }
    if (otaGot + n > otaSize) n = otaSize - otaGot;                         // nicht ueber die angekuendigte Groesse hinaus
    if (n && Update.write(buf, n) != n) { otaFinish(12); return; }
    otaCrc = crc32Update(otaCrc, buf, n); otaGot += n;
    if (otaGot >= otaSize) break;
  }
  if (otaGot - otaLastAck >= OTA_ACK_EVERY && otaGot < otaSize) { otaLastAck = otaGot; bleSendLine(String("OA,") + String(otaGot) + "\n"); }
  if (otaGot >= otaSize) {                                                  // alles da: erst die Pruefsumme, dann umschalten
    if ((otaCrc ^ 0xFFFFFFFF) != otaCrcWant) { otaFinish(11); return; }
    if (!Update.end(true)) { otaFinish(13); return; }
    otaFinish(0);
  }
}

void handleBleLine(String l) {
  l.trim();
  if (l.length() == 0) return;
  if (l.length() >= 2 && l[0] == 'T' && (l[1] == 'L' || l[1] == 'G' || l[1] == 'D')) { trkCmd(l); return; }   // Track-Befehle (v12)
  if (l.startsWith("S1")) { manualSend = true;  Serial.println(F("Senden: an (vom Handy)")); }
  else if (l.startsWith("S0")) { manualSend = false; Serial.println(F("Senden: aus (vom Handy)")); }
  else if (l.length() >= 2 && l[0] == 'L' && l[1] >= '0' && l[1] <= '3') setLedLevel(l[1] - '0');   // L0 hell, L1 mittel, L2 wenig, L3 aus
  else if (l[0] == 'M') {                              // M<id>,<Text>
    int c = l.indexOf(',');
    if (c < 2) return;
    uint16_t id = l.substring(1, c).toInt();
    String text = cleanText(l.substring(c + 1));
    if (text.length() == 0 || text.length() > MSG_MAX_BYTES) { bleAck(id, 9); return; }
    int slot = -1;
    for (int i = 0; i < OUTQ_N; i++) if (outq[i].used && outq[i].id == id) slot = i;     // gleiche Id: erneut senden
    for (int i = 0; i < OUTQ_N && slot < 0; i++) if (!outq[i].used) slot = i;
    if (slot < 0) { bleAck(id, 9); return; }
    outq[slot].used = true; outq[slot].id = id; outq[slot].text = text; outq[slot].tries = 0; outq[slot].next = millis();
    Serial.print(F("Nachricht zum Senden: ")); Serial.println(text);
  }
  else if (l.startsWith("OB")) otaBegin(l);              // OB<Groesse>,<CRC32>: Firmware-Update beginnen (v14)
  else if (l == "OX") { if (otaActive) otaAbortReq = true; }   // OX: Update abbrechen
  else if (l == "MK") trkMarker();                      // MK: Marke "Landung" im Track (v13)
  else if (l.startsWith("NM")) {                        // NM<Name>: Geraetename setzen (leer = loeschen)
    devName = cleanName(l.substring(2));
    prefs.putString("name", devName);
    nameChanged = true; nameTxAt = millis() + 2000;
    bleAdvData();
    Serial.print(F("Geraetename: ")); Serial.println(devName);
  }
  else if (l[0] == 'R') pushCtl(String("RD,") + myRole() + "," + String((uint16_t)l.substring(1).toInt()));   // R<id>: Nachricht gelesen
}

class RxCb : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    if (otaActive) {                                   // Update laeuft: die Bytes sind Dateiinhalt (binaer, enthalten auch 0 und \n)
      NimBLEAttValue val = c->getValue();
      const uint8_t* d = val.data(); size_t n = val.size();
      for (size_t i = 0; i < n; i++) {
        uint32_t nh = (otaHead + 1) % OTA_RING;
        if (nh == otaTail) break;                      // Zwischenspeicher voll (das Handy haelt sich an die Quittungen, sollte nie passieren)
        otaRing[otaHead] = d[i]; otaHead = nh;
      }
      otaLastRx = millis();
      return;
    }
    std::string v(c->getValue().c_str());
    static String acc;
    for (size_t i = 0; i < v.size(); i++) {
      char ch = v[i];
      if (ch == '\n') {
        int nh = (bleInHead + 1) % 6;
        if (acc.length() && nh != bleInTail) { bleIn[bleInHead] = acc; bleInHead = nh; }
        acc = "";
      } else if (ch != '\r' && acc.length() < 300) acc += ch;
    }
  }
};

void bleInit() {
  NimBLEDevice::init(isBase ? "BoTwins-Base" : "BoTwins-Orbit");
  bleServer = NimBLEDevice::createServer();
  bleServer->setCallbacks(new SrvCb());
  NimBLEService* svc = bleServer->createService(NUS_SERVICE);
  bleTx = svc->createCharacteristic(NUS_TX, NIMBLE_PROPERTY::NOTIFY);
  NimBLECharacteristic* rx = svc->createCharacteristic(NUS_RX, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  rx->setCallbacks(new RxCb());
  svc->start();
  bleAdvData();
  NimBLEDevice::getAdvertising()->start();
}

void bleAdvData() {
  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  // Name ins eigentliche Werbepaket, Dienst-UUID in die Scan-Antwort (31 Byte reichen nicht fuer beides)
  NimBLEAdvertisementData advData, scanData;
  advData.setFlags(0x06);
  advData.setName(advName().c_str());
  scanData.addServiceUUID(NUS_SERVICE);
  adv->setAdvertisementData(advData);
  adv->setScanResponseData(scanData);
  adv->enableScanResponse(true);
  if (!bleConnected) { adv->stop(); adv->start(); }
}


void bleSendLine(const String &s) {
  if (!bleConnected || !bleTx) return;
  size_t chunk = 20;                         // ohne ausgehandelte MTU
  uint16_t mtu = bleServer ? bleServer->getPeerMTU(bleConn) : 23;
  if (mtu > 23) chunk = min((size_t)(mtu - 3), (size_t)200);
  for (size_t i = 0; i < s.length(); i += chunk) {
    String part = s.substring(i, i + chunk);
    bleTx->setValue((const uint8_t*)part.c_str(), part.length());
    bleTx->notify();
    delay(8);
  }
}

void sendData() {
  uint32_t now = millis();
  bool haveData = lastNmeaMs && (now - lastNmeaMs < 3000);
  bool haveFix = haveData && fixQuality > 0 && (now - lastGgaMs < 3000);
  float ageS = lastRxMs ? (now - lastRxMs) / 1000.0f : -1;
  String l = "D," + String(now) + ",";
  l += isnan(tempC) ? "-" : String(tempC, 2); l += ",";
  l += isnan(humP) ? "-" : String(humP, 1); l += ",";
  l += isnan(pressHpa) ? "-" : String(pressHpa, 1); l += ",";
  l += String(haveFix ? 1 : 0) + "," + String(satellites) + ",";
  l += haveFix ? String(gpsLat, 6) : "-"; l += ",";
  l += haveFix ? String(gpsLon, 6) : "-"; l += ",";
  l += haveFix ? String(gpsAlt, 1) : "-"; l += ",";
  l += String(batMv) + "," + String(usbMv > 4000 ? 1 : 0) + ",";
  l += String(isBase ? "B" : "O") + "," + String(loraTx) + "," + String(loraRx) + ",";
  l += lastRxMs ? String(lastRssi, 0) : "-"; l += ",";
  l += lastRxMs ? String(lastSnr, 1) : "-"; l += ",";
  l += ageS >= 0 ? String(ageS, 0) : "-"; l += ",";
  l += String(peerRole) + "," + String(curProf) + "," + String(sendMode()) + ",";
  l += isnan(gpsKmh) || !haveFix ? "-" : String(gpsKmh, 1); l += ",";
  l += isnan(gpsCourse) || !haveFix ? "-" : String(gpsCourse, 0); l += ",";
  l += (gpsHdop > 0 && haveData) ? String(gpsHdop, 1) : "-"; l += ",";
  l += String(txSeq) + ",";
  l += lastRxMs ? String(peerSeq) : "-"; l += ",";
  l += (lastRxMs && peerFix) ? String(peerLat, 5) : "-"; l += ",";
  l += (lastRxMs && peerFix) ? String(peerLon, 5) : "-"; l += ",";
  uint32_t fsum = 0; for (int i = 0; i < NPROF; i++) fsum += foreignCnt[i];
  l += String(fsum) + "," + FW_VERSION + ",";
  l += (isnan(posKmh) || !haveFix) ? "-" : String(posKmh, 1); l += ",";
  l += (isnan(posCourse) || !haveFix) ? "-" : String(posCourse, 0); l += ",";
  int8_t bleRssi = 0;
  l += (bleConnected && ble_gap_conn_rssi(bleConn, &bleRssi) == 0) ? String((int)bleRssi) : String("-");
  bool peerOk = lastRxMs != 0;
  l += ","; l += (peerOk && !isnan(peerAlt))   ? String(peerAlt, 1)   : String("-");
  l += ","; l += (peerOk && !isnan(peerTemp))  ? String(peerTemp, 2)  : String("-");
  l += ","; l += (peerOk && !isnan(peerHum))   ? String(peerHum, 1)   : String("-");
  l += ","; l += (peerOk && !isnan(peerPress)) ? String(peerPress, 1) : String("-");
  l += ","; l += (peerOk && !isnan(peerBat))   ? String((int)peerBat) : String("-");
  l += ","; l += (peerOk && peerSats >= 0)         ? String(peerSats)       : String("-");
  l += ","; l += String(ledLevel);
  l += ","; l += devName.length() ? devName : String("-");
  l += ","; l += peerName.length() ? peerName : String("-");
  l += ","; l += String(trkOpen ? trkNo : 0);                       // Feld 43: Nummer des laufenden Tracks im Geraet, 0 = keine Aufzeichnung
  l += "\n";
  Serial.print(l);
  bleSendLine(l);
}

// ---------- LEDs ----------
void render() {
  FastLED.clear();
  uint32_t now = millis();
  bool onUsb = usbMv > 4000;
  bool dark = (ledLevel == 3);
  bool blinkOn = (now / 500) % 2 == 0;                   // 1 Hz
  uint8_t br = LED_BRIGHT_LEVEL[ledLevel];

  if (batLeds == 0) leds[0] = CRGB::Blue;                // Akku nicht messbar
  else if (onUsb) {                                      // Laden: gruen, oberste LED blinkt (bei vollem Akku Dauerlicht)
    int n = batLeds;
    for (int i = 0; i < n; i++) leds[i] = CRGB::Green;
    if (batMv < 4150 && !blinkOn) leds[n - 1] = CRGB::Black;
  } else {
    CRGB col = batLeds >= 4 ? CRGB::Green : CRGB(255, 120, 0);   // 4-8 gruen, 2-3 orange
    if (batLeds == 1) col = CRGB::Red;                           // letzte LED: rot und blinkend
    for (int i = 0; i < batLeds; i++) leds[i] = col;
    if (batLeds == 1 && !blinkOn) leds[0] = CRGB::Black;
  }
  if (now < rxFlashUntil) for (int i = 0; i < LEDS_PER_BAR; i++) leds[i] = CRGB::Cyan;   // LoRa-Paket empfangen

  bool haveData = lastNmeaMs && (now - lastNmeaMs < 3000);
  bool haveFix = haveData && fixQuality > 0 && (now - lastGgaMs < 3000);
  if (haveFix) {
    int n = constrain(satellites, 1, LEDS_PER_BAR);
    for (int i = 0; i < n; i++) leds[LEDS_PER_BAR + i] = CRGB::Green;
  } else {
    static int8_t pos = 0, dir = 1;
    static uint32_t lastStep = 0;
    if (now - lastStep >= CHASE_STEP_MS) {
      lastStep = now;
      if (pos + dir < 0 || pos + dir >= LEDS_PER_BAR) dir = -dir;
      pos += dir;
    }
    leds[LEDS_PER_BAR + pos] = haveData ? CRGB::Red : CRGB::Blue;
  }

  if (now < msgFlashUntil && !dark) {                   // neue Nachricht: alle LEDs blitzen magenta
    if ((now / 200) % 2 == 0) fill_solid(leds, NUM_LEDS, CRGB::Magenta); else FastLED.clear();
  }

  if (dark) {                                            // Dunkelmodus: alles aus, nur bei fast leerem Akku alle 5 s ein kurzer roter Blitz
    FastLED.clear();
    br = 0;
    if (!onUsb && batLeds >= 1 && batLeds <= 2 && (now % 5000) < 150) { leds[0] = CRGB::Red; br = LED_BLINK_BRIGHT; }
  }
  FastLED.setBrightness(br);
  FastLED.show();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_ROLE, INPUT_PULLUP);
  delay(10);
  isBase = (digitalRead(PIN_ROLE) == LOW);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_BAT, ADC_11db);
  analogSetPinAttenuation(PIN_USB, ADC_11db);

  FastLED.addLeds<WS2812B, LED_GPIO, GRB>(leds, NUM_LEDS);
  prefs.begin("botwins", false);
  ledLevel = constrain((int)prefs.getUChar("led", 0), 0, 3);
  devName = cleanName(prefs.getString("name", ""));
  FastLED.setBrightness(LED_BRIGHT_LEVEL[ledLevel]);
  FastLED.clear(true);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);
  Serial.print(F("I2C-Scan:"));
  int found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.print(F(" 0x")); Serial.print(a, HEX); found++; }
  }
  Serial.println(found ? F("") : F(" nichts gefunden (SDA D4, SCL D5, 3V3 und GND am Sensor pruefen)"));
  bmeOk = bme.begin(0x76, &Wire) || bme.begin(0x77, &Wire);
  Serial.println(bmeOk ? F("BME280 ok") : F("BME280 nicht gefunden"));
  if (bmeOk) bme.setSampling(Adafruit_BME280::MODE_FORCED, Adafruit_BME280::SAMPLING_X1, Adafruit_BME280::SAMPLING_X1,
                             Adafruit_BME280::SAMPLING_X1, Adafruit_BME280::FILTER_OFF, Adafruit_BME280::STANDBY_MS_0_5);

  Serial1.begin(115200, SERIAL_8N1, PIN_GPS_RX, PIN_GPS_TX);
  updatePower();
  bleInit();
  loraInit();
  logInit();
  Serial.print(F("Rolle: ")); Serial.println(isBase ? F("BASE") : F("ORBIT"));
}

void loop() {
  static uint32_t lastData = 0;
  readGps();
  loraLoop();
  serialCmd();
  otaLoop();                                                       // Firmware-Update (v14)
  while (bleInTail != bleInHead) { String l = bleIn[bleInTail]; bleInTail = (bleInTail + 1) % 6; handleBleLine(l); }
  if ((int32_t)(millis() - nameTxAt) >= 0) {                      // eigenen Namen dem Gegenstueck mitteilen (nach Aenderung und alle 2 min)
    if (devName.length() || nameChanged) { pushCtl(String("NM,") + myRole() + "," + devName); nameChanged = false; }
    nameTxAt = millis() + 120000;
  }
  if (replayPending && bleConnected && millis() >= replayAt) { replayPending = false; for (int i = 0; i < inboxN; i++) sendInboxLine(inbox[i]); }

  if (millis() - lastData >= 1000) {
    lastData = millis();
    updatePower();
    if (bmeOk) { bme.takeForcedMeasurement(); tempC = bme.readTemperature(); humP = bme.readHumidity(); pressHpa = bme.readPressure() / 100.0f; }
    sendData();
    logTick();
    trkTick();
  }
  trkSendStep();                                                   // Track-Abruf weiterschicken, falls einer laeuft
  render();
}

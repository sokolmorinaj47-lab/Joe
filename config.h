// ============================================================
//  Automatische Bewässerungsanlage – ESP32
//  Steuert eine Pumpe über Relais, liest Bodenfeuchte- und
//  DHT22-Sensor, bietet Zeitpläne und eine Weboberfläche mit
//  Verlauf/Statistik.
//
//  Benötigte Bibliotheken (über Bibliotheksverwalter installieren):
//   - ESP Async WebServer (me-no-dev/ESPAsyncWebServer)
//   - Async TCP            (me-no-dev/AsyncTCP)
//   - ArduinoJson           (Version 6.x, von Benoit Blanchon)
//   - DHT sensor library    (von Adafruit)
//   - Adafruit Unified Sensor (Abhängigkeit der DHT-Bibliothek)
//
//  Board:  "ESP32 Dev Module" (oder passendes ESP32-Board)
//  Datei-System hochladen: "ESP32 Sketch Data Upload" Tool
//  (siehe README.md für genaue Anleitung)
// ============================================================

#include <WiFi.h>
#include <time.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <DHT.h>
#include "config.h"

// ---------- Globale Objekte ----------
AsyncWebServer server(80);
DHT dht(PIN_DHT22, DHT22);

// ---------- Laufzeit-Zustand ----------
struct {
  float temperatur   = NAN;
  float luftfeuchte   = NAN;
  int   bodenfeuchte  = 0;      // in %
  bool  pumpeAn       = false;
  unsigned long pumpeEndeMs = 0; // 0 = kein Timer aktiv
  time_t letzteAutoBewaesserung = 0;
} status;

struct {
  bool autoModus          = STANDARD_AUTO_MODUS;
  int  feuchteSchwelle     = STANDARD_FEUCHTE_SCHWELLE;
  int  bewaesserungSek     = STANDARD_BEWAESSERUNG_SEK;
  int  autoSperreMin       = STANDARD_AUTO_SPERRE_MIN;
} einstellungen;

#define MAX_ZEITPLAENE 10
struct Zeitplan {
  int  id;
  int  stunde;
  int  minute;
  int  dauerSek;
  bool tage[7];   // 0=So,1=Mo,...6=Sa
  bool aktiv;
};
Zeitplan zeitplaene[MAX_ZEITPLAENE];
int anzahlZeitplaene = 0;
int naechsteZeitplanId = 1;

unsigned long letzterSensorRead = 0;
unsigned long letzteHistorie = 0;
int letzteGeprüfteMinute = -1;

// ============================================================
//  LittleFS Hilfsfunktionen
// ============================================================
void einstellungenLaden() {
  if (!LittleFS.exists("/settings.json")) return;
  File f = LittleFS.open("/settings.json", "r");
  DynamicJsonDocument doc(512);
  if (deserializeJson(doc, f) == DeserializationError::Ok) {
    einstellungen.autoModus      = doc["autoModus"]      | STANDARD_AUTO_MODUS;
    einstellungen.feuchteSchwelle = doc["feuchteSchwelle"] | STANDARD_FEUCHTE_SCHWELLE;
    einstellungen.bewaesserungSek = doc["bewaesserungSek"] | STANDARD_BEWAESSERUNG_SEK;
    einstellungen.autoSperreMin   = doc["autoSperreMin"]   | STANDARD_AUTO_SPERRE_MIN;
  }
  f.close();
}

void einstellungenSpeichern() {
  DynamicJsonDocument doc(512);
  doc["autoModus"]       = einstellungen.autoModus;
  doc["feuchteSchwelle"]  = einstellungen.feuchteSchwelle;
  doc["bewaesserungSek"]  = einstellungen.bewaesserungSek;
  doc["autoSperreMin"]    = einstellungen.autoSperreMin;
  File f = LittleFS.open("/settings.json", "w");
  serializeJson(doc, f);
  f.close();
}

void zeitplaeneLaden() {
  anzahlZeitplaene = 0;
  if (!LittleFS.exists("/schedules.json")) return;
  File f = LittleFS.open("/schedules.json", "r");
  DynamicJsonDocument doc(4096);
  if (deserializeJson(doc, f) == DeserializationError::Ok) {
    JsonArray arr = doc.as<JsonArray>();
    for (JsonObject o : arr) {
      if (anzahlZeitplaene >= MAX_ZEITPLAENE) break;
      Zeitplan &z = zeitplaene[anzahlZeitplaene];
      z.id       = o["id"];
      z.stunde   = o["stunde"];
      z.minute   = o["minute"];
      z.dauerSek = o["dauerSek"];
      z.aktiv    = o["aktiv"] | true;
      JsonArray tage = o["tage"];
      for (int i = 0; i < 7; i++) z.tage[i] = tage[i] | false;
      if (z.id >= naechsteZeitplanId) naechsteZeitplanId = z.id + 1;
      anzahlZeitplaene++;
    }
  }
  f.close();
}

void zeitplaeneSpeichern() {
  DynamicJsonDocument doc(4096);
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; i < anzahlZeitplaene; i++) {
    JsonObject o = arr.createNestedObject();
    o["id"]       = zeitplaene[i].id;
    o["stunde"]   = zeitplaene[i].stunde;
    o["minute"]   = zeitplaene[i].minute;
    o["dauerSek"] = zeitplaene[i].dauerSek;
    o["aktiv"]    = zeitplaene[i].aktiv;
    JsonArray tage = o.createNestedArray("tage");
    for (int t = 0; t < 7; t++) tage.add(zeitplaene[i].tage[t]);
  }
  File f = LittleFS.open("/schedules.json", "w");
  serializeJson(doc, f);
  f.close();
}

// Verlauf als Ringpuffer in einer JSON-Datei. Für einen Hobby-Projekt-Umfang
// (alle 15 Min ein Eintrag, max. 200 Einträge) ist das komplette Neuschreiben
// der Datei unproblematisch.
void historieEintragen(const char* ereignis) {
  DynamicJsonDocument doc(16384);
  JsonArray arr;
  if (LittleFS.exists("/history.json")) {
    File f = LittleFS.open("/history.json", "r");
    deserializeJson(doc, f);
    f.close();
    arr = doc.as<JsonArray>();
    if (arr.isNull()) arr = doc.to<JsonArray>();
  } else {
    arr = doc.to<JsonArray>();
  }

  while ((int)arr.size() >= HISTORIE_MAX_EINTRAEGE) arr.remove(0);

  JsonObject o = arr.createNestedObject();
  o["t"]    = time(nullptr);
  o["temp"] = isnan(status.temperatur) ? nullptr : round(status.temperatur * 10) / 10.0;
  o["hum"]  = isnan(status.luftfeuchte) ? nullptr : round(status.luftfeuchte * 10) / 10.0;
  o["soil"] = status.bodenfeuchte;
  o["pump"] = status.pumpeAn;
  o["evt"]  = ereignis;

  File f = LittleFS.open("/history.json", "w");
  serializeJson(doc, f);
  f.close();
}

// ============================================================
//  Sensorik & Pumpensteuerung
// ============================================================
void sensorenLesen() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t)) status.temperatur = t;
  if (!isnan(h)) status.luftfeuchte = h;

  int roh = analogRead(PIN_BODENFEUCHTE);
  long prozent = map(roh, BODEN_TROCKEN_ROHWERT, BODEN_NASS_ROHWERT, 0, 100);
  status.bodenfeuchte = constrain(prozent, 0, 100);
}

void pumpeSchalten(bool an, const char* ereignis) {
  digitalWrite(PIN_RELAY_PUMPE, (an != RELAY_AKTIV_LOW) ? HIGH : LOW);
  status.pumpeAn = an;
  if (an) {
    Serial.printf("Pumpe AN (%s)\n", ereignis);
  } else {
    Serial.printf("Pumpe AUS (%s)\n", ereignis);
    status.pumpeEndeMs = 0;
  }
  historieEintragen(ereignis);
}

void pumpeStarten(int dauerSek, const char* ereignis) {
  pumpeSchalten(true, ereignis);
  status.pumpeEndeMs = millis() + (unsigned long)dauerSek * 1000UL;
}

void autoUndZeitplanPruefen() {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);

  // --- Zeitpläne: einmal pro Minute prüfen ---
  if (t.tm_min != letzteGeprüfteMinute) {
    letzteGeprüfteMinute = t.tm_min;
    for (int i = 0; i < anzahlZeitplaene; i++) {
      Zeitplan &z = zeitplaene[i];
      if (z.aktiv && z.stunde == t.tm_hour && z.minute == t.tm_min && z.tage[t.tm_wday]) {
        if (!status.pumpeAn) pumpeStarten(z.dauerSek, "zeitplan");
      }
    }
  }

  // --- Automatische Bewässerung bei Trockenheit ---
  if (einstellungen.autoModus && !status.pumpeAn) {
    bool sperreAbgelaufen = (status.letzteAutoBewaesserung == 0) ||
      (now - status.letzteAutoBewaesserung >= (time_t)einstellungen.autoSperreMin * 60);
    if (status.bodenfeuchte < einstellungen.feuchteSchwelle && sperreAbgelaufen) {
      pumpeStarten(einstellungen.bewaesserungSek, "auto");
      status.letzteAutoBewaesserung = now;
    }
  }

  // --- Pumpen-Timer (nicht blockierend) ---
  if (status.pumpeAn && status.pumpeEndeMs != 0 && millis() >= status.pumpeEndeMs) {
    pumpeSchalten(false, "timer_ende");
  }
}

// ============================================================
//  WLAN & Zeit
// ============================================================
void wifiVerbinden() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Verbinde mit WLAN");
  int versuche = 0;
  while (WiFi.status() != WL_CONNECTED && versuche < 40) {
    delay(500);
    Serial.print(".");
    digitalWrite(PIN_STATUS_LED, !digitalRead(PIN_STATUS_LED));
    versuche++;
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Verbunden, IP-Adresse: ");
    Serial.println(WiFi.localIP());
    digitalWrite(PIN_STATUS_LED, HIGH);
  } else {
    Serial.println("WLAN-Verbindung fehlgeschlagen – Neustart in 10s");
    delay(10000);
    ESP.restart();
  }
}

// ============================================================
//  Web-API
// ============================================================
void apiEinrichten() {

  // Statische Dateien der Weboberfläche (index.html, style.css, script.js)
  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

  // GET /api/status
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request) {
    DynamicJsonDocument doc(512);
    doc["temperatur"]   = isnan(status.temperatur) ? nullptr : status.temperatur;
    doc["luftfeuchte"]  = isnan(status.luftfeuchte) ? nullptr : status.luftfeuchte;
    doc["bodenfeuchte"] = status.bodenfeuchte;
    doc["pumpeAn"]      = status.pumpeAn;
    doc["autoModus"]    = einstellungen.autoModus;
    doc["feuchteSchwelle"] = einstellungen.feuchteSchwelle;
    doc["bewaesserungSek"] = einstellungen.bewaesserungSek;
    doc["autoSperreMin"]   = einstellungen.autoSperreMin;
    doc["zeit"]         = time(nullptr);
    doc["wlanSignal"]   = WiFi.RSSI();
    String out;
    serializeJson(doc, out);
    request->send(200, "application/json", out);
  });

  // POST /api/pump  body: {"an": true/false}
  AsyncCallbackJsonWebHandler *pumpeHandler = new AsyncCallbackJsonWebHandler(
    "/api/pump",
    [](AsyncWebServerRequest *request, JsonVariant &json) {
      JsonObject o = json.as<JsonObject>();
      bool an = o["an"] | false;
      if (an) {
        pumpeStarten(einstellungen.bewaesserungSek, "manuell");
      } else {
        pumpeSchalten(false, "manuell");
      }
      request->send(200, "application/json", "{\"ok\":true}");
    });
  server.addHandler(pumpeHandler);

  // POST /api/settings
  AsyncCallbackJsonWebHandler *settingsHandler = new AsyncCallbackJsonWebHandler(
    "/api/settings",
    [](AsyncWebServerRequest *request, JsonVariant &json) {
      JsonObject o = json.as<JsonObject>();
      if (!o["autoModus"].isNull())       einstellungen.autoModus = o["autoModus"];
      if (!o["feuchteSchwelle"].isNull())  einstellungen.feuchteSchwelle = o["feuchteSchwelle"];
      if (!o["bewaesserungSek"].isNull())  einstellungen.bewaesserungSek = o["bewaesserungSek"];
      if (!o["autoSperreMin"].isNull())    einstellungen.autoSperreMin = o["autoSperreMin"];
      einstellungenSpeichern();
      request->send(200, "application/json", "{\"ok\":true}");
    });
  server.addHandler(settingsHandler);

  // GET /api/schedules
  server.on("/api/schedules", HTTP_GET, [](AsyncWebServerRequest *request) {
    DynamicJsonDocument doc(4096);
    JsonArray arr = doc.to<JsonArray>();
    for (int i = 0; i < anzahlZeitplaene; i++) {
      JsonObject o = arr.createNestedObject();
      o["id"]       = zeitplaene[i].id;
      o["stunde"]   = zeitplaene[i].stunde;
      o["minute"]   = zeitplaene[i].minute;
      o["dauerSek"] = zeitplaene[i].dauerSek;
      o["aktiv"]    = zeitplaene[i].aktiv;
      JsonArray tage = o.createNestedArray("tage");
      for (int t = 0; t < 7; t++) tage.add(zeitplaene[i].tage[t]);
    }
    String out;
    serializeJson(doc, out);
    request->send(200, "application/json", out);
  });

  // POST /api/schedules  (neuen Zeitplan anlegen)
  AsyncCallbackJsonWebHandler *addSchedHandler = new AsyncCallbackJsonWebHandler(
    "/api/schedules",
    [](AsyncWebServerRequest *request, JsonVariant &json) {
      if (anzahlZeitplaene >= MAX_ZEITPLAENE) {
        request->send(400, "application/json", "{\"ok\":false,\"fehler\":\"Maximale Anzahl Zeitpläne erreicht\"}");
        return;
      }
      JsonObject o = json.as<JsonObject>();
      Zeitplan &z = zeitplaene[anzahlZeitplaene];
      z.id       = naechsteZeitplanId++;
      z.stunde   = o["stunde"] | 6;
      z.minute   = o["minute"] | 0;
      z.dauerSek = o["dauerSek"] | einstellungen.bewaesserungSek;
      z.aktiv    = true;
      JsonArray tage = o["tage"];
      for (int i = 0; i < 7; i++) z.tage[i] = tage[i] | false;
      anzahlZeitplaene++;
      zeitplaeneSpeichern();
      request->send(200, "application/json", "{\"ok\":true}");
    });
  server.addHandler(addSchedHandler);

  // DELETE /api/schedules?id=3
  server.on("/api/schedules", HTTP_DELETE, [](AsyncWebServerRequest *request) {
    if (!request->hasParam("id")) {
      request->send(400, "application/json", "{\"ok\":false}");
      return;
    }
    int id = request->getParam("id")->value().toInt();
    int schreibIdx = 0;
    for (int i = 0; i < anzahlZeitplaene; i++) {
      if (zeitplaene[i].id != id) {
        zeitplaene[schreibIdx++] = zeitplaene[i];
      }
    }
    anzahlZeitplaene = schreibIdx;
    zeitplaeneSpeichern();
    request->send(200, "application/json", "{\"ok\":true}");
  });

  // GET /api/history
  server.on("/api/history", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (LittleFS.exists("/history.json")) {
      request->send(LittleFS, "/history.json", "application/json");
    } else {
      request->send(200, "application/json", "[]");
    }
  });

  server.onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "text/plain", "Nicht gefunden");
  });

  server.begin();
}

// ============================================================
//  Setup & Loop
// ============================================================
void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAY_PUMPE, OUTPUT);
  pinMode(PIN_STATUS_LED, OUTPUT);
  pumpeSchalten(false, "start");

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS konnte nicht gestartet werden!");
  }

  dht.begin();
  einstellungenLaden();
  zeitplaeneLaden();

  wifiVerbinden();

  configTzTime(TZ_INFO, NTP_SERVER);
  Serial.println("Warte auf Zeitsynchronisation...");
  struct tm t;
  int versuche = 0;
  while (!getLocalTime(&t) && versuche < 20) { delay(500); versuche++; }

  sensorenLesen();
  apiEinrichten();
  Serial.println("Webserver gestartet.");
}

void loop() {
  unsigned long jetzt = millis();

  if (jetzt - letzterSensorRead >= SENSOR_INTERVALL_MS) {
    letzterSensorRead = jetzt;
    sensorenLesen();
  }

  autoUndZeitplanPruefen();

  if (jetzt - letzteHistorie >= HISTORIE_INTERVALL_MS) {
    letzteHistorie = jetzt;
    historieEintragen("messung");
  }
}

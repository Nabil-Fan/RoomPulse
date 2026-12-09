/*
  RoomPulse - firmware ESP32 (node sensor + aktuator)
  ----------------------------------------------------
  Satu file untuk dua dunia:
    SIMULATION 1  -> jalan di Wokwi (DHT22, relay aktif-HIGH, log debug aktif)
    SIMULATION 0  -> hardware nyata (DHT11, relay aktif-LOW, output murni JSON)

  ESP32 -> laptop : 1 baris JSON per detik, 115200 baud
  laptop -> ESP32 : C,<lampu 0/1>,<kipas 0/1>,<mode A/Q/V>   contoh: C,1,0,Q
                    Z   (nol-kan penghitung PIR dan pintu)
                    ?   (bantuan)

  Mode hanya mengatur LED status:
    A = ACTIVE (LED nyala)   Q = QUIET_OCCUPIED (LED berkedip)   V = VACANT (LED mati)

  Baris yang diawali '#' hanya muncul di mode simulasi (diagnostik).
*/

#include <Arduino.h>
#include "DHTesp.h"

// =====================================================================
//  PENGATURAN
// =====================================================================
#define SIMULATION 1

#if SIMULATION
  #define DHT_KIND          DHTesp::DHT22   // Wokwi hanya menyediakan DHT22
  #define RELAY_ACTIVE_LOW  0               // relay Wokwi: IN HIGH = relay ON
  #define DEBUG_EVENTS      1
  const uint32_t SEQ_TIMEOUT_MS = 8000;     // geser switch dengan mouse itu lambat
#else
  #define DHT_KIND          DHTesp::DHT11
  #define RELAY_ACTIVE_LOW  1               // kebanyakan modul relay: IN LOW = ON
  #define DEBUG_EVENTS      0
  const uint32_t SEQ_TIMEOUT_MS = 1500;     // orang melewati dua sensor < 1,5 detik
#endif

#if DEBUG_EVENTS
  #define DBG(...) Serial.printf(__VA_ARGS__)
#else
  #define DBG(...) ((void)0)
#endif

// ---- Pin (sama dengan PANDUAN.md) ----
const uint8_t PIN_PIR  = 27;
const uint8_t PIN_IR_A = 32;   // sensor sisi luar pintu
const uint8_t PIN_IR_B = 33;   // sensor sisi dalam
const uint8_t PIN_DHT  = 4;
const uint8_t PIN_LDR  = 34;   // ADC1, aman dipakai
const uint8_t PIN_LAMP = 26;   // relay IN1
const uint8_t PIN_FAN  = 25;   // relay IN2
const uint8_t PIN_LED  = 2;    // LED status (bawaan board asli)

// ---- Waktu ----
const uint32_t REPORT_MS     = 1000;   // kirim JSON tiap 1 detik
const uint32_t DHT_PERIOD_MS = 2000;   // DHT22 minimal 2 dtk, DHT11 minimal 1 dtk
const uint32_t DHT_STALE_MS  = 10000;  // lewat ini tanpa data valid -> kirim -1
const uint16_t PIR_HOLD_MS   = 50;
const uint16_t IR_HOLD_MS    = 30;

// =====================================================================
//  Debounce sederhana: status baru dianggap sah kalau stabil >= holdMs
// =====================================================================
class Debounce {
 public:
  void begin(uint8_t pin, uint8_t inputMode, bool activeLow) {
    _pin = pin;
    _activeLow = activeLow;
    pinMode(pin, inputMode);
    _raw = _read();
    _state = _raw;
    _t = millis();
  }
  // true jika status stabil baru saja berubah
  bool update(uint16_t holdMs) {
    bool r = _read();
    uint32_t now = millis();
    if (r != _raw) { _raw = r; _t = now; }
    if (_raw != _state && (uint32_t)(now - _t) >= holdMs) {
      _state = _raw;
      return true;
    }
    return false;
  }
  bool active() const { return _state; }  // PIR: ada gerak | IR: terhalang

 private:
  bool _read() const {
    bool v = (digitalRead(_pin) == HIGH);
    return _activeLow ? !v : v;
  }
  uint8_t _pin = 0;
  bool _activeLow = false, _raw = false, _state = false;
  uint32_t _t = 0;
};

// =====================================================================
//  Variabel global
// =====================================================================
Debounce pir, irA, irB;
DHTesp dht;

uint32_t pirTotal = 0, inTotal = 0, outTotal = 0;

// Urutan lintasan pintu: A lalu B = masuk, B lalu A = keluar
bool aPending = false, bPending = false;
uint32_t aTime = 0, bTime = 0;

bool lampOn = true, fanOn = true;      // relay ON saat boot (aman)
char mode = 'A';
bool haveCmd = false;
uint32_t lastCmdMs = 0;

float lastTemp = -1.0f, lastHum = -1.0f;
bool dhtEverGood = false;
uint32_t lastDhtTry = 0, lastDhtGood = 0;

uint32_t lastReport = 0;

char rx[48];
uint8_t rxLen = 0;
uint32_t rxLast = 0;

// =====================================================================
//  Relay
// =====================================================================
void relayWrite(uint8_t pin, bool on) {
  bool level = on ? !RELAY_ACTIVE_LOW : RELAY_ACTIVE_LOW;
  digitalWrite(pin, level ? HIGH : LOW);
}

void applyOutputs() {
  relayWrite(PIN_LAMP, lampOn);
  relayWrite(PIN_FAN, fanOn);
}

// =====================================================================
//  Sensor pintu: arah masuk / keluar
// =====================================================================
void onBlocked(bool isA, uint32_t now) {
  if (isA) {
    if (bPending && (uint32_t)(now - bTime) <= SEQ_TIMEOUT_MS) {      // B lalu A
      outTotal++;
      aPending = bPending = false;
      DBG("# EVENT OUT  in=%lu out=%lu\n", (unsigned long)inTotal, (unsigned long)outTotal);
    } else {
      aPending = true;
      aTime = now;
    }
  } else {
    if (aPending && (uint32_t)(now - aTime) <= SEQ_TIMEOUT_MS) {      // A lalu B
      inTotal++;
      aPending = bPending = false;
      DBG("# EVENT IN   in=%lu out=%lu\n", (unsigned long)inTotal, (unsigned long)outTotal);
    } else {
      bPending = true;
      bTime = now;
    }
  }
}

// =====================================================================
//  DHT (cache nilai terakhir yang valid)
// =====================================================================
void readDht(uint32_t now) {
  if ((uint32_t)(now - lastDhtTry) < DHT_PERIOD_MS) return;
  lastDhtTry = now;

  TempAndHumidity d = dht.getTempAndHumidity();
  bool ok = (dht.getStatus() == 0) && !isnan(d.temperature) && !isnan(d.humidity);
  if (ok) {
    lastTemp = d.temperature;
    lastHum = d.humidity;
    dhtEverGood = true;
    lastDhtGood = now;
  } else if (!dhtEverGood || (uint32_t)(now - lastDhtGood) > DHT_STALE_MS) {
    lastTemp = -1.0f;
    lastHum = -1.0f;
  }
}

int readLdr() {
  long sum = 0;
  for (int i = 0; i < 8; i++) sum += analogRead(PIN_LDR);
  return (int)(sum / 8);
}

// =====================================================================
//  Laporan JSON
// =====================================================================
void report(uint32_t now) {
  long cmdAge = haveCmd ? (long)((uint32_t)(now - lastCmdMs) / 1000) : -1L;
  Serial.printf(
      "{\"t_ms\":%lu,\"pir\":%d,\"pir_total\":%lu,\"ir_a\":%d,\"ir_b\":%d,"
      "\"in_total\":%lu,\"out_total\":%lu,\"ldr_raw\":%d,"
      "\"temperature\":%.1f,\"humidity\":%.1f,"
      "\"lamp\":%d,\"fan\":%d,\"mode\":\"%c\",\"cmd_age_s\":%ld}\n",
      (unsigned long)now, pir.active() ? 1 : 0, (unsigned long)pirTotal,
      irA.active() ? 1 : 0, irB.active() ? 1 : 0,
      (unsigned long)inTotal, (unsigned long)outTotal, readLdr(),
      lastTemp, lastHum,
      lampOn ? 1 : 0, fanOn ? 1 : 0, mode, cmdAge);
}

// =====================================================================
//  Perintah dari laptop
// =====================================================================
void handleLine(char* s) {
  while (*s == ' ' || *s == '\t') s++;
  if (*s == 0) return;

  char cmd = (char)toupper((unsigned char)s[0]);

  if (cmd == 'C') {
    int lamp = -1, fan = -1;
    char m = mode;
    int n = sscanf(s + 1, " , %d , %d , %c", &lamp, &fan, &m);
    m = (char)toupper((unsigned char)m);
    bool modeOk = (m == 'A' || m == 'Q' || m == 'V');
    if (n >= 2 && (lamp == 0 || lamp == 1) && (fan == 0 || fan == 1) && (n < 3 || modeOk)) {
      lampOn = (lamp == 1);
      fanOn = (fan == 1);
      if (n >= 3) mode = m;
      applyOutputs();
      haveCmd = true;
      lastCmdMs = millis();
      DBG("# OK lamp=%d fan=%d mode=%c\n", lampOn ? 1 : 0, fanOn ? 1 : 0, mode);
    } else {
      DBG("# ERR format: C,<lampu 0/1>,<kipas 0/1>,<mode A/Q/V>\n");
    }
  } else if (cmd == 'Z') {
    pirTotal = inTotal = outTotal = 0;
    aPending = bPending = false;
    DBG("# OK penghitung di-nol-kan\n");
  } else if (cmd == '?') {
    DBG("# Perintah: C,lampu,kipas,mode (mis. C,1,0,Q) | Z = reset penghitung\n");
  } else {
    DBG("# ERR perintah tidak dikenal: %s\n", s);
  }
}

void pollSerial(uint32_t now) {
  while (Serial.available()) {
    char c = (char)Serial.read();
    rxLast = now;
    if (c == '\n' || c == '\r') {
      if (rxLen > 0) {
        rx[rxLen] = 0;
        handleLine(rx);
        rxLen = 0;
      }
    } else if (rxLen < sizeof(rx) - 1) {
      rx[rxLen++] = c;
    } else {
      rxLen = 0;  // terlalu panjang, buang
    }
  }
  // Serial Monitor tanpa "newline": proses sisa buffer setelah diam 150 ms
  if (rxLen > 0 && (uint32_t)(now - rxLast) > 150) {
    rx[rxLen] = 0;
    handleLine(rx);
    rxLen = 0;
  }
}

void updateStatusLed(uint32_t now) {
  if (mode == 'A')      digitalWrite(PIN_LED, HIGH);
  else if (mode == 'Q') digitalWrite(PIN_LED, ((now / 500) % 2) ? HIGH : LOW);
  else                  digitalWrite(PIN_LED, LOW);
}

// =====================================================================
//  setup / loop
// =====================================================================
void setup() {
  Serial.begin(115200);

  pinMode(PIN_LAMP, OUTPUT);
  pinMode(PIN_FAN, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  applyOutputs();

  pir.begin(PIN_PIR, INPUT, false);
  irA.begin(PIN_IR_A, INPUT_PULLUP, true);   // modul IR: LOW = terhalang
  irB.begin(PIN_IR_B, INPUT_PULLUP, true);
  dht.setup(PIN_DHT, DHT_KIND);

  DBG("# RoomPulse firmware | SIMULATION=%d | relay aktif-%s\n",
      SIMULATION, RELAY_ACTIVE_LOW ? "LOW" : "HIGH");
  DBG("# Ketik ? untuk bantuan perintah\n");
}

void loop() {
  uint32_t now = millis();

  if (pir.update(PIR_HOLD_MS) && pir.active()) {
    pirTotal++;
    DBG("# EVENT PIR  total=%lu\n", (unsigned long)pirTotal);
  }
  if (irA.update(IR_HOLD_MS) && irA.active()) onBlocked(true, now);
  if (irB.update(IR_HOLD_MS) && irB.active()) onBlocked(false, now);

  pollSerial(now);
  readDht(now);
  updateStatusLed(now);

  if ((uint32_t)(now - lastReport) >= REPORT_MS) {
    lastReport = now;
    report(now);
  }

  delay(5);  // memberi napas ke simulator
}

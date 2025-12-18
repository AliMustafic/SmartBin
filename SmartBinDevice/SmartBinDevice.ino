#include <ESP8266WiFi.h>
#include <ESP8266WiFiMulti.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPClient.h>
#include <EEPROM.h>
#include <ArduinoJson.h>
#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>
#include <Servo.h>

// ═══════════════════════════════════════════════════════════
// WIFI MANAGER KONFIGURACIJA
// ═══════════════════════════════════════════════════════════

#define STATUS_LED LED_BUILTIN
#define MAX_WIFI_NETWORKS 10
const size_t EEPROM_SIZE = 2048;

ESP8266WebServer server(80);
ESP8266WiFiMulti wifiMulti;

struct WiFiCredential {
    char ssid[32];
    char password[64];
};

bool isAPMode = false;
bool isConnectedToWiFi = false;
unsigned long lastWiFiCheck = 0;
const long wifiCheckInterval = 30000;
int savedNetworkCount = 0;

// ═══════════════════════════════════════════════════════════
// SMARTBIN KONFIGURACIJA
// ═══════════════════════════════════════════════════════════

const char* apiHost = "172.20.10.2";
const int   apiPort = 5000;

const int trigPin = D6;
const int echoPin = D5;
const int irPin = D1;
const int gpsRxPin = D8;
const int gpsTxPin = D7;
const int servoPin = D2;

Servo lidServo;
const int SERVO_CLOSED_ANGLE = 110;
const int SERVO_OPEN_ANGLE   = 0;
unsigned long lidOpenedAt = 0;
bool lidIsOpen = false;
const unsigned long LID_OPEN_TIME = 3000;

SoftwareSerial gpsSerial(gpsTxPin, gpsRxPin);
TinyGPSPlus gps;

long duration;
float distanceCm;

// ═══════════════════════════════════════════════════════════
// WIFI MANAGER FUNKCIJE - PROTOTIPOVI
// ═══════════════════════════════════════════════════════════

void loadSavedNetworks();
void saveNetwork(const String &ssid, const String &password);
void removeNetwork(const String &ssid);
bool connectToKnownNetworks();
void startAPMode();
void setupWebServer();
void handleRoot();
void handleScan();
void handleConnect();
void handleSavedNetworks();
void handleRemoveNetwork();
void handleStatus();
void updateLEDStatus();

// ═══════════════════════════════════════════════════════════
// SMARTBIN - TELEMETRIJA
// ═══════════════════════════════════════════════════════════

void sendTelemetry(float distanceCm, double lat, double lon, bool hasFix)
{
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected, skip send");
    return;
  }

  HTTPClient http;
  WiFiClient client;

  String url = String("http://") + apiHost + ":" + String(apiPort) + "/api/telemetry";
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");

  String json = "{";
  json += "\"distanceCm\":" + String(distanceCm, 2);

  if (hasFix) {
    json += ",\"latitude\":" + String(lat, 6);
    json += ",\"longitude\":" + String(lon, 6);
  }

  json += "}";

  Serial. print("JSON: ");
  Serial.println(json);

  int httpCode = http.POST(json);
  Serial.print("HTTP POST -> code: ");
  Serial.println(httpCode);

  http.end();
}

// ═══════════════════════════════════════════════════════════
// SETUP
// ═══════════════════════════════════════════════════════════

void setup() {
  Serial.begin(9600);
  pinMode(STATUS_LED, OUTPUT);
  EEPROM.begin(EEPROM_SIZE);

  Serial.println("\n═══════════════════════════════════════");
  Serial.println("   SmartBin + WiFi Manager");
  Serial.println("═══════════════════════════════════════");

  // --- SmartBin Hardware ---
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(irPin, INPUT_PULLUP);

  gpsSerial.begin(9600);

  lidServo.attach(servoPin);
  lidServo.write(SERVO_CLOSED_ANGLE);
  delay(500);

  Serial.println("Hardware READY");

  // --- WiFi Manager ---
  loadSavedNetworks();

  if (savedNetworkCount == 0) {
    Serial.println("Nema sacuvanih mreza.  Pokrecem AP mod.. .");
    startAPMode();
  } else {
    Serial. println("\nSkeniram poznate WiFi mreze...");
    if (connectToKnownNetworks()) {
      Serial.println("Povezan na poznatu mrezu!");
      Serial.print("  SSID: ");
      Serial.println(WiFi.SSID());
      Serial.print("  IP: ");
      Serial.println(WiFi.localIP());
      Serial.print("  Signal: ");
      Serial.print(WiFi. RSSI());
      Serial.println(" dBm");

      isConnectedToWiFi = true;
      isAPMode = false;

      for (int i = 0; i < 6; i++) {
        digitalWrite(STATUS_LED, HIGH);
        delay(100);
        digitalWrite(STATUS_LED, LOW);
        delay(100);
      }
    } else {
      Serial.println("Nema poznatih mreza u blizini!");
      startAPMode();
    }
  }

  setupWebServer();
  server.begin();
  Serial.println("Web server pokrenut!");
  Serial.println("═══════════════════════════════════════");
  Serial.println("SmartBin - Ultrasonic + GPS + HTTP + IR + Servo");
  Serial.println("═══════════════════════════════════════\n");
}

// ═══════════════════════════════════════════════════════════
// LOOP - TVOJ ORIGINALNI KOD + WIFI MANAGER
// ═══════════════════════════════════════════════════════════

void loop() {
  // WiFi Manager (non-blocking)
  server.handleClient();
  updateLEDStatus();

  // WiFi reconnect provjera (svakih 30s)
  if (!isAPMode && millis() - lastWiFiCheck > wifiCheckInterval) {
    lastWiFiCheck = millis();

    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("Veza izgubljena!  Pokusavam reconnect...");
      if (connectToKnownNetworks()) {
        Serial.println("Ponovo povezan!");
        isConnectedToWiFi = true;
      } else {
        Serial.println("Nema dostupnih mreza.  Prelazim u AP mod.");
        isConnectedToWiFi = false;
        startAPMode();
      }
    }
  }

  // ═══════════════════════════════════════════════════════════
  // TVOJ ORIGINALNI SMARTBIN KOD - NISTA NIJE PROMIJENJENO
  // ═══════════════════════════════════════════════════════════

  // --- Ultrazvuk mjerenje ---
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH);
  distanceCm = duration * 0.034 / 2.0;

  // --- IR citanje + servo logika ---
  int ir = digitalRead(irPin);

  if (ir == 0 && !lidIsOpen) {
    Serial.print("RUKA!  ");
    lidServo.write(SERVO_OPEN_ANGLE);
    lidOpenedAt = millis();
    lidIsOpen = true;
  } else if (ir != 0 && !lidIsOpen) {
    Serial.print("nije ruka!   ");
  }

  if (lidIsOpen && (millis() - lidOpenedAt >= LID_OPEN_TIME)) {
    lidServo.write(SERVO_CLOSED_ANGLE);
    lidIsOpen = false;
    Serial.print(" (zatvaram poklopac) ");
  }

  Serial.print("Distance: ");
  Serial.print(distanceCm);
  Serial.print(" cm  ");
  Serial.print("IR:  ");
  Serial.print(ir);
  Serial.print("  ");

  // --- GPS citanje ---
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  bool hasFix = gps.location.isValid();
  double lat = 0;
  double lon = 0;

  if (hasFix) {
    lat = gps.location.lat();
    lon = gps.location.lng();

    Serial.print("Lat: ");
    Serial.print(lat, 6);
    Serial.print("  Lon: ");
    Serial.print(lon, 6);
  } else {
    Serial.print("GPS: no fix");
  }

  Serial.println();

  // slanje na backend
  sendTelemetry(distanceCm, lat, lon, hasFix);

  delay(2000);
}

// ═══════════════════════════════════════════════════════════
// WIFI MANAGER FUNKCIJE
// ═══════════════════════════════════════════════════════════

void loadSavedNetworks() {
  EEPROM.get(0, savedNetworkCount);
  if (savedNetworkCount < 0 || savedNetworkCount > MAX_WIFI_NETWORKS) {
    savedNetworkCount = 0;
  }

  Serial.print("Ucitavam ");
  Serial.print(savedNetworkCount);
  Serial.println(" sacuvanih mreza...");

  size_t offset = sizeof(int);
  for (int i = 0; i < savedNetworkCount && i < MAX_WIFI_NETWORKS; i++) {
    WiFiCredential cred;
    EEPROM.get(offset, cred);
    offset += sizeof(WiFiCredential);

    if (strlen(cred.ssid) > 0) {
      wifiMulti.addAP(cred.ssid, cred.password);
      Serial.print("  ");
      Serial.print(i + 1);
      Serial.print(".  ");
      Serial.println(cred.ssid);
    }
  }
}

void saveNetwork(const String &ssid, const String &password) {
  EEPROM.get(0, savedNetworkCount);
  if (savedNetworkCount < 0 || savedNetworkCount > MAX_WIFI_NETWORKS) {
    savedNetworkCount = 0;
  }

  size_t offset = sizeof(int);
  for (int i = 0; i < savedNetworkCount; i++) {
    WiFiCredential cred;
    EEPROM.get(offset, cred);

    if (ssid == String(cred.ssid)) {
      password. toCharArray(cred.password, sizeof(cred.password));
      EEPROM.put(offset, cred);
      EEPROM.commit();
      Serial.print("Azurirana lozinka za:  ");
      Serial.println(ssid);
      return;
    }

    offset += sizeof(WiFiCredential);
  }

  if (savedNetworkCount < MAX_WIFI_NETWORKS) {
    WiFiCredential cred = {};
    ssid.toCharArray(cred.ssid, sizeof(cred.ssid));
    password.toCharArray(cred.password, sizeof(cred.password));

    offset = sizeof(int) + savedNetworkCount * sizeof(WiFiCredential);
    EEPROM.put(offset, cred);

    savedNetworkCount++;
    EEPROM.put(0, savedNetworkCount);
    EEPROM.commit();

    wifiMulti.addAP(cred.ssid, cred. password);

    Serial.print("Nova mreza sacuvana: ");
    Serial.println(ssid);
  } else {
    Serial.println("Memorija puna!  Obrisite neku mrezu prvo.");
  }
}

void removeNetwork(const String &ssid) {
  EEPROM.get(0, savedNetworkCount);
  if (savedNetworkCount < 0 || savedNetworkCount > MAX_WIFI_NETWORKS) {
    savedNetworkCount = 0;
  }

  for (int i = 0; i < savedNetworkCount; i++) {
    size_t offset = sizeof(int) + i * sizeof(WiFiCredential);
    WiFiCredential cred;
    EEPROM.get(offset, cred);

    if (String(cred.ssid) == ssid) {
      for (int j = i; j < savedNetworkCount - 1; j++) {
        WiFiCredential nextCred;
        EEPROM.get(sizeof(int) + (j + 1) * sizeof(WiFiCredential), nextCred);
        EEPROM.put(sizeof(int) + j * sizeof(WiFiCredential), nextCred);
      }

      WiFiCredential blank = {};
      EEPROM. put(sizeof(int) + (savedNetworkCount - 1) * sizeof(WiFiCredential), blank);

      savedNetworkCount--;
      EEPROM.put(0, savedNetworkCount);
      EEPROM.commit();

      Serial.print("Obrisana mreza: ");
      Serial.println(ssid);
      return;
    }
  }
}

bool connectToKnownNetworks() {
  WiFi.mode(WIFI_STA);
  Serial.println("Pokusavam povezivanje.. .");

  for (int i = 0; i < 40; i++) {
    if (wifiMulti.run() == WL_CONNECTED) {
      isAPMode = false;
      isConnectedToWiFi = true;
      return true;
    }
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nPovezivanje neuspjesno");
  return false;
}

void startAPMode() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP("SmartBin-Config", "12345678");

  isAPMode = true;
  isConnectedToWiFi = false;

  Serial.println("\n═══════════════════════════════════════");
  Serial.println("   AP MOD AKTIVIRAN");
  Serial.println("═══════════════════════════════════════");
  Serial.println("  WiFi:  SmartBin-Config");
  Serial.println("  Pass: 12345678");
  Serial.print("  IP: ");
  Serial.println(WiFi.softAPIP());
  Serial.println("  URL: http://192.168.4.1");
  Serial.println("═══════════════════════════════════════\n");
}

void updateLEDStatus() {
  static unsigned long lastBlink = 0;
  static bool ledState = false;

  unsigned long now = millis();

  if (isConnectedToWiFi) {
    digitalWrite(STATUS_LED, LOW);
  } else if (isAPMode) {
    if (now - lastBlink > 200) {
      lastBlink = now;
      ledState = !ledState;
      digitalWrite(STATUS_LED, ledState ?  LOW : HIGH);
    }
  } else {
    if (now - lastBlink > 1000) {
      lastBlink = now;
      ledState = !ledState;
      digitalWrite(STATUS_LED, ledState ? LOW : HIGH);
    }
  }
}

// ═══════════════════════════════════════════════════════════
// WEB SERVER HANDLERI
// ═══════════════════════════════════════════════════════════

void setupWebServer() {
  server.on("/", handleRoot);
  server.on("/scan", handleScan);
  server.on("/connect", HTTP_POST, handleConnect);
  server.on("/saved", handleSavedNetworks);
  server.on("/remove", HTTP_POST, handleRemoveNetwork);
  server.on("/status", handleStatus);
}

void handleRoot() {
  String html = R"rawliteral(
<! DOCTYPE html>
<html lang="bs">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>SmartBin WiFi</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body {
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
            background:  linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            padding: 15px;
        }
        . container {
            max-width:  800px;
            margin: 0 auto;
            background: white;
            border-radius: 16px;
            box-shadow: 0 20px 80px rgba(0,0,0,0.2);
            padding: 20px;
        }
        . header {
            text-align:  center;
            margin-bottom:  20px;
            color: #2d2d2d;
        }
        .header h1 { font-size: 26px; margin-bottom: 10px; }
        .status-badge {
            display: inline-flex;
            align-items: center;
            padding: 10px 16px;
            border-radius: 12px;
            background: #f5f5f5;
            color: #666;
            margin:  8px 0 0;
        }
        .status-online { background: #e6ffed; color: #0c7c2f; }
        .status-ap { background: #e3e8ff; color: #3f51b5; }
        .status-offline { background: #ffebee; color: #b71c1c; }
        .section {
            background: #f8f9ff;
            border:  1px solid #e0e7ff;
            border-radius:  12px;
            padding: 16px;
            margin-bottom:  16px;
        }
        .section h2 { font-size: 18px; margin-bottom: 10px; color: #333; }
        .btn {
            display: inline-flex;
            align-items: center;
            gap: 8px;
            padding: 10px 14px;
            border-radius: 10px;
            border: none;
            font-weight: 600;
            cursor: pointer;
            transition: all 0.2s ease;
        }
        .btn-primary { background: #667eea; color: white; }
        .btn-refresh { background: #e5e7ff; color: #3f51b5; }
        .btn-danger { background: #ff4757; color: white; }
        .btn:hover { transform: translateY(-1px); box-shadow: 0 4px 12px rgba(0,0,0,0.1); }
        .network-list { list-style: none; margin-top: 10px; }
        .network-item {
            display: flex;
            align-items: center;
            justify-content: space-between;
            padding: 12px;
            border-radius:  10px;
            background: white;
            border: 1px solid #eaeaea;
            margin-bottom:  8px;
            cursor: pointer;
        }
        .network-info { display: flex; flex-direction: column; }
        .network-name { font-weight: 700; color: #2d2d2d; }
        .network-signal { color: #666; font-size: 14px; }
        .signal-strong { color: #0c7c2f; }
        .signal-medium { color: #d68b00; }
        .signal-weak { color: #b71c1c; }
        .saved-network {
            display: flex;
            align-items: center;
            justify-content: space-between;
            padding: 10px;
            border-radius:  10px;
            background:  white;
            border: 1px solid #eaeaea;
            margin-bottom: 8px;
        }
        .loader {
            width: 32px; height: 32px;
            border: 4px solid #e5e7ff;
            border-top: 4px solid #667eea;
            border-radius: 50%;
            animation:  spin 1s linear infinite;
            margin: 10px auto;
        }
        @keyframes spin { 100% { transform: rotate(360deg); } }
        #connectModal {
            position: fixed; inset: 0;
            display: none;
            align-items: center;
            justify-content: center;
            background: rgba(0,0,0,0.5);
        }
        .modal-content {
            background: white;
            padding: 20px;
            border-radius: 12px;
            width: 90%;
            max-width: 420px;
            box-shadow: 0 20px 60px rgba(0,0,0,0.2);
        }
        .input-group { margin: 12px 0; }
        . input-group label { display: block; margin-bottom: 6px; color: #555; font-weight: 600; }
        .input-group input {
            width: 100%;
            padding: 10px;
            border: 1px solid #ddd;
            border-radius:  10px;
            font-size:  16px;
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>SmartBin WiFi Manager</h1>
            <p>Upravljanje WiFi mrezama</p>
            <div id="statusBadge" class="status-badge status-offline">Ucitavanje...</div>
        </div>
        <div class="section">
            <h2>Dostupne WiFi Mreze</h2>
            <button class="btn btn-refresh" onclick="scanNetworks()">Skeniraj</button>
            <div id="scanResults">
                <div class="loader"></div>
                <p style="text-align: center; color:#666;">Skeniram...</p>
            </div>
        </div>
        <div class="section">
            <h2>Sacuvane Mreze</h2>
            <div id="savedNetworks"></div>
        </div>
    </div>
    <div id="connectModal">
        <div class="modal-content">
            <h2 style="margin-bottom: 20px;">Povezivanje</h2>
            <div class="input-group">
                <label>WiFi Mreza:</label>
                <input type="text" id="modalSSID" readonly>
            </div>
            <div class="input-group">
                <label>Lozinka:</label>
                <input type="password" id="modalPassword" placeholder="Unesite lozinku">
            </div>
            <button class="btn btn-primary" style="width:100%; margin-bottom:10px;" onclick="connectToNetwork()">Povezi se</button>
            <button class="btn" style="width:100%; background:#ddd;" onclick="closeModal()">Otkazi</button>
        </div>
    </div>
    <script>
        let currentSSID = '';
        window.onload = function() { updateStatus(); loadSavedNetworks(); scanNetworks(); };
        function updateStatus() {
            fetch('/status').then(r => r.json()).then(data => {
                const badge = document.getElementById('statusBadge');
                if (data. connected) { badge.className = 'status-badge status-online'; badge.textContent = 'Povezan:  ' + data.ssid; }
                else if (data.apMode) { badge.className = 'status-badge status-ap'; badge.textContent = 'AP Mod'; }
                else { badge.className = 'status-badge status-offline'; badge.textContent = 'Nije povezan'; }
            });
        }
        function scanNetworks() {
            document.getElementById('scanResults').innerHTML = '<div class="loader"></div><p style="text-align:center; color:#666;">Skeniram...</p>';
            fetch('/scan').then(r => r.json()).then(networks => {
                let html = '<ul class="network-list">';
                networks.forEach(net => {
                    let signalClass = net.rssi > -60 ? 'signal-strong' : (net.rssi > -75 ? 'signal-medium' : 'signal-weak');
                    let signalBars = net.rssi > -60 ? '████' : (net.rssi > -75 ? '███' : '██');
                    html += '<li class="network-item" onclick="showConnectModal(\'' + net.ssid + '\')"><div class="network-info"><div class="network-name">' + net.ssid + '</div><div class="network-signal ' + signalClass + '">' + signalBars + ' ' + net.rssi + ' dBm</div></div><span style="color:#667eea;">→</span></li>';
                });
                html += '</ul>';
                document.getElementById('scanResults').innerHTML = html;
            });
        }
        function loadSavedNetworks() {
            fetch('/saved').then(r => r.json()).then(list => {
                if (list.length === 0) { document.getElementById('savedNetworks').innerHTML = '<p style="color:#666;">Nema sacuvanih mreza.</p>'; return; }
                let html = '';
                list.forEach(ssid => { html += '<div class="saved-network"><div style="font-weight:700;color:#2d2d2d;">' + ssid + '</div><button class="btn btn-danger" onclick="removeNetwork(\'' + ssid + '\')">Obrisi</button></div>'; });
                document.getElementById('savedNetworks').innerHTML = html;
            });
        }
        function showConnectModal(ssid) { currentSSID = ssid; document. getElementById('modalSSID').value = ssid; document.getElementById('modalPassword').value = ''; document.getElementById('connectModal').style.display = 'flex'; }
        function closeModal() { document.getElementById('connectModal').style.display = 'none'; }
        function connectToNetwork() {
            const password = document.getElementById('modalPassword').value;
            if (!currentSSID) return;
            fetch('/connect', { method: 'POST', headers: { 'Content-Type':  'application/x-www-form-urlencoded' }, body: 'ssid=' + encodeURIComponent(currentSSID) + '&password=' + encodeURIComponent(password) })
            .then(r => r.json()).then(res => { alert(res.message); closeModal(); updateStatus(); loadSavedNetworks(); });
        }
        function removeNetwork(ssid) {
            if (!confirm('Obrisi mrezu "' + ssid + '"?')) return;
            fetch('/remove', { method: 'POST', headers: { 'Content-Type':  'application/x-www-form-urlencoded' }, body: 'ssid=' + encodeURIComponent(ssid) })
            .then(r => r.json()).then(() => { loadSavedNetworks(); updateStatus(); });
        }
    </script>
</body>
</html>
  )rawliteral";

  server.send(200, "text/html", html);
}

void handleScan() {
  int n = WiFi.scanNetworks();
  DynamicJsonDocument doc(2048);
  JsonArray arr = doc.to<JsonArray>();

  for (int i = 0; i < n; i++) {
    JsonObject obj = arr. createNestedObject();
    obj["ssid"] = WiFi. SSID(i);
    obj["rssi"] = WiFi. RSSI(i);
  }

  String response;
  serializeJson(arr, response);
  server.send(200, "application/json", response);
}

void handleConnect() {
  String ssid = server.arg("ssid");
  String password = server.arg("password");

  if (ssid.length() == 0) {
    server.send(400, "application/json", "{\"success\":false,\"message\":\"SSID nedostaje\"}");
    return;
  }

  saveNetwork(ssid, password);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid. c_str(), password.c_str());

  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 30) {
    delay(500);
    Serial.print(".");
    retries++;
  }

  DynamicJsonDocument doc(256);
  if (WiFi.status() == WL_CONNECTED) {
    wifiMulti.addAP(ssid.c_str(), password.c_str());
    isConnectedToWiFi = true;
    isAPMode = false;
    doc["success"] = true;
    doc["message"] = "Povezano na mrezu! ";
  } else {
    doc["success"] = false;
    doc["message"] = "Povezivanje nije uspjelo. ";
  }

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleSavedNetworks() {
  EEPROM.get(0, savedNetworkCount);
  if (savedNetworkCount < 0 || savedNetworkCount > MAX_WIFI_NETWORKS) {
    savedNetworkCount = 0;
  }

  DynamicJsonDocument doc(512);
  JsonArray arr = doc.to<JsonArray>();

  size_t offset = sizeof(int);
  for (int i = 0; i < savedNetworkCount; i++) {
    WiFiCredential cred;
    EEPROM.get(offset, cred);
    offset += sizeof(WiFiCredential);

    if (strlen(cred.ssid) > 0) {
      arr.add(String(cred.ssid));
    }
  }

  String response;
  serializeJson(arr, response);
  server.send(200, "application/json", response);
}

void handleRemoveNetwork() {
  String ssid = server.arg("ssid");

  if (ssid.length() == 0) {
    server.send(400, "application/json", "{\"success\":false,\"message\":\"SSID nedostaje\"}");
    return;
  }

  removeNetwork(ssid);
  server.send(200, "application/json", "{\"success\":true}");
}

void handleStatus() {
  DynamicJsonDocument doc(256);
  doc["connected"] = (WiFi.status() == WL_CONNECTED);
  doc["apMode"] = isAPMode;
  doc["ssid"] = WiFi.SSID();
  doc["ip"] = WiFi.localIP().toString();

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}
#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

// WiFi podaci
const char* ssid     = "iPhone";
const char* password = "ali123123";

// IP računara i HTTP port (http://localhost:5000)
const char* apiHost = "172.20.10.2";
const int   apiPort = 5000;

// Ultrazvuk
const int trigPin = D6;
const int echoPin = D5;

// IR senzor
const int irPin = D1;

// GPS pinovi (GY-NEO6MV2)
// GPS TX -> D7 (ESP RX)
// GPS RX -> D8 (ESP TX)
const int gpsRxPin = D8; // ESP TX -> GPS RX
const int gpsTxPin = D7; // ESP RX <- GPS TX

SoftwareSerial gpsSerial(gpsTxPin, gpsRxPin); // RX, TX
TinyGPSPlus gps;

long duration;
float distanceCm;

// ---- slanje telemetrije na API ----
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

  Serial.print("JSON: ");
  Serial.println(json);

  int httpCode = http.POST(json);
  Serial.print("HTTP POST -> code: ");
  Serial.println(httpCode);

  http.end();
}

void setup() {
  Serial.begin(9600);

  // WiFi konekcija
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
    attempts++;
    if (attempts % 10 == 0) {
      Serial.print(" status=");
      Serial.println(WiFi.status());
    }
  }

  Serial.println();
  Serial.print("Connected. IP: ");
  Serial.println(WiFi.localIP());

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(irPin, INPUT_PULLUP);   // IR senzor (active LOW kod tebe)

  gpsSerial.begin(9600); // standardni baud za NEO-6M

  Serial.println("SmartBin - Ultrasonic + GPS + HTTP + IR test");
}

void loop() {
  // --- Ultrazvuk mjerenje ---
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH);
  distanceCm = duration * 0.034 / 2.0;

  // --- IR čitanje ---
  int ir = digitalRead(irPin);
  if (ir == 0) {
    Serial.print("RUKA!  ");
  } else {
    Serial.print("nije ruka!  ");
  }

  Serial.print("Distance: ");
  Serial.print(distanceCm);
  Serial.print(" cm  ");
  Serial.print("IR: ");
  Serial.print(ir);
  Serial.print("  ");

  // --- GPS čitanje ---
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

  delay(2000); // šalji svakih 2 sekundi
}

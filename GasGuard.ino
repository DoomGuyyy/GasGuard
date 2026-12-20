/*
  GasGuard - IoT gas leakage detector
  Board : ESP32
  Sensor: MQ-2 (analog output)
  Cloud : Blynk (V0 = gas value, V1 = status text, event "gas_leak")

  BEFORE UPLOADING: replace the placeholder text below (Blynk details and
  Wi-Fi name/password) with your own. Do not upload your real values to GitHub.
*/

// ====== ENTER YOUR BLYNK DETAILS HERE ======
#define BLYNK_TEMPLATE_ID   "ENTER_YOUR_BLYNK_TEMPLATE_ID_HERE"
#define BLYNK_TEMPLATE_NAME "ENTER_YOUR_BLYNK_TEMPLATE_NAME_HERE"
#define BLYNK_AUTH_TOKEN    "ENTER_YOUR_BLYNK_AUTH_TOKEN_HERE"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// ====== ENTER YOUR WI-FI DETAILS HERE (2.4 GHz only) ======
char ssid[] = "ENTER_YOUR_WIFI_USERNAME_HERE";
char pass[] = "ENTER_YOUR_WIFI_PASSWORD_HERE";

// ESP32 pins
const int MQ2_PIN = 34;
const int GREEN_LED = 25;
const int RED_LED = 26;
const int BUZZER_PIN = 27;

// Active-low buzzer
const bool BUZZER_ACTIVE_LOW = true;

// Gas thresholds (raw 12-bit ADC values, 0-4095)
const int GAS_THRESHOLD_ON = 1800;
const int GAS_THRESHOLD_OFF = 1500;

const unsigned long WARMUP_MS = 30000;
const unsigned long NOTIFY_COOLDOWN_MS = 60000;

BlynkTimer timer;

bool alarmActive = false;
bool beepState = false;

unsigned long lastNotify = 0;
unsigned long lastWiFiAttempt = 0;
unsigned long lastBlynkAttempt = 0;

void buzzer(bool on) {
  digitalWrite(BUZZER_PIN, BUZZER_ACTIVE_LOW ? !on : on);
}

int readGas() {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(MQ2_PIN);
    delay(5);
  }
  return sum / 10;
}

// Scan and print nearby networks so you can confirm the hotspot is visible
void scanNetworks() {
  Serial.println("Scanning for networks...");
  int n = WiFi.scanNetworks();
  Serial.printf("Found %d networks\n", n);
  for (int i = 0; i < n; i++) {
    Serial.printf("%d: [%s] RSSI %d\n", i, WiFi.SSID(i).c_str(), WiFi.RSSI(i));
  }
  WiFi.scanDelete();
}

void checkGas() {

  if (millis() < WARMUP_MS) {
    digitalWrite(GREEN_LED, !digitalRead(GREEN_LED));
    digitalWrite(RED_LED, LOW);
    buzzer(false);

    Serial.println("Warming up MQ-2...");
    return;
  }

  int gas = readGas();

  Serial.printf("Gas value: %d\n", gas);

  // Gas detection with hysteresis
  if (!alarmActive && gas >= GAS_THRESHOLD_ON) {
    alarmActive = true;
    Serial.println("GAS ALERT!");
  }

  if (alarmActive && gas < GAS_THRESHOLD_OFF) {
    alarmActive = false;
    Serial.println("Gas level normal.");
  }

  if (alarmActive) {

    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);

    beepState = !beepState;
    buzzer(beepState);

    // Blynk notification
    if (Blynk.connected() && (lastNotify == 0 || millis() - lastNotify >= NOTIFY_COOLDOWN_MS)) {

      Blynk.logEvent("gas_leak", "DANGER! LPG gas leakage detected at home!");
      lastNotify = millis();
      Serial.println("Blynk event sent.");
    }

  } else {

    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);

    buzzer(false);
    beepState = false;
  }

  // Send readings to Blynk
  if (Blynk.connected()) {
    Blynk.virtualWrite(V0, gas);
    Blynk.virtualWrite(V1, alarmActive ? "GAS LEAK!" : "Safe");
  }
}

void setup() {

  Serial.begin(115200);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  buzzer(false);

  analogReadResolution(12);
  analogSetPinAttenuation(MQ2_PIN, ADC_11db);

  Serial.println();
  Serial.println("===== GASGUARD STARTING =====");

  // Wi-Fi setup
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(100);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);

  // Check that the hotspot is visible (2.4 GHz only!)
  scanNetworks();

  Serial.printf("Connecting to Wi-Fi: [%s]", ssid);
  WiFi.begin(ssid, pass);

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 20000) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WIFI CONNECTED!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    // 1 = SSID not found, 4 = connect failed (wrong password), 6 = disconnected
    Serial.printf("WIFI CONNECTION FAILED! Status: %d\n", WiFi.status());
  }

  // Configure and connect Blynk
  Blynk.config(BLYNK_AUTH_TOKEN);

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Connecting to Blynk...");

    if (Blynk.connect(10000)) {
      Serial.println("BLYNK CONNECTED!");
    } else {
      Serial.println("BLYNK CONNECTION FAILED!");
    }
  }

  timer.setInterval(500L, checkGas);

  Serial.println("GasGuard initialized.");
}

void loop() {

  // Wi-Fi reconnection
  if (WiFi.status() != WL_CONNECTED) {

    if (millis() - lastWiFiAttempt >= 10000) {
      lastWiFiAttempt = millis();

      Serial.printf("Reconnecting Wi-Fi... status: %d\n", WiFi.status());
      WiFi.reconnect();
    }

  } else {

    // Blynk reconnection
    if (!Blynk.connected()) {

      if (millis() - lastBlynkAttempt >= 5000) {
        lastBlynkAttempt = millis();

        Serial.println("Reconnecting Blynk...");
        Blynk.connect(3000);
      }

    } else {
      Blynk.run();
    }
  }

  timer.run();
}

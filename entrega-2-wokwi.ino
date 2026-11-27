#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <ESP32Servo.h>

/*
  Alimentador automatico para mascotas
  Entrega 2 - ESP32 + Wokwi

  La interfaz web permite:
  - Configurar dos horarios y sus dosis.
  - Solicitar una alimentacion manual.
  - Consultar el nivel del deposito y el estado del sistema.

  En Wokwi se utiliza Wokwi-GUEST. Para una placa fisica se deben cambiar
  WIFI_SSID y WIFI_PASSWORD por la red local del hogar.
*/

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const uint8_t WIFI_CHANNEL = 6;

constexpr uint8_t TRIG_PIN = 5;
constexpr uint8_t ECHO_PIN = 18;
constexpr uint8_t SERVO_PIN = 19;
constexpr uint8_t POT_PIN = 34;
constexpr uint8_t BUTTON_PIN = 27;
constexpr uint8_t BUZZER_PIN = 25;
constexpr uint8_t GREEN_LED_PIN = 26;
constexpr uint8_t RED_LED_PIN = 33;
constexpr uint8_t SDA_PIN = 21;
constexpr uint8_t SCL_PIN = 22;

constexpr float LOW_FOOD_DISTANCE_CM = 30.0f;
constexpr unsigned long SENSOR_INTERVAL_MS = 2000;
constexpr unsigned long DISPLAY_INTERVAL_MS = 1000;
constexpr unsigned long WIFI_RETRY_INTERVAL_MS = 15000;
constexpr unsigned long MIN_FEED_INTERVAL_MS = 30000;
constexpr float SIMULATED_DISTANCE_PER_FEED_CM = 4.0f;

struct Schedule {
  uint8_t hour;
  uint8_t minute;
  uint16_t doseGrams;
};

Schedule scheduleOne{8, 0, 50};
Schedule scheduleTwo{20, 0, 50};

WebServer server(80);
Preferences preferences;
LiquidCrystal_I2C lcd(0x27, 16, 2);
RTC_DS1307 rtc;
Servo dispenserServo;

bool rtcAvailable = false;
bool wifiWasConnected = false;
bool webServerStarted = false;
bool foodLow = false;
bool dispensing = false;
float lastDistanceCm = 12.0f;
float simulatedConsumedCm = 0.0f;
unsigned long lastSensorRead = 0;
unsigned long lastDisplayUpdate = 0;
unsigned long lastWifiAttempt = 0;
unsigned long lastFeedMillis = 0;
uint32_t lastAutomaticMinute = 0;

String twoDigits(uint8_t value) {
  return value < 10 ? String("0") + value : String(value);
}

String formatTime(const DateTime& time) {
  return twoDigits(time.hour()) + ":" + twoDigits(time.minute());
}

DateTime currentTime() {
  if (rtcAvailable) {
    return rtc.now();
  }
  return DateTime(F(__DATE__), F(__TIME__));
}

void printLcdLine(uint8_t row, const String& value) {
  lcd.setCursor(0, row);
  String padded = value;
  while (padded.length() < 16) {
    padded += " ";
  }
  lcd.print(padded.substring(0, 16));
}

float measureDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) {
    return 999.0f;
  }
  return duration / 58.0f;
}

int localDoseFromPotentiometer() {
  const int rawValue = analogRead(POT_PIN);
  return map(rawValue, 0, 4095, 10, 120);
}

int levelPercentage() {
  if (lastDistanceCm >= LOW_FOOD_DISTANCE_CM) {
    return 0;
  }
  const float percentage = 100.0f *
                          (LOW_FOOD_DISTANCE_CM - lastDistanceCm) /
                          (LOW_FOOD_DISTANCE_CM - 5.0f);
  return constrain(static_cast<int>(percentage), 0, 100);
}

void updateFoodLevel() {
  const float measuredDistanceCm = measureDistanceCm();

  /*
    En una implementación física el alimento realmente baja y el HC-SR04
    detecta una distancia mayor. En Wokwi el servo no retira alimento real,
    por lo que se agrega una reducción virtual después de cada dosificación.
    Al mover el HC-SR04 a una distancia de depósito bajo, se reinicia esta
    compensación para facilitar las pruebas.
  */
  if (measuredDistanceCm >= LOW_FOOD_DISTANCE_CM) {
    simulatedConsumedCm = 0.0f;
    lastDistanceCm = measuredDistanceCm;
  } else {
    lastDistanceCm = measuredDistanceCm + simulatedConsumedCm;
  }
  foodLow = lastDistanceCm >= LOW_FOOD_DISTANCE_CM;

  digitalWrite(GREEN_LED_PIN, foodLow ? LOW : HIGH);
  digitalWrite(RED_LED_PIN, foodLow ? HIGH : LOW);
}

void soundWarning() {
  for (uint8_t i = 0; i < 2; i++) {
    tone(BUZZER_PIN, 1500, 180);
    delay(230);
  }
}

bool canFeed() {
  if (foodLow) {
    return false;
  }
  if (lastFeedMillis != 0 &&
      millis() - lastFeedMillis < MIN_FEED_INTERVAL_MS) {
    return false;
  }
  return true;
}

unsigned long doseDurationMs(uint16_t doseGrams) {
  return map(doseGrams, 10, 120, 350, 1300);
}

bool dispenseFood(uint16_t doseGrams, const String& source) {
  updateFoodLevel();

  if (!canFeed()) {
    Serial.printf("Alimentacion rechazada (%s): deposito bajo o espera activa\n",
                  source.c_str());
    soundWarning();
    return false;
  }

  dispensing = true;
  printLcdLine(0, "Sirviendo...");
  printLcdLine(1, String(doseGrams) + " g " + source);
  Serial.printf("Alimentacion %s: %u g\n", source.c_str(), doseGrams);

  dispenserServo.write(110);
  delay(doseDurationMs(doseGrams));
  dispenserServo.write(0);

  simulatedConsumedCm += SIMULATED_DISTANCE_PER_FEED_CM;
  lastFeedMillis = millis();
  dispensing = false;
  updateFoodLevel();
  return true;
}

void saveConfiguration() {
  preferences.putUChar("h1", scheduleOne.hour);
  preferences.putUChar("m1", scheduleOne.minute);
  preferences.putUShort("d1", scheduleOne.doseGrams);
  preferences.putUChar("h2", scheduleTwo.hour);
  preferences.putUChar("m2", scheduleTwo.minute);
  preferences.putUShort("d2", scheduleTwo.doseGrams);
}

void loadConfiguration() {
  preferences.begin("feeder", false);
  scheduleOne.hour = preferences.getUChar("h1", 8);
  scheduleOne.minute = preferences.getUChar("m1", 0);
  scheduleOne.doseGrams = preferences.getUShort("d1", 50);
  scheduleTwo.hour = preferences.getUChar("h2", 20);
  scheduleTwo.minute = preferences.getUChar("m2", 0);
  scheduleTwo.doseGrams = preferences.getUShort("d2", 50);
}

int boundedArgument(const char* name, int fallback, int minimum, int maximum) {
  if (!server.hasArg(name)) {
    return fallback;
  }
  return constrain(server.arg(name).toInt(), minimum, maximum);
}

String statusJson() {
  const DateTime now = currentTime();
  String json = "{";
  json += "\"time\":\"" + formatTime(now) + "\",";
  json += "\"distanceCm\":" + String(lastDistanceCm, 1) + ",";
  json += "\"levelPercent\":" + String(levelPercentage()) + ",";
  json += "\"foodLow\":" + String(foodLow ? "true" : "false") + ",";
  json += "\"localDoseGrams\":" + String(localDoseFromPotentiometer()) + ",";
  json += "\"scheduleOne\":\"" + twoDigits(scheduleOne.hour) + ":" +
          twoDigits(scheduleOne.minute) + "\",";
  json += "\"scheduleOneDose\":" + String(scheduleOne.doseGrams) + ",";
  json += "\"scheduleTwo\":\"" + twoDigits(scheduleTwo.hour) + ":" +
          twoDigits(scheduleTwo.minute) + "\",";
  json += "\"scheduleTwoDose\":" + String(scheduleTwo.doseGrams) + ",";
  json += "\"wifi\":\"" +
          String(WiFi.status() == WL_CONNECTED ? "conectado" : "desconectado") +
          "\"";
  json += "}";
  return json;
}

String webPage() {
  String page = R"HTML(
<!doctype html>
<html lang="es">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Alimentador ESP32</title>
  <style>
    body { font-family: Arial, sans-serif; max-width: 680px; margin: 24px auto;
           padding: 0 16px; background: #f4f6f8; color: #20252b; }
    h1 { color: #164e63; }
    section { background: white; padding: 16px; margin: 14px 0;
              border-radius: 10px; box-shadow: 0 1px 5px #ccd3d8; }
    label { display: block; margin: 10px 0; }
    input { padding: 8px; width: 90px; margin-left: 8px; }
    button { padding: 10px 14px; border: 0; border-radius: 6px;
             background: #0e7490; color: white; cursor: pointer; }
    .alerta { color: #b91c1c; font-weight: bold; }
    .ok { color: #15803d; font-weight: bold; }
  </style>
</head>
<body>
  <h1>Alimentador automático</h1>
  <section>
    <h2>Estado</h2>
    <div id="status">Cargando...</div>
    <p><a href="/api/state">Ver estado en formato JSON</a></p>
  </section>
  <section>
    <h2>Horarios y dosis automáticas</h2>
    <form action="/save" method="get">
      <label>Horario 1:
        <input type="number" name="h1" min="0" max="23" value="__H1__"> :
        <input type="number" name="m1" min="0" max="59" value="__M1__">
        <input type="number" name="d1" min="10" max="120" value="__D1__"> g
      </label>
      <label>Horario 2:
        <input type="number" name="h2" min="0" max="23" value="__H2__"> :
        <input type="number" name="m2" min="0" max="59" value="__M2__">
        <input type="number" name="d2" min="10" max="120" value="__D2__"> g
      </label>
      <button type="submit">Guardar configuración</button>
    </form>
  </section>
  <section>
    <h2>Control manual</h2>
    <p>La dosis manual se obtiene del potenciómetro conectado al ESP32.</p>
    <form action="/feed" method="get">
      <button type="submit">Alimentar ahora</button>
    </form>
  </section>
  <script>
    async function refresh() {
      const response = await fetch('/api/state');
      const state = await response.json();
      const levelClass = state.foodLow ? 'alerta' : 'ok';
      document.getElementById('status').innerHTML =
        '<p>Hora: <b>' + state.time + '</b></p>' +
        '<p>Nivel: <span class="' + levelClass + '">' +
        (state.foodLow ? 'BAJO' : state.levelPercent + '%') + '</span></p>' +
        '<p>Dosis local: ' + state.localDoseGrams + ' g</p>' +
        '<p>Wi-Fi: ' + state.wifi + '</p>';
    }
    refresh();
    setInterval(refresh, 3000);
  </script>
</body>
</html>
)HTML";

  page.replace("__H1__", String(scheduleOne.hour));
  page.replace("__M1__", String(scheduleOne.minute));
  page.replace("__D1__", String(scheduleOne.doseGrams));
  page.replace("__H2__", String(scheduleTwo.hour));
  page.replace("__M2__", String(scheduleTwo.minute));
  page.replace("__D2__", String(scheduleTwo.doseGrams));
  return page;
}

void handleRoot() {
  server.send(200, "text/html; charset=utf-8", webPage());
}

void handleSave() {
  scheduleOne.hour = boundedArgument("h1", scheduleOne.hour, 0, 23);
  scheduleOne.minute = boundedArgument("m1", scheduleOne.minute, 0, 59);
  scheduleOne.doseGrams = boundedArgument("d1", scheduleOne.doseGrams, 10, 120);
  scheduleTwo.hour = boundedArgument("h2", scheduleTwo.hour, 0, 23);
  scheduleTwo.minute = boundedArgument("m2", scheduleTwo.minute, 0, 59);
  scheduleTwo.doseGrams = boundedArgument("d2", scheduleTwo.doseGrams, 10, 120);
  saveConfiguration();

  Serial.println("Configuracion actualizada desde el telefono");
  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "Configuracion guardada");
}

void handleFeed() {
  const int dose = scheduleOne.doseGrams;
  const bool accepted = dispenseFood(dose, "telefono");
  server.send(
      accepted ? 200 : 409,
      "text/plain; charset=utf-8",
      accepted ? "Alimentacion iniciada" : "Alimentacion rechazada");
}

void handleState() {
  server.send(200, "application/json; charset=utf-8", statusJson());
}

void handleNotFound() {
  server.send(404, "text/plain; charset=utf-8", "Ruta no encontrada");
}

void configureWebServer() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_GET, handleSave);
  server.on("/feed", HTTP_GET, handleFeed);
  server.on("/api/state", HTTP_GET, handleState);
  server.onNotFound(handleNotFound);
}

void startWebServerIfReady() {
  if (!webServerStarted && WiFi.status() == WL_CONNECTED) {
    server.begin();
    webServerStarted = true;
    Serial.println("Servidor web iniciado");
  }
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!wifiWasConnected) {
      Serial.print("Wi-Fi conectado. IP: ");
      Serial.println(WiFi.localIP());
      wifiWasConnected = true;
    }
    return;
  }

  wifiWasConnected = false;
  if (lastWifiAttempt != 0 &&
      millis() - lastWifiAttempt < WIFI_RETRY_INTERVAL_MS) {
    return;
  }

  lastWifiAttempt = millis();
  Serial.println("Intentando conectar al Wi-Fi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);
}

void setupClock() {
  rtcAvailable = rtc.begin();

  if (!rtcAvailable) {
    Serial.println("RTC no encontrado; se usa la hora de compilacion.");
    return;
  }

  if (!rtc.isrunning()) {
    Serial.println("RTC detenido; se ajusta con la hora de compilacion.");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
}

void updateDisplay() {
  if (dispensing) {
    return;
  }

  const DateTime now = currentTime();
  const String connection = WiFi.status() == WL_CONNECTED ? "WiFi OK" : "Sin WiFi";
  printLcdLine(0, connection + " " + formatTime(now));
  printLcdLine(1, foodLow ? "RECARGAR!" :
                       "N:" + String(levelPercentage()) + "% P:" +
                       String(localDoseFromPotentiometer()) + "g");
}

void checkAutomaticSchedules() {
  const DateTime now = currentTime();
  const uint32_t minuteKey = now.unixtime() / 60;

  if (now.hour() == scheduleOne.hour &&
      now.minute() == scheduleOne.minute &&
      lastAutomaticMinute != minuteKey * 10 + 1) {
    lastAutomaticMinute = minuteKey * 10 + 1;
    dispenseFood(scheduleOne.doseGrams, "automatico");
  }

  if (now.hour() == scheduleTwo.hour &&
      now.minute() == scheduleTwo.minute &&
      lastAutomaticMinute != minuteKey * 10 + 2) {
    lastAutomaticMinute = minuteKey * 10 + 2;
    dispenseFood(scheduleTwo.doseGrams, "automatico");
  }
}

void checkManualButton() {
  static bool lastReading = HIGH;
  static bool stableState = HIGH;
  static unsigned long lastDebounceAt = 0;
  const bool reading = digitalRead(BUTTON_PIN);

  if (reading != lastReading) {
    lastDebounceAt = millis();
  }

  if (millis() - lastDebounceAt > 30 && reading != stableState) {
    stableState = reading;
    if (stableState == LOW) {
      Serial.println("Boton manual presionado");
      dispenseFood(localDoseFromPotentiometer(), "manual");
    }
  }
  lastReading = reading;
}

void setup() {
  Serial.begin(115200);
  Serial.println("[BOOT] Serial iniciado");

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);

  analogReadResolution(12);
  dispenserServo.attach(SERVO_PIN, 500, 2400);
  dispenserServo.write(0);

  Wire.begin(SDA_PIN, SCL_PIN);
  Serial.println("[SETUP] I2C iniciado");

  lcd.init();
  lcd.backlight();
  printLcdLine(0, "Iniciando...");
  printLcdLine(1, "Alimentador");
  Serial.println("[SETUP] LCD iniciado");

  loadConfiguration();
  Serial.println("[SETUP] Configuracion cargada");
  setupClock();
  Serial.println("[SETUP] RTC inicializado");
  configureWebServer();
  Serial.println("[SETUP] Servidor web configurado");
  connectWiFi();
  Serial.println("[SETUP] Wi-Fi solicitado");
  updateFoodLevel();
  Serial.println("[SETUP] Nivel medido");

  Serial.println("Sistema listo.");
  Serial.println("La dosis manual se controla con el potenciometro.");
}

void loop() {
  connectWiFi();
  startWebServerIfReady();
  if (webServerStarted) {
    server.handleClient();
  }
  checkManualButton();
  checkAutomaticSchedules();

  if (millis() - lastSensorRead >= SENSOR_INTERVAL_MS) {
    lastSensorRead = millis();
    updateFoodLevel();
  }

  if (millis() - lastDisplayUpdate >= DISPLAY_INTERVAL_MS) {
    lastDisplayUpdate = millis();
    updateDisplay();
  }
}

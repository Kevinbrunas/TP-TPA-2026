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
  WIFI_RED y WIFI_CONTRASENA por la red local del hogar.
*/

// Credenciales y canal usados para conectar el ESP32 a la red Wi-Fi.
const char* WIFI_RED = "Wokwi-GUEST";
const char* WIFI_CONTRASENA = "";
const int WIFI_CANAL = 6;

// Pines utilizados por los sensores, actuadores y periféricos.
const int PIN_TRIG = 5;
const int PIN_ECHO = 18;
const int PIN_SERVO = 19;
const int PIN_POTENCIOMETRO = 34;
const int PIN_BOTON = 27;
const int PIN_ZUMBADOR = 25;
const int PIN_LED_VERDE = 26;
const int PIN_LED_ROJO = 33;
const int PIN_SDA = 21;
const int PIN_SCL = 22;

constexpr float DISTANCIA_BAJO_ALIMENTO_CM = 30.0f;
constexpr unsigned long INTERVALO_SENSOR_MS = 2000;
constexpr unsigned long INTERVALO_PANTALLA_MS = 1000;
constexpr unsigned long INTERVALO_REINTENTO_WIFI_MS = 15000;
constexpr unsigned long INTERVALO_MINIMO_ALIMENTACION_MS = 30000;
constexpr float DISTANCIA_SIMULADA_POR_ALIMENTACION_CM = 4.0f;

// Datos editables de cada horario automatico.
struct Horario {
  int hora;
  int minuto;
  int dosisGramos;
};

Horario horarioUno{8, 0, 50};
Horario horarioDos{20, 0, 50};

WebServer servidor(80);
Preferences preferencias;
LiquidCrystal_I2C pantallaLCD(0x27, 16, 2);
RTC_DS1307 relojRTC;
Servo servoDispensador;

bool rtcDisponible = false;
bool wifiEstabaConectado = false;
bool servidorWebIniciado = false;
bool alimentoBajo = false;
bool dispensando = false;
float ultimaDistanciaCm = 12.0f;
float consumoSimuladoCm = 0.0f; //alimento que se sirve cuando se dosifica.
unsigned long ultimaLecturaSensor = 0;
unsigned long ultimaActualizacionPantalla = 0;
unsigned long ultimoIntentoWifi = 0;
unsigned long ultimaAlimentacionMs = 0;
uint32_t ultimoMinutoAutomatico = 0;

String dosDigitos(int valor) {
  // Agrega un cero inicial para que horas y minutos tengan dos digitos.
  return valor < 10 ? String("0") + valor : String(valor);
}

String formatearHora(const DateTime& hora) {
  // Construye la hora en formato HH:MM.
  return dosDigitos(hora.hour()) + ":" + dosDigitos(hora.minute());
}

DateTime horaActual() {
  if (rtcDisponible) {
    return relojRTC.now();
  }
  return DateTime(F(__DATE__), F(__TIME__));
}

void imprimirLineaLCD(int fila, const String& valor) {
  pantallaLCD.setCursor(0, fila);
  String textoCompleto = valor;
  // Completa la linea con espacios para borrar cualquier texto anterior.
  while (textoCompleto.length() < 16) {
    textoCompleto += " ";
  }
  pantallaLCD.print(textoCompleto.substring(0, 16));
}

float medirDistanciaCm() {
  // Genera un pulso de disparo de 10 microsegundos para el sensor HC-SR04.
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // Convierte la duracion del pulso recibido a centimetros.
  unsigned long duracion = pulseIn(PIN_ECHO, HIGH, 30000);
  if (duracion == 0) {
    return 999.0f;
  }
  return duracion / 58.0f;
}

int dosisLocalPotenciometro() {
  const int valorCrudo = analogRead(PIN_POTENCIOMETRO);
  // El ADC de 12 bits se transforma en una dosis entre 10 y 120 gramos.
  return map(valorCrudo, 0, 4095, 10, 120);
}

int porcentajeNivel() {
  if (ultimaDistanciaCm >= DISTANCIA_BAJO_ALIMENTO_CM) {
    return 0;
    //El deposito esta bajo y no se puede dosificar.
    //En la pantalla muestra "RECARGAR!" y el LED rojo se enciende.
  }
  const float porcentaje = 100.0f *
                          (DISTANCIA_BAJO_ALIMENTO_CM - ultimaDistanciaCm) /
                          (DISTANCIA_BAJO_ALIMENTO_CM - 5.0f);
  return constrain(static_cast<int>(porcentaje), 0, 100);
}

void sonarAdvertencia();

void actualizarNivelAlimento() {
  const float distanciaMedidaCm = medirDistanciaCm();
  const bool estabaBajo = alimentoBajo;

  /*
    En una implementación física el alimento realmente baja y el HC-SR04
    detecta una distancia mayor. En Wokwi el servo no retira alimento real,
    por lo que se agrega una reducción virtual después de cada dosificación.
    Al mover el HC-SR04 a una distancia de depósito bajo, se reinicia esta
    compensación para facilitar las pruebas.
  */
  if (distanciaMedidaCm >= DISTANCIA_BAJO_ALIMENTO_CM) {
    consumoSimuladoCm = 0.0f;
    ultimaDistanciaCm = distanciaMedidaCm;
  } else {
    //Si no está bajo el umbral, se simula el consumo de alimento después de cada dosificación.
    ultimaDistanciaCm = distanciaMedidaCm + consumoSimuladoCm;
  }
  alimentoBajo = ultimaDistanciaCm >= DISTANCIA_BAJO_ALIMENTO_CM;

  digitalWrite(PIN_LED_VERDE, alimentoBajo ? LOW : HIGH);
  digitalWrite(PIN_LED_ROJO, alimentoBajo ? HIGH : LOW);

  if (alimentoBajo && !estabaBajo) {
    sonarAdvertencia();
  }
}

void sonarAdvertencia() {
    tone(PIN_ZUMBADOR, 1500, 180);
    delay(230);
}

bool puedeAlimentar() {
  if (alimentoBajo) {
    // No permite dosificar si el deposito fue marcado como bajo.
    return false;
  }
  if (ultimaAlimentacionMs != 0 &&
      millis() - ultimaAlimentacionMs < INTERVALO_MINIMO_ALIMENTACION_MS) {
    // Impide dosificaciones demasiado seguidas.
    return false;
  }
  return true;
}

unsigned long duracionDosisMs(int dosisGramos) {
  // Las dosis mayores mantienen girando el servo durante mas tiempo.
  return map(dosisGramos, 10, 120, 350, 1300);
}

bool dispensarAlimento(int dosisGramos, const String& fuente) {
  actualizarNivelAlimento();

  if (!puedeAlimentar()) {
    Serial.printf("Alimentacion rechazada (%s): deposito bajo o espera activa\n",
                  fuente.c_str());
    sonarAdvertencia();
    return false;
  }

  dispensando = true;
  imprimirLineaLCD(0, "Sirviendo...");
  imprimirLineaLCD(1, String(dosisGramos) + " g " + fuente);
  Serial.printf("Alimentacion %s: %u g\n", fuente.c_str(), dosisGramos);

  servoDispensador.write(110);
  delay(duracionDosisMs(dosisGramos));
  servoDispensador.write(0);

  // Actualiza la simulacion de consumo usada por el sensor en Wokwi.
  consumoSimuladoCm += DISTANCIA_SIMULADA_POR_ALIMENTACION_CM;
  ultimaAlimentacionMs = millis();
  dispensando = false;
  actualizarNivelAlimento();
  return true;
}

void guardarConfiguracion() {
  // Persiste los valores en NVS con las mismas claves que lee cargarConfiguracion().
  // Horario 1: "h1" guarda la hora, "m1" los minutos y "d1" la dosis en gramos.
  preferencias.putUChar("h1", horarioUno.hora);
  preferencias.putUChar("m1", horarioUno.minuto);
  preferencias.putUShort("d1", horarioUno.dosisGramos);
  // Horario 2: "h2" guarda la hora, "m2" los minutos y "d2" la dosis en gramos.
  preferencias.putUChar("h2", horarioDos.hora);
  preferencias.putUChar("m2", horarioDos.minuto);
  preferencias.putUShort("d2", horarioDos.dosisGramos);
}

void cargarConfiguracion() {
  // Abre el espacio de preferencias y usa valores predeterminados si no existen.
  preferencias.begin("feeder", false);
  horarioUno.hora = preferencias.getUChar("h1", 8);
  horarioUno.minuto = preferencias.getUChar("m1", 0);
  horarioUno.dosisGramos = preferencias.getUShort("d1", 50);
  horarioDos.hora = preferencias.getUChar("h2", 20);
  horarioDos.minuto = preferencias.getUChar("m2", 0);
  horarioDos.dosisGramos = preferencias.getUShort("d2", 50);
}

int argumentoAcotado(const char* nombre, int valorPredeterminado, int minimo, int maximo) {
  if (!servidor.hasArg(nombre)) {
    return valorPredeterminado;
  }
  // Convierte el parametro recibido y limita su valor al rango permitido.
  return constrain(servidor.arg(nombre).toInt(), minimo, maximo);
}

String estadoJson() {
  const DateTime hora = horaActual();
  String json = "{";
  json += "\"time\":\"" + formatearHora(hora) + "\",";
  json += "\"distanceCm\":" + String(ultimaDistanciaCm, 1) + ",";
  json += "\"levelPercent\":" + String(porcentajeNivel()) + ",";
  json += "\"foodLow\":" + String(alimentoBajo ? "true" : "false") + ",";
  json += "\"localDoseGrams\":" + String(dosisLocalPotenciometro()) + ",";
  json += "\"scheduleOne\":\"" + dosDigitos(horarioUno.hora) + ":" +
          dosDigitos(horarioUno.minuto) + "\",";
  json += "\"scheduleOneDose\":" + String(horarioUno.dosisGramos) + ",";
  json += "\"scheduleTwo\":\"" + dosDigitos(horarioDos.hora) + ":" +
          dosDigitos(horarioDos.minuto) + "\",";
  json += "\"scheduleTwoDose\":" + String(horarioDos.dosisGramos) + ",";
  json += "\"wifi\":\"" +
          String(WiFi.status() == WL_CONNECTED ? "conectado" : "desconectado") +
          "\"";
  json += "}";
  return json;
}

String paginaWeb() {
  String pagina = R"HTML(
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
    async function actualizarEstado() {
      const respuesta = await fetch('/api/state');
      const estado = await respuesta.json();
      const claseNivel = estado.foodLow ? 'alerta' : 'ok';
      document.getElementById('status').innerHTML =
        '<p>Hora: <b>' + estado.time + '</b></p>' +
        '<p>Nivel: <span class="' + claseNivel + '">' +
        (estado.foodLow ? 'BAJO' : estado.levelPercent + '%') + '</span></p>' +
        '<p>Dosis local: ' + estado.localDoseGrams + ' g</p>' +
        '<p>Wi-Fi: ' + estado.wifi + '</p>';
    }
    async function sincronizarReloj() {
      const ahora = new Date();
      const parametros = new URLSearchParams({
        y: ahora.getFullYear(),
        mo: ahora.getMonth() + 1,
        d: ahora.getDate(),
        h: ahora.getHours(),
        mi: ahora.getMinutes(),
        s: ahora.getSeconds()
      });
      try {
        await fetch('/set-clock?' + parametros.toString());
      } catch (error) {
        console.log('No se pudo sincronizar el RTC');
      }
    }
    sincronizarReloj().then(actualizarEstado);
    setInterval(actualizarEstado, 3000);
  </script>
</body>
</html>
)HTML";

  pagina.replace("__H1__", String(horarioUno.hora));
  pagina.replace("__M1__", String(horarioUno.minuto));
  pagina.replace("__D1__", String(horarioUno.dosisGramos));
  pagina.replace("__H2__", String(horarioDos.hora));
  pagina.replace("__M2__", String(horarioDos.minuto));
  pagina.replace("__D2__", String(horarioDos.dosisGramos));
  return pagina;
}

void manejarRaiz() {
  servidor.send(200, "text/html; charset=utf-8", paginaWeb());
}

void manejarGuardar() {
  // Actualiza y valida los parametros recibidos desde la pagina web.
  horarioUno.hora = argumentoAcotado("h1", horarioUno.hora, 0, 23);
  horarioUno.minuto = argumentoAcotado("m1", horarioUno.minuto, 0, 59);
  horarioUno.dosisGramos = argumentoAcotado("d1", horarioUno.dosisGramos, 10, 120);
  horarioDos.hora = argumentoAcotado("h2", horarioDos.hora, 0, 23);
  horarioDos.minuto = argumentoAcotado("m2", horarioDos.minuto, 0, 59);
  horarioDos.dosisGramos = argumentoAcotado("d2", horarioDos.dosisGramos, 10, 120);
  guardarConfiguracion();

  Serial.println("Configuracion actualizada desde el telefono");
  servidor.sendHeader("Location", "/");
  servidor.send(303, "text/plain", "Configuracion guardada");
}

void manejarAlimentar() {
  // Usa la dosis del primer horario como dosis predeterminada para alimentar desde la web.
  const int dosis = horarioUno.dosisGramos;
  const bool aceptado = dispensarAlimento(dosis, "telefono");
  servidor.send(
      aceptado ? 200 : 409,
      "text/plain; charset=utf-8",
      aceptado ? "Alimentacion iniciada" : "Alimentacion rechazada");
}

void manejarEstado() {
  servidor.send(200, "application/json; charset=utf-8", estadoJson());
}

void manejarAjustarReloj() {
  if (!rtcDisponible ||
      !servidor.hasArg("y") ||
      !servidor.hasArg("mo") ||
      !servidor.hasArg("d") ||
      !servidor.hasArg("h") ||
      !servidor.hasArg("mi") ||
      !servidor.hasArg("s")) {
    servidor.send(400, "text/plain; charset=utf-8",
                  "No se pudo ajustar el RTC");
    return;
  }

  const int anio = constrain(servidor.arg("y").toInt(), 2020, 2099);
  const int mes = constrain(servidor.arg("mo").toInt(), 1, 12);
  const int dia = constrain(servidor.arg("d").toInt(), 1, 31);
  const int hora = constrain(servidor.arg("h").toInt(), 0, 23);
  const int minuto = constrain(servidor.arg("mi").toInt(), 0, 59);
  const int segundo = constrain(servidor.arg("s").toInt(), 0, 59);

  relojRTC.adjust(DateTime(anio, mes, dia, hora, minuto, segundo));
  servidor.send(204, "text/plain; charset=utf-8", "");
}

void manejarNoEncontrado() {
  servidor.send(404, "text/plain; charset=utf-8", "Ruta no encontrada");
}

void configurarServidorWeb() {
  // Registra las rutas disponibles y la respuesta para rutas desconocidas.
  servidor.on("/", HTTP_GET, manejarRaiz);
  servidor.on("/save", HTTP_GET, manejarGuardar);
  servidor.on("/feed", HTTP_GET, manejarAlimentar);
  servidor.on("/api/state", HTTP_GET, manejarEstado);
  servidor.on("/set-clock", HTTP_GET, manejarAjustarReloj);
  servidor.onNotFound(manejarNoEncontrado);
}

void iniciarServidorWebSiListo() {
  if (!servidorWebIniciado && WiFi.status() == WL_CONNECTED) {
    servidor.begin();
    servidorWebIniciado = true;
    Serial.println("Servidor web iniciado");
  }
}

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!wifiEstabaConectado) {
      Serial.print("Wi-Fi conectado. IP: ");
      Serial.println(WiFi.localIP());
      wifiEstabaConectado = true;
    }
    return;
  }

  wifiEstabaConectado = false;
  if (ultimoIntentoWifi != 0 &&
      millis() - ultimoIntentoWifi < INTERVALO_REINTENTO_WIFI_MS) {
    return;
  }

  ultimoIntentoWifi = millis();
  Serial.println("Intentando conectar al Wi-Fi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_RED, WIFI_CONTRASENA, WIFI_CANAL);
}

void configurarReloj() {
  // Comprueba si el modulo RTC esta disponible.
  rtcDisponible = relojRTC.begin();

  if (!rtcDisponible) {
    Serial.println("RTC no encontrado; se usa la hora de compilacion.");
    return;
  }

  if (!relojRTC.isrunning()) {
    Serial.println("RTC detenido; se ajusta con la hora de compilacion.");
    relojRTC.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
}

void actualizarPantalla() {
  if (dispensando) {
    return;
  }

  const DateTime ahora = horaActual();
  const String conexion = WiFi.status() == WL_CONNECTED ? "WiFi OK" : "Sin WiFi";
  imprimirLineaLCD(0, conexion + " " + formatearHora(ahora));
  imprimirLineaLCD(1, alimentoBajo ? "RECARGAR!" :
                       "N:" + String(porcentajeNivel()) + "% P:" +
                       String(dosisLocalPotenciometro()) + "g");
}

void verificarHorariosAutomaticos() {
  const DateTime hora = horaActual();
  const uint32_t claveMinuto = hora.unixtime() / 60;

  // Cada condicion verifica la hora exacta y evita repetir el horario varias veces.
  if (hora.hour() == horarioUno.hora &&
      hora.minute() == horarioUno.minuto &&
      ultimoMinutoAutomatico != claveMinuto * 10 + 1) {
    ultimoMinutoAutomatico = claveMinuto * 10 + 1;
    dispensarAlimento(horarioUno.dosisGramos, "automatico");
  }

  if (hora.hour() == horarioDos.hora &&
      hora.minute() == horarioDos.minuto &&
      ultimoMinutoAutomatico != claveMinuto * 10 + 2) {
    ultimoMinutoAutomatico = claveMinuto * 10 + 2;
    dispensarAlimento(horarioDos.dosisGramos, "automatico");
  }
}

void verificarBotonManual() {
  // Mantiene el estado anterior para detectar el cambio estable del boton.
  static bool ultimaLectura = HIGH;
  static bool estadoEstable = HIGH;
  static unsigned long ultimaLecturaAntirrebote = 0;
  const bool lectura = digitalRead(PIN_BOTON);

  if (lectura != ultimaLectura) {
    ultimaLecturaAntirrebote = millis();
  }

  if (millis() - ultimaLecturaAntirrebote > 30 && lectura != estadoEstable) {
    estadoEstable = lectura;
    if (estadoEstable == LOW) {
      Serial.println("Boton manual presionado");
      dispensarAlimento(dosisLocalPotenciometro(), "manual");
    }
  }
  ultimaLectura = lectura;
}

void setup() {
  Serial.begin(115200);
  Serial.println("[BOOT] Serial iniciado");

  // Configura entradas y salidas digitales.
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BOTON, INPUT_PULLUP);
  pinMode(PIN_ZUMBADOR, OUTPUT);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_LED_ROJO, OUTPUT);

  analogReadResolution(12);
  servoDispensador.attach(PIN_SERVO, 500, 2400);
  servoDispensador.write(0);

  Wire.begin(PIN_SDA, PIN_SCL);
  Serial.println("[SETUP] I2C iniciado");

  pantallaLCD.init();
  pantallaLCD.backlight();
  imprimirLineaLCD(0, "Iniciando...");
  imprimirLineaLCD(1, "Alimentador");
  Serial.println("[SETUP] LCD iniciado");

  cargarConfiguracion();
  Serial.println("[SETUP] Configuracion cargada");
  configurarReloj();
  Serial.println("[SETUP] RTC inicializado");
  configurarServidorWeb();
  Serial.println("[SETUP] Servidor web configurado");
  conectarWiFi();
  Serial.println("[SETUP] Wi-Fi solicitado");
  actualizarNivelAlimento();
  Serial.println("[SETUP] Nivel medido");

  Serial.println("Sistema listo.");
  Serial.println("La dosis manual se controla con el potenciometro.");
}

void loop() {
  // Mantiene activa la conexion y atiende las solicitudes del navegador.
  conectarWiFi();
  iniciarServidorWebSiListo();
  if (servidorWebIniciado) {
    servidor.handleClient();
  }
  verificarBotonManual();
  verificarHorariosAutomaticos();

  if (millis() - ultimaLecturaSensor >= INTERVALO_SENSOR_MS) {
    ultimaLecturaSensor = millis();
    actualizarNivelAlimento();
  }

  if (millis() - ultimaActualizacionPantalla >= INTERVALO_PANTALLA_MS) {
    ultimaActualizacionPantalla = millis();
    actualizarPantalla();
  }
}

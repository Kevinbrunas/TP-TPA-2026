# Entrega 2 — Alimentador automático para mascotas

Proyecto ESP32 para simular en Wokwi un alimentador automático con:

- Dos horarios configurables.
- Dosis independientes por horario.
- Alimentación manual mediante botón.
- Alimentación manual mediante la interfaz web.
- Medición del nivel del depósito con HC-SR04.
- Control de una compuerta mediante servomotor PWM.
- Pantalla LCD I2C.
- RTC DS1307 para conservar la hora.
- Interfaz web local mediante Wi-Fi.

Para una instalación guiada desde cero, consultar
[TUTORIAL.md](TUTORIAL.md).

El material para el video de presentación se encuentra en
[video/README.md](video/README.md), junto con el
[guion de voz](video/GUION_VIDEO.md) y el video base horizontal.

## Archivos

- `TP-TPA-2026.ino`: código principal del ESP32.
- `diagram.json`: circuito y conexiones de Wokwi.
- `libraries.txt`: bibliotecas externas utilizadas.
- `wokwi.toml`: rutas del firmware y ELF compilados para Wokwi CLI.

> La carpeta del proyecto debe llamarse `TP-TPA-2026` para que Arduino CLI
> genere `TP-TPA-2026.ino.bin`, que es el archivo indicado en `wokwi.toml`.

## Ejecución en Wokwi

1. Crear un proyecto nuevo de ESP32 en Wokwi.
2. Copiar `TP-TPA-2026.ino`, `diagram.json` y `libraries.txt`.
3. Iniciar la simulación.
4. Abrir el monitor serial a 115200 baudios.
5. El proyecto utiliza la red simulada `Wokwi-GUEST`.


La dirección IP asignada se muestra en el monitor serial. Esta entrega no
incluye implementación física: la demostración se realiza en Wokwi mediante
el gateway privado y el navegador de la computadora.

## Ejecución mediante Wokwi CLI

El proyecto compila con:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 --output-dir build .
```

Después de modificar el `.ino`, guardá y volvé a compilar el proyecto. Reiniciá
la simulación para que cargue el firmware actualizado; guardar el código no
cambia el firmware que ya está ejecutándose.

La ejecución requiere un token personal de Wokwi configurado como variable de
entorno. No se debe guardar el token en el proyecto:

```bash
export WOKWI_CLI_TOKEN="PEGAR_TOKEN_LOCALMENTE"
wokwi-cli . --timeout 10000 --expect-text "[BOOT] Serial iniciado"
```

El texto `[BOOT] Serial iniciado` se emite inmediatamente después de iniciar
el puerto serie. Si el CLI llega al timeout sin encontrarlo, el problema está
en la captura serial, el firmware seleccionado o la ejecución de Wokwi, no en
la lógica posterior del alimentador.

## Ver la interfaz web del alimentador

La ejecución de `wokwi-cli` usada para las pruebas termina apenas encuentra
`[BOOT] Serial iniciado`, por lo que no deja un servidor web corriendo. Para
acceder desde el navegador de la computadora al servidor web simulado, se debe
ejecutar la simulación desde Wokwi para VS Code con el Private Wokwi IoT
Gateway habilitado y el reenvío configurado en `wokwi.toml`. Luego se abre:

```text
http://localhost:8180
```

La simulación del CLI valida el firmware y la salida serial, pero no es la
forma principal de mantener abierta la interfaz web. La interfaz web local
requiere el gateway privado y se utiliza desde el navegador de la computadora.
El acceso directo desde un teléfono queda fuera del alcance de esta entrega.

## Pruebas principales

### Alimentación manual local

Presionar el botón azul `Alimentar`. La dosis manual se obtiene del potenciómetro.
En el monitor serial debe aparecer `Boton manual presionado`.
El botón debe conectar `1.l` a GPIO 27 y `2.r` a GND.

### Nivel del depósito

Modificar la distancia del HC-SR04 en el simulador. Una distancia mayor a 30 cm
se interpreta como depósito bajo y activa el LED rojo y el buzzer.
Cada alimentación exitosa aumenta virtualmente la distancia detectada para
representar que el alimento disminuye. Esta compensación existe solo porque
Wokwi no contiene alimento físico; al modificar manualmente el sensor a una
distancia de depósito bajo, la compensación se reinicia.

### Control desde la interfaz web

Desde el navegador:

- `/`: interfaz de configuración.
- `/save`: guarda horarios y dosis.
- `/feed`: solicita una alimentación manual.
- `/api/state`: devuelve el estado en JSON.
- `/set-clock`: sincroniza el RTC con la hora del navegador.

Al abrir la interfaz, el navegador sincroniza automáticamente el RTC con su
hora local. En Wokwi la lógica del servidor se verifica mediante el monitor
serial, el gateway privado y el navegador de la computadora.

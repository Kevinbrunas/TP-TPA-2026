# Tutorial para levantar y probar el alimentador automático

Este tutorial está pensado para una persona con pocos conocimientos técnicos.
Explica cómo descargar el proyecto privado de GitHub, abrirlo en VS Code,
ejecutar la simulación de Wokwi y acceder a la interfaz web del alimentador.

## 1. Qué se necesita

| Requisito | Para qué se utiliza |
|---|---|
| Cuenta de GitHub | Acceder al repositorio privado |
| Git | Descargar el proyecto |
| Visual Studio Code | Abrir los archivos y ejecutar Wokwi |
| Cuenta de Wokwi | Activar la licencia de la extensión |
| Extensión Wokwi para VS Code | Ejecutar la simulación con interfaz gráfica |
| Google Chrome, Firefox o Edge | Abrir la web del alimentador |

> Safari no es recomendable para el Private Wokwi IoT Gateway.

En Windows, descargar también:

- Git: <https://git-scm.com/download/win>
- Visual Studio Code: <https://code.visualstudio.com/download>
- GitHub CLI: <https://cli.github.com/>

## 2. Obtener acceso al repositorio privado

El repositorio es privado. Antes de comenzar, el propietario debe agregar a
cada integrante como colaborador desde GitHub:

1. Abrir el repositorio:
   <https://github.com/Kevinbrunas/TP-TPA-2026>
2. Entrar en **Settings**.
3. Entrar en **Collaborators** o **Collaborators and teams**.
4. Seleccionar **Add people**.
5. Escribir el usuario de GitHub del integrante.
6. El integrante debe aceptar la invitación recibida por correo o desde GitHub.

## 3. Iniciar sesión en GitHub desde la computadora

La forma recomendada es usar GitHub CLI y el inicio de sesión mediante el
navegador. De esta manera no hace falta crear ni copiar manualmente un token.

1. Instalar GitHub CLI desde <https://cli.github.com/>.
2. Abrir una terminal.
3. Ejecutar:

```bash
gh auth login
```

4. Elegir estas opciones:

```text
GitHub.com
HTTPS
Login with a web browser
```

5. Copiar el código que muestra la terminal.
6. Abrir el navegador cuando GitHub CLI lo solicite.
7. Iniciar sesión con la cuenta que tiene acceso al repositorio.
8. Autorizar GitHub CLI.

Comprobar el inicio de sesión:

```bash
gh auth status
```

Debe aparecer una cuenta con estado **Active account: true**.

## 4. Descargar el proyecto

En la terminal, ejecutar:

```bash
gh repo clone Kevinbrunas/TP-TPA-2026
cd TP-TPA-2026
code .
```

Si el comando `code .` no está disponible, abrir VS Code manualmente y
seleccionar:

```text
File → Open Folder → TP-TPA-2026
```

La carpeta debería contener:

```text
diagram.json
entrega-2-wokwi.ino
libraries.txt
README.md
TUTORIAL.md
wokwi.toml
```

## 5. Instalar Wokwi para VS Code

1. Abrir VS Code.
2. Ir a **Extensions**.
3. Buscar **Wokwi for VS Code**.
4. Instalar la extensión publicada por Wokwi.
5. Presionar `F1`.
6. Buscar **Wokwi: Request a new License**.
7. Confirmar la apertura del sitio web.
8. Iniciar sesión o crear una cuenta en Wokwi.
9. Solicitar la licencia.
10. Confirmar la activación cuando VS Code y el navegador lo soliciten.

La documentación oficial de la extensión está disponible en:

<https://docs.wokwi.com/vscode/getting-started>

## 6. Compilar el firmware localmente

El archivo `wokwi.toml` apunta al firmware compilado dentro de `build/`.
Por eso, antes de iniciar la simulación local se debe compilar el proyecto.

### Linux o macOS

Instalar Arduino CLI:

```bash
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh \
  | BINDIR="$HOME/bin" sh
```

Configurar el índice de ESP32:

```bash
arduino-cli config init
arduino-cli config add board_manager.additional_urls \
  https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32
```

Instalar las bibliotecas:

```bash
arduino-cli lib install "LiquidCrystal I2C" RTClib ESP32Servo
```

Compilar desde la carpeta del proyecto:

```bash
arduino-cli compile \
  --fqbn esp32:esp32:esp32 \
  --output-dir build .
```

### Windows

En Windows se recomienda utilizar **PowerShell**. No mezclar comandos de
PowerShell con comandos de Git Bash.

#### 6.1 Instalar Arduino CLI

1. Abrir:

<https://arduino.github.io/arduino-cli/latest/installation/>

2. Descargar el archivo `.zip` para **Windows 64-bit**.
3. Crear la carpeta:

```text
C:\Tools\arduino-cli
```

4. Extraer `arduino-cli.exe` dentro de esa carpeta.
5. Agregar `C:\Tools\arduino-cli` al `Path` del usuario:

   - Buscar en Windows: **Editar las variables de entorno del sistema**.
   - Seleccionar **Variables de entorno**.
   - En **Variables de usuario**, seleccionar `Path`.
   - Presionar **Editar → Nuevo**.
   - Agregar `C:\Tools\arduino-cli`.
   - Confirmar todas las ventanas.
6. Cerrar y volver a abrir PowerShell.
7. Verificar:

```powershell
arduino-cli version
```

Si aparece la versión, el comando está correctamente instalado.

#### 6.2 Instalar el core ESP32 y las bibliotecas

Ejecutar cada comando por separado en PowerShell:

```powershell
arduino-cli config init
```

```powershell
arduino-cli config add board_manager.additional_urls "https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json"
```

```powershell
arduino-cli core update-index
```

```powershell
arduino-cli core install esp32:esp32
```

```powershell
arduino-cli lib install "LiquidCrystal I2C" RTClib ESP32Servo
```

#### 6.3 Compilar en Windows

En VS Code, abrir la terminal con **Terminal → New Terminal** y confirmar que
la carpeta actual sea la del proyecto:

```powershell
Get-Location
```

La ruta debe terminar en:

```text
TP-TPA-2026
```

Si no es así, ubicarse en la carpeta correspondiente:

```powershell
cd "C:\RUTA\DONDE\CLONASTE\TP-TPA-2026"
```

Compilar:

```powershell
arduino-cli compile --fqbn esp32:esp32:esp32 --output-dir build .
```

El resultado correcto termina con mensajes similares a:

```text
Sketch uses ...
Global variables use ...
```

Si aparece `arduino-cli no se reconoce`, cerrar todas las terminales y abrir
una nueva después de agregar la carpeta al `Path`.

## 7. Ejecutar la simulación en VS Code

1. Confirmar que la compilación terminó sin errores.
2. Presionar `F1`.
3. Seleccionar **Wokwi: Start Simulator**.
4. Esperar a que aparezca el circuito.
5. Abrir el monitor serial desde la simulación.

La salida inicial esperada es similar a:

```text
[BOOT] Serial iniciado
[SETUP] I2C iniciado
[SETUP] LCD iniciado
[SETUP] Configuracion cargada
[SETUP] RTC inicializado
[SETUP] Servidor web configurado
Intentando conectar al Wi-Fi...
[SETUP] Wi-Fi solicitado
[SETUP] Nivel medido
Sistema listo.
Wi-Fi conectado. IP: 10.10.0.2
Servidor web iniciado
```

La IP `10.10.0.2` es interna de la simulación. No se debe escribir
directamente en el navegador de la computadora.

## 8. Habilitar el acceso web del alimentador

El circuito tiene un servidor web dentro del ESP32. Para verlo desde Chrome,
se necesita el **Private Wokwi IoT Gateway**.

> El gateway privado puede depender del plan/licencia de Wokwi. La simulación
> del circuito y el monitor serial pueden utilizarse sin acceso web entrante.

### Activar el gateway

1. Mantener VS Code abierto con el proyecto.
2. Presionar `F1`.
3. Seleccionar **Wokwi: Enable Private Wokwi IoT Gateway**.
4. Confirmar la activación.
5. Iniciar o reiniciar la simulación.
6. Esperar el mensaje `Client connected` en la salida del gateway.

El proyecto ya contiene este reenvío en `wokwi.toml`:

```toml
[[net.forward]]
from = "localhost:8180"
to = "target:80"
```

Con la simulación todavía ejecutándose, abrir en Chrome, Firefox o Edge:

```text
http://localhost:8180/
```

No cerrar la simulación mientras se utiliza la página web.

## 9. Probar la interfaz web

### Consultar el estado

La página principal muestra:

- Hora actual.
- Nivel del depósito.
- Dosis local del potenciómetro.
- Estado de Wi-Fi.
- Horarios configurados.

También se puede consultar el estado en formato JSON:

```text
http://localhost:8180/api/state
```

### Configurar horarios y dosis

1. Modificar el horario 1 y su dosis.
2. Modificar el horario 2 y su dosis.
3. Presionar **Guardar configuración**.
4. Recargar la página.
5. Comprobar que los valores se mantienen.

La configuración se guarda en la memoria del ESP32 simulado.

### Alimentar desde la web

1. Configurar una dosis para el horario 1.
2. Presionar **Alimentar ahora**.
3. Verificar que el servo se mueva.
4. Verificar el mensaje:

```text
Alimentacion telefono: XX g
```

La alimentación remota utiliza la dosis del horario 1.

## 10. Probar el circuito físico simulado

### Botón manual

1. Mover el potenciómetro para elegir una dosis.
2. Presionar el botón azul **Alimentar**.
3. Verificar el movimiento del servo.
4. Verificar en el monitor serial:

```text
Boton manual presionado
Alimentacion manual: XX g
```

La conexión correcta del botón es:

```text
GPIO 27 → feedButton:1.l
GND     → feedButton:2.r
```

### Nivel del depósito

1. Seleccionar el sensor HC-SR04 en Wokwi.
2. Establecer una distancia menor a `30 cm`, por ejemplo `12 cm`.
3. Verificar el LED verde.
4. Cambiar la distancia a más de `30 cm`, por ejemplo `40 cm`.
5. Verificar el LED rojo y el buzzer.
6. Intentar alimentar y comprobar que la operación sea rechazada.

En Wokwi no existe alimento físico dentro del depósito. Por eso, cada
alimentación exitosa aumenta virtualmente la distancia detectada en
aproximadamente `4 cm`. En una implementación física, esa variación la
detectaría naturalmente el HC-SR04.

### Horario automático

1. Consultar la hora actual en la página web.
2. Configurar un horario para uno o dos minutos después.
3. Guardar la configuración.
4. Esperar el horario.
5. Verificar el movimiento del servo y el mensaje automático.

Debe aparecer algo similar a:

```text
Alimentacion automatico: XX g
```

Hay un intervalo de seguridad de 30 segundos entre alimentaciones.

## 11. Token de Wokwi CLI

El token de Wokwi CLI solo es necesario para ejecutar pruebas desde la
terminal. No es necesario para abrir la simulación desde VS Code si la licencia
de la extensión está configurada.

### Crear el token

1. Abrir <https://wokwi.com/dashboard/ci>.
2. Iniciar sesión en Wokwi.
3. Crear un token nuevo.
4. Copiarlo de forma segura.

No publicar el token en GitHub ni enviarlo por chat.

### Linux o macOS

En la misma terminal donde se ejecutará Wokwi CLI:

```bash
export WOKWI_CLI_TOKEN='wok_TU_TOKEN_REAL'
```

Comprobar que la variable existe sin mostrar el token:

```bash
test -n "$WOKWI_CLI_TOKEN" && echo "Token configurado"
```

Ejecutar una prueba de arranque:

```bash
wokwi-cli . \
  --timeout 10000 \
  --expect-text "[BOOT] Serial iniciado" \
  --serial-log-file /tmp/alimentador-wokwi.log
```

### Windows PowerShell

Instalar Wokwi CLI si se quiere ejecutar pruebas desde la terminal:

```powershell
iwr https://wokwi.com/ci/install.ps1 -useb | iex
```

Cerrar y volver a abrir PowerShell. Comprobar:

```powershell
wokwi-cli --version
```

Configurar el token solamente para la sesión actual:

```powershell
$env:WOKWI_CLI_TOKEN = "wok_TU_TOKEN_REAL"
wokwi-cli . `
  --timeout 10000 `
  --expect-text "[BOOT] Serial iniciado" `
  --serial-log-file "$env:TEMP\alimentador-wokwi.log"
```

Este método no guarda el token permanentemente. Al cerrar PowerShell, se
elimina la variable. Para evitar escribirlo en el historial, también se puede
configurar desde **Variables de entorno** de Windows.

`wokwi-cli` es útil para comprobar el firmware y la salida serial. La opción
`--expect-text` finaliza la simulación cuando encuentra el texto esperado; por
eso no debe utilizarse mientras se intenta abrir la interfaz web.

## 12. Problemas frecuentes

### No se puede clonar el repositorio

Comprobar que:

- La cuenta de GitHub aceptó la invitación.
- VS Code o GitHub CLI están autenticados con esa cuenta.
- El repositorio se escribe exactamente como:
  `Kevinbrunas/TP-TPA-2026`.

### La pantalla queda en “Iniciando”

Abrir el monitor serial y revisar la última línea `[SETUP]`. Esa línea indica
en qué etapa se detuvo el programa.

### Aparece `rst:0xc (SW_CPU_RESET)`

Usar la versión actual de `entrega-2-wokwi.ino`. El servidor web debe iniciarse
solo después de que el Wi-Fi se conecte.

### El botón no funciona

Actualizar también `diagram.json`. El botón debe utilizar contactos opuestos:

```text
GPIO 27 → 1.l
GND     → 2.r
```

### No abre `http://localhost:8180`

Comprobar que:

- La simulación sigue ejecutándose.
- El Private Wokwi IoT Gateway está habilitado.
- Aparece `Client connected`.
- Se escribió `localhost:8180`, con dos puntos.
- Se está usando Chrome, Firefox o Edge.

### Se repite `Intentando conectar al Wi-Fi...`

Puede ocurrir mientras el ESP32 espera la conexión. Si se repite
continuamente, revisar que el gateway esté activo y que se esté ejecutando la
versión actual del firmware.

## 13. Checklist final

- [ ] La cuenta tiene acceso al repositorio privado.
- [ ] El proyecto abre correctamente en VS Code.
- [ ] Wokwi para VS Code está instalado y licenciado.
- [ ] El firmware compila sin errores.
- [ ] El circuito inicia sin reinicios.
- [ ] El botón activa el servo.
- [ ] El potenciómetro modifica la dosis local.
- [ ] El nivel bajo activa LED rojo y buzzer.
- [ ] La web abre en `http://localhost:8180/`.
- [ ] La web permite guardar horarios y dosis.
- [ ] La alimentación remota funciona.
- [ ] La alimentación automática funciona.
- [ ] Se guardaron capturas para el informe.

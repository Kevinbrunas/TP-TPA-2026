# Guion de video — Alimentador automático para mascotas

## Datos generales

- **Formato:** 1920×1080, horizontal, 16:9.
- **Duración:** aproximadamente 12 minutos.
- **Participantes:** 4 integrantes, aproximadamente 3 minutos cada uno.
- **Modalidad:** presentación del problema, diseño, funcionamiento y resultados.
- **No es un tutorial:** no se explica cómo instalar las herramientas; se presenta
  qué problema resuelve el sistema y cómo funciona.

## Orden del video

| Tiempo | Integrante | Tema | Visual base |
|---|---|---|---|
| 00:00–03:00 | Integrante 1 | Problema, objetivo y motivación | Portada y problema |
| 03:00–06:00 | Integrante 2 | Circuito y componentes | Circuito y funcionamiento |
| 06:00–09:00 | Integrante 3 | Código, horarios y control Wi-Fi | Software, capturas de código e interfaz web |
| 09:00–12:00 | Integrante 4 | Demostración, pruebas, limitaciones y cierre | Pruebas y conclusiones |

## Dónde insertar los clips reales

| Momento del video base | Clip que debe insertarse |
|---|---|
| 03:00–04:30 | Circuito completo y movimiento del servo |
| 07:50–09:00 | Interfaz web funcionando en la computadora |
| 09:00–09:40 | Botón manual, potenciómetro y servo |
| 09:40–10:30 | Depósito bajo, LED rojo y buzzer |
| 10:30–11:00 | Horario automático ejecutándose |

El detalle de cada clip está en `CLIPS_SIMULADOR.md`.

## Recomendaciones de grabación

- Grabar en formato horizontal, nunca vertical.
- Usar resolución 1920×1080.
- Mantener el monitor serial y la interfaz web con texto legible.
- Mostrar el circuito solamente cuando se habla del circuito.
- Mostrar las capturas de código de `video/capturas-codigo/` cuando se explica
  la inicialización y el servidor web.
- No leer las diapositivas literalmente: las diapositivas deben contener
  palabras clave y la explicación debe estar en la voz.
- Cada integrante debe aparecer al comienzo de su participación o utilizar una
  presentación con su nombre.
- Dejar aproximadamente 1 segundo de silencio entre participantes.

---

## Integrante 1 — Problema y objetivo

### Visuales sugeridos

- Portada del proyecto.
- Imagen o animación simple de una mascota y un depósito de alimento.
- Texto breve: “Horarios”, “Dosis”, “Control remoto”.
- Diapositiva con el problema y el objetivo.

### Texto para grabar

“Nuestro proyecto se llama **Alimentador automático para mascotas mediante
ESP32**. La idea surge de una situación cotidiana: muchas personas deben
ausentarse de su casa durante varias horas y no siempre pueden alimentar a su
mascota en el horario correspondiente.

Dejar una gran cantidad de alimento disponible tampoco es una solución
adecuada. La mascota podría comer demasiado, el alimento podría desperdiciarse
o el dueño no tendría forma de saber si el depósito sigue teniendo comida.
También puede ocurrir que una alimentación se olvide por falta de tiempo o por
un cambio inesperado en la rutina.

Por ese motivo diseñamos un sistema que permite programar horarios, definir
dosis y liberar el alimento automáticamente. Además, el sistema permite una
alimentación manual mediante un botón y una alimentación remota desde un
navegador conectado a la misma red Wi-Fi.

El ESP32 es el núcleo del proyecto. Recibe información del sensor ultrasónico,
del potenciómetro y del botón; procesa esa información; controla el
servomotor, los LEDs y el buzzer; actualiza la pantalla; y también administra
el servidor web que permite configurar el sistema desde el navegador.

La solución contempla dos situaciones principales. En el funcionamiento
automático, el reloj controla los horarios y el ESP32 libera la dosis
correspondiente. En el funcionamiento manual, el usuario puede presionar el
botón o utilizar la página web para solicitar una alimentación. [ACLARACIÓN] (ninguno de los cambios relizados desde la web serán aplicados si el móvil no se encuentra en la misma red wifi).

Actualmente consideramos que el depósito de comida tiene 30 centpimetros de profundidad. Antes de alimentar, el sistema verifica que el depósito no esté vacío. Si el nivel es demasiado bajo, bloquea la operación y avisa mediante el LED rojo, el buzzer, la pantalla y la interfaz web.

Con este proyecto intentamos resolver una necesidad concreta de una casa mediante automatización, manteniendo una solución que pueda probarse primero en Wokwi y luego trasladarse a un prototipo físico.”

### Cambio de integrante

Mostrar la diapositiva **“Del problema a la solución”** durante el cierre de
esta sección.

---

## Integrante 2 — Circuito y componentes

### Visuales sugeridos

- Vista completa del circuito en Wokwi.
- Zoom al ESP32 y al servomotor.
- Tabla visual de sensores, actuadores y periféricos.
- Animación o captura del servo girando.

### Texto para grabar

“Ahora vamos a explicar el circuito y la función de cada componente.

El componente principal es el ESP32, que se encarga de coordinar todas las
partes del sistema. El mecanismo dosificador está representado por un
servomotor conectado al GPIO 19. Cuando se debe liberar alimento, el servo
gira hasta una posición de apertura durante un tiempo proporcional a la dosis
y después vuelve a la posición inicial.

Para conocer el nivel del depósito utilizamos un sensor ultrasónico HC-SR04.
Está conectado con el disparo en el GPIO 5 y el eco en el GPIO 18. El sensor
mide la distancia entre su posición y la superficie del alimento. Una distancia
corta representa un depósito con alimento, mientras que una distancia mayor
al umbral configurado representa un depósito bajo.

El potenciómetro está conectado al GPIO 34, que funciona como entrada
analógica. Su valor se transforma en una dosis manual entre 10 y 120 gramos.
Esto nos permite demostrar el uso de una entrada analógica y darle al usuario
un control físico sencillo.

El botón de alimentación manual está conectado al GPIO 27 con una resistencia
pull-up interna. Al presionarlo, el pin pasa a nivel bajo y el ESP32 genera
una alimentación manual. El programa incorpora un pequeño debounce para que
una pulsación no se interprete como varias pulsaciones.

Para informar el estado usamos dos LEDs. El LED verde indica que el depósito
tiene alimento suficiente y el LED rojo indica que es necesario recargarlo.
También se utiliza un buzzer para emitir una alerta cuando el depósito está
bajo o cuando una alimentación es rechazada.

La pantalla LCD se comunica mediante I2C utilizando los pines SDA y SCL del
ESP32. En ella se muestran la hora, el nivel, la dosis y los mensajes de
estado.

El reloj de tiempo real utilizado en Wokwi es un DS1307. En la propuesta
original se consideraba un DS3231; ambos cumplen en este prototipo la función
de conservar la hora mediante una comunicación I2C. El reloj permite ejecutar
las dosis aunque la conexión Wi-Fi no esté disponible.

Finalmente, el ESP32 utiliza su conectividad Wi-Fi integrada para iniciar un
servidor web. No hace falta agregar un módulo Wi-Fi externo. La interfaz
permite configurar dos horarios, definir sus dosis, consultar el estado y
solicitar una alimentación manual.

La combinación de estos componentes permite cumplir todos los requisitos de
la consigna: entrada digital, salida digital, entrada analógica, salida PWM,
sensor, actuador e interacción con el usuario.”

### Cambio de integrante

Mostrar la conexión completa y luego enfocar el servo, el HC-SR04 y el LCD.

---

## Integrante 3 — Código, horarios y control Wi-Fi

### Visuales sugeridos

- Fragmentos breves del código, sin mostrar demasiadas líneas.
- Diagrama de flujo: iniciar → medir → decidir → alimentar o alertar.
- Interfaz web en `http://localhost:8180/`.
- Monitor serial mostrando conexión y servidor iniciado.

### Texto para grabar

“El programa está organizado para que el ESP32 pueda atender varias tareas
sin perder el control del alimentador.

Durante el inicio se configuran los pines, el servo, la pantalla, el reloj,
las preferencias guardadas y las rutas del servidor web. La configuración de
los horarios y las dosis se almacena mediante Preferences, por lo que puede
conservarse aunque el ESP32 se reinicie.

La conexión Wi-Fi se realiza de forma no bloqueante. El ESP32 solicita la
conexión y, mientras espera, mantiene el funcionamiento local del sistema. El
servidor web se inicia solamente después de que la conexión Wi-Fi esté lista.

En Wokwi utilizamos la red virtual `Wokwi-GUEST`. Para acceder al servidor web
desde la computadora se utiliza el Private Wokwi IoT Gateway y un reenvío del
puerto 8180 al puerto 80 del ESP32 simulado. La simulación del circuito y el
monitor serial se pueden observar en Wokwi, mientras que la página web se abre
desde el navegador en `http://localhost:8180/`.

La página principal de la web permite ver el estado del sistema y configurar los horarios. La ruta de guardado recibe las horas y las dosis, y las almacena en la memoria no volátil.

El programa tiene dos horarios diarios. En cada ciclo se consulta la hora actual del RTC y se compara con los horarios guardados. Cuando coincide un horario, el sistema verifica primero el nivel del depósito. Si el nivel es correcto, se realiza la dosificación. Si el nivel es bajo, la alimentación se
rechaza y se activa la alerta.

También existe una ruta para solicitar una alimentación manual, la cual toma el tamaño de la dosis definido para el horario 1, y una ruta `/api/state` que devuelve los datos actuales en formato JSON. Esto permite consultar la hora, el nivel, las dosis y el estado de la conexión.

Para evitar que una misma alimentación se repita muchas veces durante el mismo minuto, el programa guarda la identificación del minuto procesado. Además, existe un intervalo mínimo de 30 segundos entre alimentaciones. Esta protección se aplica tanto a la alimentación mediante el botón local como a la alimentación solicitada desde la web.

Una diferencia importante entre Wokwi y un prototipo físico es que Wokwi no contiene alimento real. Por eso, después de una alimentación exitosa el programa agrega una reducción virtual del nivel. En esta entrega trabajamos exclusivamente con la simulación de Wokwi.”

### Cambio de integrante

Mostrar primero la página web, después el monitor serial y finalmente el
diagrama de flujo del programa.

---

## Integrante 4 — Demostración, pruebas y conclusión

### Visuales sugeridos

- Prueba del botón y movimiento del servo.
- Cambio del potenciómetro y dosis mostrada.
- Depósito bajo: LED rojo, buzzer y mensaje.
- Configuración de horarios desde la web.
- Resultado final y limitaciones.

### Texto para grabar

“Para finalizar vamos a mostrar las pruebas principales y las conclusiones del
proyecto.

Primero verificamos el arranque del sistema. El monitor serial muestra que se
inicializan el bus I2C, la pantalla, la configuración, el RTC, el servidor y
la conexión Wi-Fi. Cuando todo está listo aparece el mensaje `Sistema listo`
y luego la dirección de la conexión virtual.

La primera prueba funcional es la alimentación manual local. Movemos el
potenciómetro para seleccionar una dosis y presionamos el botón azul. El
servomotor abre la compuerta y en el monitor serial aparece la dosis servida.
La pantalla actualiza el estado y el nivel virtual disminuye.

Después probamos la alimentación remota. Desde el navegador configuramos el
horario y las dosis, guardamos los cambios y presionamos `Alimentar ahora`.
El servidor responde con la confirmación de la alimentación y el servo realiza
el mismo mecanismo que en la operación local, dosificando la cantidad cargada en la configuración del horario 1.

La siguiente prueba consiste en simular un depósito bajo. Cambiamos la
distancia del HC-SR04 por encima de 30 centímetros. En ese momento se enciende
el LED rojo, se activa el buzzer y la interfaz indica que hay que recargar el
depósito. Si intentamos alimentar, el sistema rechaza la operación. Al
volver a una distancia de depósito con alimento, la alerta desaparece.

También configuramos un horario para uno o dos minutos después y esperamos
que el RTC llegue a ese momento. El sistema libera automáticamente la dosis
correspondiente y registra la operación en el monitor serial.

Entre las limitaciones actuales encontramos que el sensor ultrasónico entrega
una estimación del nivel y no un peso exacto. Además, la interfaz web todavía
no tiene autenticación, por lo que cualquier dispositivo con acceso a la
misma red podría utilizarla. Wokwi tampoco reproduce completamente la parte
mecánica ni permite conectar directamente un teléfono al ESP32 simulado sin
el gateway privado.

Como mejoras futuras proponemos incorporar incorporar una celda de carga bajo el plato para verificar si la mascota consumió la ración anterior y evitar el desborde del plato si aún queda alimento acumulado. También proponemos la incorporación de notificaciones remotas, permitir seleccionar una dosis personalizada para la alimentación remota instantánea, permitir configurar el umbral para depósito "vacío", permitir agregar más horarios ya que actualmente solo se permiten dos.

Como conclusión, el proyecto integra sensores, actuadores, PWM, entradas digitales y analógicas, pantalla, RTC y conectividad Wi-Fi en una solución para un problema cotidiano. La implementación permite automatizar los horarios, controlar las dosis, realizar alimentaciones manuales y evitar operaciones cuando el depósito está bajo.

Con este trabajo comprobamos que el ESP32 puede funcionar como el centro de control de un dispositivo doméstico, combinando automatización local con una interfaz de usuario remota.”

### Cierre visual

Mostrar la portada nuevamente con:

```text
Alimentador automático para mascotas
ESP32 + Wokwi + Wi-Fi
```

## Mensaje final opcional

“Muchas gracias por su atención.”

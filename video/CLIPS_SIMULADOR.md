# Clips reales de la simulación que faltan incorporar

El video base ya contiene las diapositivas y las capturas del código. Para que
la presentación muestre el proyecto funcionando, **otra persona del equipo**
debe grabar estos clips desde Wokwi y dejarlos en `video/entrada/` para que se
incorporen en la edición final.

Los archivos pueden ser `.mp4`, `.png`, `.jpg` o `.jpeg`. Se recomiendan clips
de 5 a 15 segundos con movimiento real del servo, el buzzer y la interfaz web.

1. **Arranque — 8 a 12 segundos**
   - Circuito visible.
   - Monitor serial visible.
   - Mostrar `Sistema listo.` y `Servidor web iniciado`.

2. **Alimentación manual — 10 a 15 segundos**
   - Mover el potenciómetro.
   - Presionar el botón azul.
   - Mostrar el movimiento del servo.
   - Mostrar `Boton manual presionado` en Serial.

3. **Depósito bajo — 10 a 15 segundos**
   - Cambiar el HC-SR04 a más de 30 cm.
   - Mostrar LED rojo, buzzer y mensaje `RECARGAR!`.
   - Intentar alimentar y mostrar el rechazo.

4. **Interfaz web — 20 a 30 segundos**
   - Mostrar `http://localhost:8180/`.
   - Cambiar una dosis.
   - Presionar **Guardar configuración**.
   - Presionar **Alimentar ahora**.
   - Mostrar el servo y el mensaje de confirmación.

5. **Horario automático — 15 a 20 segundos**
   - Configurar un horario cercano.
   - Esperar el horario.
   - Mostrar el movimiento del servo y el mensaje automático.

## Recomendación de grabación

En Windows se puede utilizar la **Xbox Game Bar** con `Win + G`, OBS Studio
o Clipchamp. Grabar siempre en 1920×1080 horizontal.

El video base y las capturas de código no deben presentarse como evidencia
real de ejecución: deben combinarse con estos clips capturados desde la
simulación real.

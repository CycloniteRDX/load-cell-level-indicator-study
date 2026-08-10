# Ejercicios — Lección 20

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. En cada escenario separa:

```text
estado de app
estado del recolector
entrada pendiente
resultado candidato
estado runtime activo
registro persistente
propietario de los LED
```

Las marcas son:

- **Básico**: reconocer vocabulario o contratos directos.
- **Intermedio**: relacionar varias funciones o estados.
- **Avanzado**: justificar prioridades, límites o invariantes.
- **Práctica**: calcular, diseñar o modificar una copia temporal.

---

## 1. Historia y problema

### Ejercicio 1.1 — Básico

Indica el tag de partida, el merge final y el tag de `v1.2`.

### Ejercicio 1.2 — Básico

¿Cuántos commits forman el tramo entre tags contando el commit previo de `main`
y el merge final?

### Ejercicio 1.3 — Intermedio

Explica por qué `1b91d9f` no forma parte del tag aunque documente su validación.

### Ejercicio 1.4 — Básico

Enumera las tres rutas de `v1.1` que podían retener la aplicación esperando
conversiones HX711.

### Ejercicio 1.5 — Avanzado

Refuta: «La recepción USART ya era por interrupción, así que la aplicación no
estaba bloqueada durante la tara».

### Ejercicio 1.6 — Intermedio

Distingue restaurar un documento en un commit posterior de reescribir el
historial para fingir que nunca desapareció.

### Ejercicio 1.7 — Práctica

Con 20 muestras a 10 SPS, estima la duración total. Si `app_update()` tarda
como máximo 2 ms cuando no hay muestra, ¿puede atenderse una orden entre dos
conversiones? Justifica sin calcular una frecuencia exacta garantizada.

### Ejercicio 1.8 — Avanzado

¿Por qué retirar una prueba de enum fuera del dominio puede mejorar la calidad
de la suite aunque reduzca su número?

---

## 2. Modelo cooperativo

### Ejercicio 2.1 — Básico

Define «no bloqueante» con el alcance exacto de esta release.

### Ejercicio 2.2 — Intermedio

Distingue duración total, latencia de respuesta y tiempo de CPU por iteración.

### Ejercicio 2.3 — Básico

¿Qué bucle sigue ejecutando el firmware y quién llama a `app_update()`?

### Ejercicio 2.4 — Avanzado

Explica por qué una operación cooperativa necesita almacenar más progreso en
variables de duración estática que una función bloqueante viva.

### Ejercicio 2.5 — Intermedio

Clasifica como bloqueo eliminado o trabajo síncrono acotado: esperar DOUT,
leer 24 bits ya listos, escribir EEPROM, leer 20 conversiones en un `for`.

### Ejercicio 2.6 — Básico

Enumera las cuatro fases del patrón split-phase utilizado por `scale`.

### Ejercicio 2.7 — Práctica

Diseña pseudocódigo cooperativo para encender una salida durante 5 s sin usar
`delay()` ni un bucle de espera.

### Ejercicio 2.8 — Avanzado

Refuta: «Para que una tara sea no bloqueante debe terminar en menos de 100 ms».

---

## 3. Estados de aplicación

### Ejercicio 3.1 — Básico

Enumera los once valores de `app_state_t` agrupándolos por startup, idle,
muestreo, calibración, resultado y fallo.

### Ejercicio 3.2 — Intermedio

¿Por qué `WAITING_FOR_MASS` y `MASS_SAMPLING` deben ser estados distintos?

### Ejercicio 3.3 — Básico

¿Qué dos estados permiten medición normal y cuál la ejecuta realmente?

### Ejercicio 3.4 — Avanzado

Explica por qué `tare_available` no desaparece aunque exista `app_state_t`.

### Ejercicio 3.5 — Intermedio

Distingue `tare_return_state` y `state_after_result`.

### Ejercicio 3.6 — Avanzado

¿Qué problema produciría fusionar `app_state_t` y
`operation_indicator_mode_t` en un solo enum?

### Ejercicio 3.7 — Práctica

Traza estados desde reset con tara válida hasta iniciar, cancelar y reanudar una
tara mediante UART.

### Ejercicio 3.8 — Avanzado

Propón un invariante que relacione `tare_available`, `NORMAL_OPERATION` y la
autorización de `level_indicator`.

---

## 4. Recolector incremental

### Ejercicio 4.1 — Básico

Enumera los cuatro estados de `scale_sample_collection_status_t`.

### Ejercicio 4.2 — Intermedio

Explica la diferencia de responsabilidad entre esa FSM y `app_state_t`.

### Ejercicio 4.3 — Básico

¿Qué dos condiciones hacen que `scale_start_sample_collection()` devuelva
`false`?

### Ejercicio 4.4 — Avanzado

Demuestra a partir del flujo de `scale_update_sample_collection()` que una
llamada realiza como máximo una lectura cruda.

### Ejercicio 4.5 — Intermedio

¿Por qué `COMPLETE` y `ERROR` son sticky?

### Ejercicio 4.6 — Avanzado

Explica la semántica transaccional de `scale_take_sample_average()` respecto al
puntero de salida y al reset del recolector.

### Ejercicio 4.7 — Práctica

Para muestras `100`, `103`, `98` y `101`, muestra `sum`, `collected`, `status`
tras cada update y calcula el promedio entero.

### Ejercicio 4.8 — Avanzado

¿Por qué el recolector no debe llamar por sí mismo a `scale_set_offset()`?

---

## 5. Tipos, suma y tiempo

### Ejercicio 5.1 — Básico

Indica los rangos de una muestra HX711 firmada de 24 bits y de `uint8_t`.

### Ejercicio 5.2 — Avanzado

Demuestra numéricamente que 255 extremos HX711 caben en `int32_t`.

### Ejercicio 5.3 — Intermedio

¿Qué ocurriría con esa demostración si `sample_count` cambiase a `uint16_t` sin
cambiar `sample_sum`?

### Ejercicio 5.4 — Básico

¿Qué timeout limita startup y cuál limita una colección completa?

### Ejercicio 5.5 — Avanzado

Con `start = 0xFFFFFF00` y `now = 0x00000100`, calcula el elapsed unsigned.

### Ejercicio 5.6 — Intermedio

¿Por qué el timeout de colección no se reinicia tras cada muestra?

### Ejercicio 5.7 — Práctica

Si el deadline es 5000 ms y el estado es `COMPLETE` exactamente en 5000 ms,
predice el resultado y señala qué orden de comprobaciones lo causa.

### Ejercicio 5.8 — Avanzado

Explica el posible cambio conductual de usar `>` en vez de `>=` para timeout.

---

## 6. Startup y fault

### Ejercicio 6.1 — Básico

¿Qué hace ahora `scale_init()` y qué operación dejó de hacer?

### Ejercicio 6.2 — Intermedio

Traza el arranque desde `app_init()` hasta `NORMAL_OPERATION` con dos
iteraciones distintas para readiness y carga de configuración.

### Ejercicio 6.3 — Avanzado

¿Por qué se comprueba readiness antes que timeout?

### Ejercicio 6.4 — Básico

Enumera tres causas que llevan a `APP_STATE_FAULT`.

### Ejercicio 6.5 — Intermedio

¿Qué salidas y estados se invalidan al entrar en fault?

### Ejercicio 6.6 — Avanzado

Compara el fault cooperativo con el bucle permanente de `v1.1`: ¿qué mejora y
qué limitación continúa?

### Ejercicio 6.7 — Práctica

Diseña un test que demuestre que configuración EEPROM se carga exactamente una
vez cuando readiness aparece.

### Ejercicio 6.8 — Avanzado

¿Por qué un comando recibido durante startup debe consumirse antes de entrar en
normal y no conservarse «por comodidad»?

---

## 7. Tara cooperativa

### Ejercicio 7.1 — Básico

¿Qué dos estados pueden solicitar una tara y qué conserva
`tare_return_state`?

### Ejercicio 7.2 — Intermedio

Enumera el camino de éxito desde `start_tare()` hasta aplicar el offset.

### Ejercicio 7.3 — Avanzado

¿Por qué la cancelación se procesa antes que el siguiente update de `scale`?

### Ejercicio 7.4 — Básico

¿Qué entradas cancelan la tara durante muestreo?

### Ejercicio 7.5 — Intermedio

¿Qué ocurre con `c`, `s` o D8 recibidos durante tara?

### Ejercicio 7.6 — Avanzado

Compara el rollback de tara de `v1.1` con persist-before-apply de `v1.2`.

### Ejercicio 7.7 — Práctica

Construye una tabla con origen `NORMAL`/`TARE_REQUIRED` y resultado
cancel/error/save success, indicando offset y estado final.

### Ejercicio 7.8 — Avanzado

¿Qué riesgo de power loss persiste aunque `tare_storage_save()` haga read-back?

---

## 8. Calibración cooperativa

### Ejercicio 8.1 — Básico

Enumera los cuatro estados de calibración en orden.

### Ejercicio 8.2 — Intermedio

Distingue el significado de D8 fuera de calibración y en cada estado de espera.

### Ejercicio 8.3 — Avanzado

Explica por qué completar el cero es un checkpoint persistente independiente.

### Ejercicio 8.4 — Intermedio

Compara cancelar durante cero incompleto y cancelar esperando la masa después
de completar el cero.

### Ejercicio 8.5 — Práctica

Con promedio bruto `-104318`, offset `-172702` y masa `1500 g`, calcula
`net_counts` y factor.

### Ejercicio 8.6 — Básico

¿Qué condición rechaza una señal de masa demasiado pequeña?

### Ejercicio 8.7 — Avanzado

¿Por qué el factor puede ser negativo pero no cero, NaN o infinito?

### Ejercicio 8.8 — Avanzado

Explica por qué el fallo de save del factor sí necesita rollback runtime en la
implementación actual.

---

## 9. Entradas, debounce y resultados

### Ejercicio 9.1 — Básico

¿Qué mensaje recibe UART durante `RESULT_PATTERN`?

### Ejercicio 9.2 — Intermedio

¿Por qué se muestrean los botones durante un estado en el que no pueden iniciar
trabajo?

### Ejercicio 9.3 — Avanzado

Reconstruye la carrera raw/stable que permitía un hold tardío antes de
`2d3ff39`.

### Ejercicio 9.4 — Básico

Distingue `hold_event_reported` de `hold_suppressed_until_release`.

### Ejercicio 9.5 — Intermedio

¿Por qué la supresión solo termina tras una liberación debounced?

### Ejercicio 9.6 — Avanzado

Explica por qué la iteración que abandona `RESULT_PATTERN` no debe ejecutar aún
el estado restaurado.

### Ejercicio 9.7 — Práctica

Dibuja una tabla de `q`, `t`, `c`, D4 y D8 para startup, tare sampling, mass
sampling, result y normal.

### Ejercicio 9.8 — Avanzado

Evalúa la alternativa de conservar todos los comandos recibidos durante busy
y ejecutarlos después. Indica al menos dos riesgos.

---

## 10. Orden, LED y concurrencia

### Ejercicio 10.1 — Básico

¿Qué función visual se actualiza primero en cada `app_update()`?

### Ejercicio 10.2 — Intermedio

¿Quién posee los LED durante normal, tara y error temporal?

### Ejercicio 10.3 — Avanzado

Explica qué fallo visual aparecería si `level_indicator_update_visual()` se
ejecutase durante un patrón de operación.

### Ejercicio 10.4 — Básico

¿Qué contextos reales ejecutan código además del superloop?

### Ejercicio 10.5 — Intermedio

¿Por qué la máquina de estados no convierte el programa en multihilo?

### Ejercicio 10.6 — Avanzado

Analiza qué podría ocurrir si `process_console_commands()` siguiese ejecutando
la iteración después de iniciar una tara.

### Ejercicio 10.7 — Práctica

Reordena en pseudocódigo: indicador, estados busy, consola, botones, medida,
nivel e impresión. Justifica cada retorno temprano.

### Ejercicio 10.8 — Avanzado

Refuta: «Todos los retornos tempranos son una forma de bloqueo».

---

## 11. Tests y fakes

### Ejercicio 11.1 — Básico

¿Cuántos tests y suites pasan en `v1.2`?

### Ejercicio 11.2 — Intermedio

¿Por qué el incremento total desde 225 es 44 aunque `native_app` tenga 48?

### Ejercicio 11.3 — Básico

Enumera cinco dependencias sustituidas por `fake_app_support`.

### Ejercicio 11.4 — Avanzado

¿Cómo puede una prueba demostrar el estado de app sin leer `app_state`
directamente?

### Ejercicio 11.5 — Intermedio

¿Qué demuestra un contador de llamadas a `scale_update_sample_collection()`?

### Ejercicio 11.6 — Avanzado

Diseña un test «complete wins at deadline» para la tara.

### Ejercicio 11.7 — Práctica

Diseña un fake hook que inyecte `t` durante `tare_storage_save()` y enumera las
aserciones necesarias para demostrar que no se ejecuta después.

### Ejercicio 11.8 — Avanzado

Explica qué detecta el inventario de 269 que no detecta necesariamente una
ejecución donde todas las aserciones presentes pasan.

---

## 12. Builds, memoria y evidencia física

### Ejercicio 12.1 — Básico

Indica SRAM y flash de los dos entornos AVR.

### Ejercicio 12.2 — Intermedio

Calcula el overhead Arduino frente a AVR directo en SRAM y flash.

### Ejercicio 12.3 — Avanzado

¿Por qué +22 B de SRAM estática no describe por sí solo el cambio de peor caso
de memoria total?

### Ejercicio 12.4 — Básico

¿Cuántas pruebas físicas pasaron?

### Ejercicio 12.5 — Intermedio

Enumera tres hechos que la validación física demuestra mejor que los fakes.

### Ejercicio 12.6 — Avanzado

Refuta: «269 tests prueban que el cableado y la célula son estables».

### Ejercicio 12.7 — Práctica

Propón una medición de high-water mark de pila y explica qué limitación añade
respecto a la cifra estática de PlatformIO.

### Ejercicio 12.8 — Avanzado

¿Por qué compilar la fuente anotada no debe usarse para reproducir las cifras
oficiales?

---

## 13. Diseño, invariantes y diagnóstico

### Ejercicio 13.1 — Básico

Escribe cuatro invariantes de `v1.2`.

### Ejercicio 13.2 — Intermedio

¿Qué parte del diseño es mecanismo y qué parte es política en una tara?

### Ejercicio 13.3 — Avanzado

Compara polling cooperativo de DOUT con una interrupción de pin.

### Ejercicio 13.4 — Intermedio

¿Qué ganaría y qué costaría introducir un RTOS solo para esta operación?

### Ejercicio 13.5 — Práctica

Diseña una API que separe validar de aplicar un factor para eliminar el rollback
temporal de la calibración de masa.

### Ejercicio 13.6 — Avanzado

Si una tara tarda seis segundos pero UART responde, diagnostica qué invariante
funciona y qué condición debería llevar a error.

### Ejercicio 13.7 — Intermedio

Enumera cuatro cuestiones que quedan fuera de `v1.2` y pertenecen a hitos
posteriores.

### Ejercicio 13.8 — Avanzado

Formula una revisión de código mínima para comprobar que una nueva operación de
30 muestras mantiene la arquitectura cooperativa y transaccional.


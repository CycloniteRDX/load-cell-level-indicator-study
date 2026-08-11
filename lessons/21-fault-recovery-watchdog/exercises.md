# Ejercicios — Lección 21

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. En cada escenario separa:

```text
hecho detectado
código de fallo
política
estado de aplicación
estado del sensor
configuración activa en RAM
último registro válido en EEPROM
propietario de los LED
estado del watchdog
evidencia disponible
```

Las marcas son:

- **Básico**: reconocer vocabulario o contratos directos.
- **Intermedio**: relacionar varias funciones o estados.
- **Avanzado**: justificar prioridades, límites o invariantes.
- **Práctica**: calcular, trazar, diseñar o modificar una copia temporal.

El bloque 12–14 estudia diseños que no forman parte de `v1.3`.

---

## 1. Historia y alcance

### Ejercicio 1.1 — Básico

Indica el tag de partida, el commit documental posterior a `v1.2`, el merge
final y el tag de `v1.3`.

### Ejercicio 1.2 — Intermedio

¿Por qué `1b91d9f` puede ser la base de la rama sin cambiar el firmware que se
considera baseline técnico?

### Ejercicio 1.3 — Básico

Enumera cuatro problemas que `v1.2` todavía no resolvía.

### Ejercicio 1.4 — Avanzado

Refuta: «Como `v1.2` ya no se bloqueaba esperando al HX711, el watchdog y la
supervisión de readiness eran redundantes».

### Ejercicio 1.5 — Intermedio

Explica por qué la corrección documental y el merge conservan hashes distintos
aunque ambos formen parte de la historia visible antes del tag final.

### Ejercicio 1.6 — Básico

Clasifica como objetivo o no-objetivo de `v1.3`: filtro mediana, códigos
estables, reintentos HX711, LoRa, watchdog, wear leveling.

### Ejercicio 1.7 — Práctica

Construye una tabla con los once commits principales de la release y agrúpalos
en diseño, contratos, recuperación, persistencia, watchdog, validación y cierre.

### Ejercicio 1.8 — Avanzado

¿Qué riesgo de revisión habría tenido añadir política, máquina de estados,
watchdog y validación deliberada en un solo commit?

---

## 2. Códigos, detección y política

### Ejercicio 2.1 — Básico

Define detección, clasificación, recuperación y fallo terminal.

### Ejercicio 2.2 — Básico

Enumera los códigos `01` a `09` sin consultar el archivo después de estudiarlo.

### Ejercicio 2.3 — Intermedio

¿Por qué el enum asigna números explícitos en vez de depender de la numeración
automática del compilador?

### Ejercicio 2.4 — Avanzado

Explica la ventaja de que `app_fault_code_t` y `app_fault_policy_t` sean tipos
separados.

### Ejercicio 2.5 — Intermedio

Clasifica cada caso: DOUT no listo durante 2 s en normal, puntero nulo pasado a
`scale`, estado desconocido de aplicación, EEPROM sin registro, EEPROM inaccesible.

### Ejercicio 2.6 — Avanzado

¿Por qué un valor de enum desconocido se normaliza a `FAULT 08` terminal en vez
de a `APP_FAULT_NONE`?

### Ejercicio 2.7 — Práctica

Añade en una copia temporal `APP_FAULT_SENSOR_VALUE_IMPLAUSIBLE = 10` y escribe
los cambios mínimos necesarios para asignarle una política sin renumerar nada.

### Ejercicio 2.8 — Avanzado

Discute por qué agotamiento de reintentos no necesita reemplazar la causa
original por otro código de fallo.

---

## 3. Contrato de `scale`

### Ejercicio 3.1 — Básico

Distingue `SCALE_READ_NO_DATA`, `SCALE_READ_VALUE` y `SCALE_READ_ERROR`.

### Ejercicio 3.2 — Intermedio

¿Qué información se perdía con una función booleana que devolvía `false` tanto
si no había conversión como si la lectura fallaba?

### Ejercicio 3.3 — Básico

¿En qué único estado de retorno puede modificarse `*weight_grams`?

### Ejercicio 3.4 — Avanzado

Refuta: «`NO_DATA` debe iniciar recovery inmediatamente porque el sensor no ha
entregado un dato».

### Ejercicio 3.5 — Intermedio

Traza `scale_recover()` e indica qué estado cancela, qué dos funciones llama y
qué valores preserva.

### Ejercicio 3.6 — Avanzado

¿Por qué `scale_recover()` no espera a la primera conversión posterior al
power-up?

### Ejercicio 3.7 — Práctica

Diseña tres tests con fake para demostrar orden power-down/power-up, propagación
del primer error y ausencia de power-up si el power-down falla.

### Ejercicio 3.8 — Avanzado

Si en el futuro `hx711_power_up()` cambiase de ganancia y esperase una
conversión, ¿qué contrato de `v1.3` podría romper?

---

## 4. Supervisión y máquina de recuperación

### Ejercicio 4.1 — Básico

Indica los valores de backoff, ready timeout, máximo de intentos y periodo LED.

### Ejercicio 4.2 — Intermedio

Traza el primer intento desde la detección en `t0` hasta su timeout, suponiendo
que ninguna conversión llega.

### Ejercicio 4.3 — Práctica

Calcula el instante nominal de entrada en fallo terminal si el sensor falla en
`t = 0`, cada backoff dura exactamente 500 ms y cada espera exactamente 2000 ms.

### Ejercicio 4.4 — Avanzado

¿Por qué un valor listo en el instante exacto del deadline debe ganar al
timeout?

### Ejercicio 4.5 — Intermedio

Explica cómo `now - started` funciona si `started = 0xFFFFFF00` y `now` ya ha
desbordado a un valor pequeño.

### Ejercicio 4.6 — Básico

¿Qué tres estados sustituyen a `APP_STATE_FAULT`?

### Ejercicio 4.7 — Práctica

Dibuja una tabla de transición para BACKOFF y WAIT_FOR_SCALE incluyendo: antes
de deadline, éxito, fallo de power cycle, timeout y tercer fracaso.

### Ejercicio 4.8 — Avanzado

Refuta: «Como la recuperación completa puede tardar más de 2 s, el watchdog de
2 s necesariamente reseteará el Nano».

---

## 5. Estado seguro y transacciones

### Ejercicio 5.1 — Básico

Enumera al menos seis acciones de la entrada común al estado seguro.

### Ejercicio 5.2 — Intermedio

¿Por qué se resetea el indicador normal aunque el último peso fuese válido
antes del fallo?

### Ejercicio 5.3 — Básico

Indica el destino tras recuperación para startup, normal con tara válida y
sistema sin tara válida.

### Ejercicio 5.4 — Avanzado

Explica por qué una tara interrumpida no debe continuar con las muestras que ya
había reunido.

### Ejercicio 5.5 — Intermedio

Traza una tara desde candidato hasta commit y explica qué ocurre si falla cada
etapa.

### Ejercicio 5.6 — Avanzado

En calibración, el cero ya se guardó y se aplicó; después falla el muestreo de
masa. ¿Qué persiste y qué se descarta? Justifica usando fronteras de commit.

### Ejercicio 5.7 — Práctica

Diseña un test integral que demuestre que recovery cancela una tara parcial sin
leer directamente `app_state`.

### Ejercicio 5.8 — Avanzado

Distingue «transacción de aplicación» de «escritura multibyte atómica de
hardware».

---

## 6. Entradas e indicadores

### Ejercicio 6.1 — Básico

¿Por qué los botones siguen pasando por debounce durante recovery?

### Ejercicio 6.2 — Intermedio

Explica qué significa suprimir hasta liberación estable.

### Ejercicio 6.3 — Básico

¿Qué ocurre con `ctq` enviado durante recuperación?

### Ejercicio 6.4 — Avanzado

¿Por qué no basta con ignorar el primer carácter UART y dejar el resto en el
ring buffer?

### Ejercicio 6.5 — Intermedio

Explica la regla «la iteración que completa recovery queda reservada».

### Ejercicio 6.6 — Básico

Compara los patrones visuales de VERY_LOW, recovery y fallo terminal.

### Ejercicio 6.7 — Práctica

Con periodo de 250 ms, escribe la secuencia LOW/HIGH esperada en `t = 0, 249,
250, 500, 750 y 1000 ms`.

### Ejercicio 6.8 — Avanzado

¿Qué problema de ownership aparecería si `level_indicator` siguiese escribiendo
los GPIO durante recovery?

---

## 7. Carga persistente rica

### Ejercicio 7.1 — Básico

Enumera los cuatro valores de `storage_load_status_t`.

### Ejercicio 7.2 — Intermedio

Distingue registro ausente, inválido y error de acceso.

### Ejercicio 7.3 — Básico

¿Cuándo puede modificarse el argumento de salida de `tare_storage_load()`?

### Ejercicio 7.4 — Avanzado

¿Por qué magic completamente `0xFF` puede significar ausencia, pero una magic
parcial no debe clasificarse igual?

### Ejercicio 7.5 — Intermedio

Construye la matriz de startup para calibración y tara ante `ABSENT`, `INVALID`
y `ACCESS_ERROR`.

### Ejercicio 7.6 — Avanzado

Refuta: «Como ausencia y corrupción usan finalmente el factor por defecto,
deberían compartir el mismo resultado de load».

### Ejercicio 7.7 — Práctica

Diseña un test que inicialice el output con un valor centinela y demuestre que
`INVALID` no lo modifica.

### Ejercicio 7.8 — Avanzado

¿Por qué un error de capacidad de EEPROM se trata como terminal en startup?

---

## 8. Watchdog AVR y startup temprano

### Ejercicio 8.1 — Básico

¿Qué condición detecta el watchdog y cuáles no detecta?

### Ejercicio 8.2 — Intermedio

Ordena: `app_init`, capturar `MCUSR`, desactivar watchdog heredado, habilitar
watchdog y comenzar el superloop.

### Ejercicio 8.3 — Básico

¿Para qué se usa la sección `.init3`?

### Ejercicio 8.4 — Avanzado

Explica los riesgos del atributo `naked` y por qué esa función no tiene un
`return` ordinario.

### Ejercicio 8.5 — Intermedio

¿Por qué `captured_reset_flags` se ubica en `.noinit`?

### Ejercicio 8.6 — Básico

¿Por qué `hal_reset_cause_t` es una máscara de bits y no un enum mutuamente
excluyente?

### Ejercicio 8.7 — Práctica

Si `captured_reset_flags` contiene `PORF | BORF`, indica qué bits públicos y
qué mensajes debería producir la aplicación.

### Ejercicio 8.8 — Avanzado

Explica por qué hay que borrar `WDRF` antes de desactivar el watchdog.

---

## 9. Alimentación y validación del watchdog

### Ejercicio 9.1 — Básico

¿En qué punto exacto se llama a `hal_watchdog_kick()`?

### Ejercicio 9.2 — Avanzado

Refuta: «Alimentarlo desde Timer1 es más fiable porque la interrupción ocurre
cada milisegundo».

### Ejercicio 9.3 — Intermedio

¿Por qué el estado terminal sigue alimentando el watchdog?

### Ejercicio 9.4 — Básico

Nombra los dos entornos especiales de validación.

### Ejercicio 9.5 — Intermedio

Explica la regla de liberar D4 y D8 antes de armar el trigger.

### Ejercicio 9.6 — Práctica

Traza el flujo desde `app_update()` hasta el reset físico cuando se activa el
bloqueo deliberado.

### Ejercicio 9.7 — Avanzado

Los resets se observaron unos 255–260 ms después del periodo configurado.
¿Por qué no implica que el watchdog estuviese mal configurado?

### Ejercicio 9.8 — Avanzado

Se observó `unknown` después de los resets. Separa qué conclusión pasa y cuál
no puede afirmarse sobre `MCUSR`.

---

## 10. Validación eléctrica y física

### Ejercicio 10.1 — Básico

¿Por qué D2 flotante invalida la prueba de desconexión?

### Ejercicio 10.2 — Práctica

Calcula la corriente del pull-up de 10 kΩ cuando el HX711 fuerza LOW a 5 V.

### Ejercicio 10.3 — Intermedio

¿Por qué la resistencia debe permanecer en el lado del Nano de la conexión que
se desconecta?

### Ejercicio 10.4 — Avanzado

Explica qué demuestra y qué no demuestra el pull-up externo.

### Ejercicio 10.5 — Básico

Compara el pulso medido de `82.49783 us` con el requisito `>60 us`.

### Ejercicio 10.6 — Intermedio

¿Por qué un test fake no puede sustituir la captura de `PD_SCK`?

### Ejercicio 10.7 — Práctica

Suma los intentos de la matriz física y verifica el mínimo de 16.

### Ejercicio 10.8 — Avanzado

Una conversión reaparece tras recovery. ¿Por qué eso todavía no demuestra que
el peso sea coherente?

---

## 11. Tests, builds y evidencia

### Ejercicio 11.1 — Básico

Indica suites, tests totales y fallos de `v1.3`.

### Ejercicio 11.2 — Intermedio

¿Qué suite pura prueba la asignación código-política?

### Ejercicio 11.3 — Avanzado

Explica por qué los tests integrales de `app` evitan leer directamente el
estado interno.

### Ejercicio 11.4 — Básico

Indica SRAM y flash del build AVR directo de producción.

### Ejercicio 11.5 — Práctica

Calcula el crecimiento porcentual de flash respecto a `v1.2` usando `+840 B` y
un tamaño previo de `16898 B`.

### Ejercicio 11.6 — Intermedio

¿Qué demuestra compilar los cuatro entornos con warnings como errores?

### Ejercicio 11.7 — Avanzado

Clasifica como test nativo, build, osciloscopio o prueba física integrada:
rollover, uso de SRAM, duración HIGH, ausencia de UART replay.

### Ejercicio 11.8 — Avanzado

Refuta: «307 tests prueban que el watchdog físico y el pull-up funcionan».

---

## 12. EEPROM actual, `update` y CRC

### Ejercicio 12.1 — Básico

¿Qué hace conceptualmente `eeprom_update_*()` antes de programar un byte?

### Ejercicio 12.2 — Intermedio

Explica por qué evitar escrituras idénticas no es wear leveling.

### Ejercicio 12.3 — Práctica

Estima la vida teórica conservadora con 1, 10, 100 y 1000 escrituras diarias.

### Ejercicio 12.4 — Avanzado

Refuta: «Si el registro ocupa 12 bytes, la resistencia es `100000 / 12`».

### Ejercicio 12.5 — Básico

¿Qué detecta el CRC del slot actual?

### Ejercicio 12.6 — Avanzado

¿Por qué el CRC no recupera el registro anterior si se corta la alimentación
mientras se sobrescribe el único slot?

### Ejercicio 12.7 — Práctica

Supón que solo cambia el byte menos significativo del offset en 80% de las
taras. Identifica qué celdas serán más calientes y por qué el desgaste no se
reparte uniformemente por el tamaño del struct.

### Ejercicio 12.8 — Avanzado

Justifica la decisión de no implementar wear leveling en `v1.3` usando patrón
real de escritura, riesgo y roadmap.

---

## 13. Diseño A/B transaccional

### Ejercicio 13.1 — Básico

Enumera los campos mínimos de un slot A/B educativo.

### Ejercicio 13.2 — Intermedio

Describe el orden de escritura y explica por qué la marca final se publica al
último.

### Ejercicio 13.3 — Práctica

Traza un corte después de cada fase: invalidar destino, escribir payload,
escribir CRC, verificar, publicar. Indica qué slot debe cargar el startup.

### Ejercicio 13.4 — Avanzado

¿Por qué no debe invalidarse el slot anterior antes de comprometer el nuevo?

### Ejercicio 13.5 — Intermedio

Si A tiene secuencia 41 válida y B 42 con CRC incorrecto, ¿cuál se carga?

### Ejercicio 13.6 — Avanzado

¿Cuál es el beneficio principal de A/B en este proyecto: duplicar endurance o
conservar el último commit frente a corte? Justifica.

### Ejercicio 13.7 — Práctica

Calcula cuántos bytes consume A/B para tara si cada slot ocupa 16 bytes. Compara
con ocho slots circulares.

### Ejercicio 13.8 — Avanzado

Propón cómo migrar desde el formato de slot único sin interpretar bytes viejos
como un registro A/B válido.

---

## 14. Wear leveling circular

### Ejercicio 14.1 — Básico

Define wear leveling circular y su objetivo.

### Ejercicio 14.2 — Intermedio

Con ocho slots y 80000 commits, estima cuántos recibe cada slot en el caso ideal.

### Ejercicio 14.3 — Avanzado

¿Por qué el contador de secuencia debe almacenarse dentro de cada slot y no en
una única dirección global?

### Ejercicio 14.4 — Práctica

Con secuencias `0xFFFFFFFE`, `0xFFFFFFFF`, `0` y `1`, ordénalas temporalmente
usando comparación modular.

### Ejercicio 14.5 — Intermedio

Al arrancar hay cinco slots válidos, dos corruptos y uno borrado. Describe el
algoritmo de selección.

### Ejercicio 14.6 — Avanzado

¿Qué hipótesis necesita `(int32_t)(a - b) > 0` para comparar secuencias?

### Ejercicio 14.7 — Práctica

Ejecuta el laboratorio, revisa el contador por celda y compara un único slot,
A/B y ocho slots circulares tras el mismo número de commits.

### Ejercicio 14.8 — Avanzado

Decide qué implementarías en `v1.5` entre slot único, A/B y anillo completo si
se añaden umbrales configurables pero siguen cambiándose solo unas veces al año.
Defiende la decisión sin confundir robustez de corte con desgaste.

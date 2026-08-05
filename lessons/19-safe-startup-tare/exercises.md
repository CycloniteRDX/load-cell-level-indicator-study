# Ejercicios — Lección 19

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. En cada escenario distingue el
offset numérico, su validez operacional y su copia persistente. Cuando estudies
un fallo, indica qué estado existía antes, qué candidato se calculó y qué debe
restaurarse. No atribuyas a los tests nativos evidencia que solo aporta el
hardware físico.

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varias piezas.
- **Avanzado**: justificar, predecir o diagnosticar.
- **Práctica**: calcular, diseñar o modificar una copia temporal.

---

## 1. Historia y problema físico

### Ejercicio 1.1 — Básico

Indica el tag de partida, el primer commit posterior y el tag final.

### Ejercicio 1.2 — Básico

¿Cuántos commits contiene el tramo completo contando merges?

### Ejercicio 1.3 — Intermedio

Clasifica los dos primeros commits como firmware, documentación o integración.

### Ejercicio 1.4 — Básico

Describe la secuencia de arranque de `v1.0` que originaba el riesgo.

### Ejercicio 1.5 — Avanzado

Explica por qué una lectura bruta tras un corte no permite deducir a la vez
carga y offset.

### Ejercicio 1.6 — Intermedio

¿Por qué esperar tres segundos no corrige una tara automática con carga estable?

### Ejercicio 1.7 — Práctica

Con lectura bruta `238000`, tara real `170000` y factor `45.5`, calcula el peso
correcto y el peso después de tarar erróneamente a `238000`.

### Ejercicio 1.8 — Avanzado

Formula en una frase el invariante de seguridad central de `v1.1`.

---

## 2. Conceptos y estado de arranque

### Ejercicio 2.1 — Básico

Distingue lectura bruta, tara y calibración.

### Ejercicio 2.2 — Intermedio

¿Por qué calibración y tara deben persistirse por separado?

### Ejercicio 2.3 — Básico

Enumera las dos ramas posibles después de `tare_storage_load()`.

### Ejercicio 2.4 — Avanzado

¿Por qué `tare_available` no puede calcularse con `offset != 0`?

### Ejercicio 2.5 — Intermedio

Explica la diferencia entre `measurement_available` y `tare_available`.

### Ejercicio 2.6 — Básico

¿Qué operación de `v1.0` y qué retardo desaparecen de `app_init()`?

### Ejercicio 2.7 — Práctica

Dibuja pseudocódigo de arranque que nunca mida nivel sin tara válida.

### Ejercicio 2.8 — Avanzado

Refuta: “Si `scale` conserva un offset no nulo, la medición puede continuar”.

---

## 3. Formato del registro

### Ejercicio 3.1 — Básico

Enumera los cuatro campos y tamaños del registro de tara.

### Ejercicio 3.2 — Básico

¿Qué bytes ASCII produce little-endian para el magic `0x45524154`?

### Ejercicio 3.3 — Intermedio

¿Qué funciones cumplen magic y versión y qué no garantizan?

### Ejercicio 3.4 — Avanzado

¿Por qué no se persiste una `struct` mediante una copia directa de memoria?

### Ejercicio 3.5 — Intermedio

Explica por qué todos los `int32_t`, incluido cero, son offsets aceptables.

### Ejercicio 3.6 — Avanzado

¿Qué propiedades comprueban `static_assert` y el `#if` de `INT32_MIN`?

### Ejercicio 3.7 — Práctica

Escribe los cuatro bytes little-endian de `0x12345678`.

### Ejercicio 3.8 — Avanzado

Explica por qué `memcpy` preserva el patrón firmado mejor que basar el formato
en una conversión aritmética fuera de rango.

---

## 4. CRC y decode transaccional

### Ejercicio 4.1 — Básico

Indica valor inicial, polinomio y número de bytes protegidos por el CRC.

### Ejercicio 4.2 — Intermedio

¿Por qué el campo CRC no se incluye en su propio cálculo?

### Ejercicio 4.3 — Avanzado

Refuta: “CRC-16 autentica el registro y evita modificaciones maliciosas”.

### Ejercicio 4.4 — Básico

Enumera el orden de validaciones de `tare_record_decode()`.

### Ejercicio 4.5 — Intermedio

¿Por qué se decodifica primero a una variable local?

### Ejercicio 4.6 — Avanzado

Predice el valor de salida si el llamador la inicializa a `123`, el CRC es
incorrecto y decode devuelve `false`.

### Ejercicio 4.7 — Práctica

Diseña una mutación de un solo byte que deba ser rechazada por CRC sin cambiar
magic ni versión.

### Ejercicio 4.8 — Avanzado

¿Qué demostraría un round-trip encode/decode y qué no demostraría sobre el
vector binario esperado?

---

## 5. Layout y capacidad EEPROM

### Ejercicio 5.1 — Básico

Indica los rangos EEPROM de calibración y tara.

### Ejercicio 5.2 — Intermedio

¿Por qué `TARE_STORAGE_ADDRESS` se expresa usando
`CALIBRATION_RECORD_SIZE`?

### Ejercicio 5.3 — Básico

¿Cuál es la capacidad mínima requerida por ambos registros?

### Ejercicio 5.4 — Avanzado

Explica el underflow que ocurriría al evaluar `capacity - address` cuando
`address > capacity`.

### Ejercicio 5.5 — Intermedio

¿Qué dos condiciones hacen segura la comprobación de espacio?

### Ejercicio 5.6 — Avanzado

¿Cambiar el tamaño de calibración mantendría automáticamente compatibles los
datos antiguos? Justifica.

### Ejercicio 5.7 — Práctica

Para capacidad 20, dirección 12 y tamaño 12, evalúa paso a paso la comprobación.

### Ejercicio 5.8 — Avanzado

Propón una prueba que detecte solapamiento aunque load y save devuelvan `true`.

---

## 6. Load, save y clear

### Ejercicio 6.1 — Básico

Enumera las etapas de `tare_storage_load()`.

### Ejercicio 6.2 — Intermedio

¿Por qué load usa `decoded_offset` local antes de escribir la salida?

### Ejercicio 6.3 — Básico

Enumera las etapas de `tare_storage_save()` posteriores a encode.

### Ejercicio 6.4 — Avanzado

¿Qué error detecta comparar `verified_offset` con `tare_offset` después de un
decode válido?

### Ejercicio 6.5 — Intermedio

¿Por qué read-back no convierte el registro de un slot en tolerante a cortes?

### Ejercicio 6.6 — Básico

¿Qué cuatro bytes modifica `tare_storage_clear()`?

### Ejercicio 6.7 — Avanzado

Explica por qué conservar los otros ocho bytes no permite reutilizar el registro.

### Ejercicio 6.8 — Práctica

Diseña una versión de dos slots a alto nivel, indicando generación y selección.

---

## 7. API y semántica de `scale`

### Ejercicio 7.1 — Básico

Escribe las tres firmas públicas de offset y tara añadidas o modificadas.

### Ejercicio 7.2 — Intermedio

Distingue `scale_set_offset()` y `scale_tare()`.

### Ejercicio 7.3 — Básico

¿Por qué `scale_get_offset()` cambia de `long` a `int32_t`?

### Ejercicio 7.4 — Avanzado

Explica por qué el candidato local hace transaccional el muestreo de tara.

### Ejercicio 7.5 — Intermedio

¿Qué debe devolver `scale_tare()` si falla la muestra 20 de 20?

### Ejercicio 7.6 — Avanzado

¿Por qué una restauración correcta debe producir cero llamadas al fake HX711?

### Ejercicio 7.7 — Práctica

Con offset restaurado `1000` y lectura `1250`, calcula cuentas netas. Con factor
`50`, calcula gramos.

### Ejercicio 7.8 — Avanzado

Refuta: “`scale` debería marcar directamente `tare_available = true`”.

---

## 8. Transacción de aplicación

### Ejercicio 8.1 — Básico

¿Qué tres valores conserva `perform_tare()` antes de empezar?

### Ejercicio 8.2 — Intermedio

Describe el camino de éxito completo de una tara.

### Ejercicio 8.3 — Avanzado

¿Por qué un fallo de muestras no necesita llamar a `scale_set_offset()`?

### Ejercicio 8.4 — Avanzado

¿Por qué un fallo de EEPROM sí necesita rollback explícito?

### Ejercicio 8.5 — Intermedio

¿Qué ocurre con `measurement_available` después de éxito o fallo?

### Ejercicio 8.6 — Básico

¿Para qué se calcula `return_mode` antes de mostrar TARE?

### Ejercicio 8.7 — Práctica

Construye una tabla con estado previo válido/inválido y resultado muestreo/save.

### Ejercicio 8.8 — Avanzado

Explica una divergencia RAM/EEPROM que aparecería sin rollback.

---

## 9. TARE_REQUIRED e indicadores

### Ejercicio 9.1 — Básico

Distingue `TARE_REQUIRED`, `TARE` y `VERY_LOW`.

### Ejercicio 9.2 — Básico

Describe el patrón LED de `TARE_REQUIRED`.

### Ejercicio 9.3 — Intermedio

¿Por qué el modo parpadea pero no es temporal?

### Ejercicio 9.4 — Avanzado

Explica el bug de orden descubierto entre `level_indicator_reset()` y
`operation_indicator_set_mode()`.

### Ejercicio 9.5 — Intermedio

¿Qué debe ocurrir después de terminar un patrón de error si aún falta tara?

### Ejercicio 9.6 — Práctica

Partiendo de LED encendidos en `t=0`, indica su estado en 999, 1000, 1999 y
2000 ms.

### Ejercicio 9.7 — Avanzado

¿Por qué tres LED apagados permanentemente comunicarían peor el estado?

### Ejercicio 9.8 — Avanzado

Propón una regla general de propiedad para dos módulos que comparten salidas.

---

## 10. Botones, consola y comandos

### Ejercicio 10.1 — Básico

¿Qué hacen una pulsación corta y un hold de D4 fuera de calibración?

### Ejercicio 10.2 — Intermedio

¿Por qué la orden serie `t` sigue siendo inmediata?

### Ejercicio 10.3 — Básico

¿Qué hace `z` y qué registro no modifica?

### Ejercicio 10.4 — Intermedio

Compara los efectos inmediatos de `x` y `z` sobre el estado en RAM.

### Ejercicio 10.5 — Avanzado

Describe el fallo que evita `button_suppress_hold_until_release()`.

### Ejercicio 10.6 — Intermedio

¿Por qué marcar `hold_event_reported = true` no deshabilita el botón para
siempre?

### Ejercicio 10.7 — Práctica

Dibuja una secuencia temporal: press, debounce, cancelación, 3 s, release y
nueva pulsación válida.

### Ejercicio 10.8 — Avanzado

¿Por qué `z` se rechaza durante calibración?

---

## 11. Calibración e interacción de estados

### Ejercicio 11.1 — Básico

¿Puede iniciarse calibración desde `TARE_REQUIRED`? ¿Por qué?

### Ejercicio 11.2 — Intermedio

Enumera las condiciones antes de avanzar a la masa de referencia.

### Ejercicio 11.3 — Avanzado

¿Qué estados se restauran si falla el guardado de tara durante calibración?

### Ejercicio 11.4 — Intermedio

¿Qué persiste si se cancela después de confirmar cero?

### Ejercicio 11.5 — Básico

¿Qué ocurre si se cancela antes de confirmar cero desde `TARE_REQUIRED`?

### Ejercicio 11.6 — Avanzado

¿Por qué la tara nueva puede conservarse aunque el factor anterior siga activo?

### Ejercicio 11.7 — Práctica

Construye una tabla para cancelación antes del cero, después del cero y después
de calibración completa.

### Ejercicio 11.8 — Avanzado

Explica por qué se descarta la entrada serie acumulada tras la tara de
calibración.

---

## 12. Tests, build y evidencia

### Ejercicio 12.1 — Básico

¿Cuántas suites y tests tiene `v1.1`?

### Ejercicio 12.2 — Básico

Indica las dos suites nuevas y sus recuentos.

### Ejercicio 12.3 — Intermedio

¿Qué cuatro suites existentes cambian de recuento o contenido?

### Ejercicio 12.4 — Avanzado

¿Por qué `tare_record` no necesita fake de EEPROM?

### Ejercicio 12.5 — Intermedio

¿Qué observa el fake de `tare_storage` además de los bytes finales?

### Ejercicio 12.6 — Avanzado

¿Qué no demuestran los 225 tests sobre cortes reales de alimentación?

### Ejercicio 12.7 — Práctica

Suma los diez recuentos de suites y comprueba el total.

### Ejercicio 12.8 — Avanzado

Clasifica estas evidencias: test nativo, build AVR, cifra de memoria y prueba de
corte con carga.

---

## 13. Release, límites y diagnóstico

### Ejercicio 13.1 — Básico

Indica SRAM y Flash de producción en `v1.1`.

### Ejercicio 13.2 — Intermedio

Calcula el incremento respecto a `v1.0`.

### Ejercicio 13.3 — Básico

Enumera cuatro escenarios de validación física.

### Ejercicio 13.4 — Avanzado

¿Qué demuestra específicamente el corte con carga presente?

### Ejercicio 13.5 — Intermedio

Explica la actualización inicial desde `v1.0` sin recalibrar necesariamente.

### Ejercicio 13.6 — Avanzado

Compara las notas que descartaban `z` como requisito con la release que sí lo
incluye.

### Ejercicio 13.7 — Intermedio

¿Por qué debe conservarse la frase duplicada de `app.cpp` en una copia
equivalente?

### Ejercicio 13.8 — Práctica

Diseña un checklist de aceptación que separe codec, almacenamiento, integración,
build y hardware.

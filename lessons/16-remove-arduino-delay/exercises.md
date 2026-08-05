# Ejercicios — Lección 16

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. En los ejercicios temporales,
escribe siempre valor inicial, valor actual, resta modular y condición. Cuando
se pregunte si algo es bloqueante, separa el superloop de las interrupciones.

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varias piezas.
- **Avanzado**: justificar, predecir o diagnosticar.
- **Práctica**: calcular, diseñar o modificar una copia temporal.

---

## 1. Historia, alcance y commits

### Ejercicio 1.1 — Básico

Indica el tag inicial, el primer commit del tramo, el commit de estrategia y el
tag final.

### Ejercicio 1.2 — Básico

Enumera los siete commits en orden y clasifica cada uno.

### Ejercicio 1.3 — Intermedio

¿Por qué `f6d2afe` forma parte de la lección aunque no cambie el ejecutable?

### Ejercicio 1.4 — Avanzado

Explica qué corrige `f6d2afe` en las notas UART y qué defecto editorial menor
permanece.

### Ejercicio 1.5 — Intermedio

¿Por qué conviene escribir estrategia y no objetivos antes de implementar?

### Ejercicio 1.6 — Básico

¿Cuántos commits son de implementación, test, refactor, documentación y merge?

### Ejercicio 1.7 — Avanzado

Explica la relación entre los dos padres del merge `a20ab4f`.

### Ejercicio 1.8 — Práctica

Construye una tabla con commit, archivos principales y evidencia aportada.

---

## 2. Problema y arquitectura

### Ejercicio 2.1 — Básico

¿Qué tres llamadas directas a Arduino quedaban en `app.cpp`?

### Ejercicio 2.2 — Intermedio

Relaciona debounce, HX711 y esperas largas con su mecanismo temporal en
`v0.14`.

### Ejercicio 2.3 — Básico

Dibuja la ruta desde `app.cpp` hasta Timer1 después de la migración.

### Ejercicio 2.4 — Intermedio

¿Qué componente cambia entre producción y `native_time_delay`?

### Ejercicio 2.5 — Avanzado

¿Por qué `hal_time_delay.c` no debería incluir registros AVR?

### Ejercicio 2.6 — Intermedio

Explica por qué `hal_time_delay_ms()` es política común y no un backend físico.

### Ejercicio 2.7 — Avanzado

¿Qué acoplamiento reaparecería si `app.cpp` llamase directamente a una función
`timer1_delay_ms()`?

### Ejercicio 2.8 — Práctica

Clasifica por capa: interpretar `t`, esperar 3000 ms, leer el contador, atender
Compare Match A y configurar `OCR1A`.

---

## 3. API, tipos y caso cero

### Ejercicio 3.1 — Básico

Escribe la declaración exacta de la nueva API.

### Ejercicio 3.2 — Intermedio

Explica `void`, `uint32_t` y el nombre del parámetro.

### Ejercicio 3.3 — Intermedio

¿Qué aporta el sufijo `UL` en `1000UL`?

### Ejercicio 3.4 — Avanzado

¿Por qué la cabecera usa `extern "C"` cuando el llamador puede ser C++?

### Ejercicio 3.5 — Básico

¿Qué comportamiento define una petición de cero milisegundos?

### Ejercicio 3.6 — Avanzado

¿Por qué el retorno temprano es útil además de ahorrar una lectura?

### Ejercicio 3.7 — Intermedio

Describe duración de almacenamiento y mutabilidad de `start_time`.

### Ejercicio 3.8 — Práctica

Predice cuántas veces se consulta el fake al llamar a
`hal_time_delay_ms(0UL)` y qué valor queda preparado.

---

## 4. Espera ocupada, ISR y atomicidad

### Ejercicio 4.1 — Básico

¿Qué es una espera ocupada?

### Ejercicio 4.2 — Intermedio

Enumera las operaciones que ejecuta cada iteración del `while`.

### Ejercicio 4.3 — Básico

¿Qué parte del programa queda bloqueada y qué partes pueden seguir ejecutándose?

### Ejercicio 4.4 — Avanzado

Explica por qué deshabilitar interrupciones alrededor de todo el bucle causaría
un bloqueo infinito.

### Ejercicio 4.5 — Intermedio

¿Por qué una lectura de `elapsed_milliseconds` necesita protección en AVR?

### Ejercicio 4.6 — Avanzado

¿Por qué `volatile` no basta para esa lectura?

### Ejercicio 4.7 — Avanzado

Compara “muchas regiones críticas breves” con “una región crítica de tres
segundos”.

### Ejercicio 4.8 — Práctica

Dibuja una secuencia donde el superloop espera, Timer1 incrementa el contador y
USART recibe dos bytes.

---

## 5. Resta unsigned, rollover y deadline

### Ejercicio 5.1 — Básico

Escribe la expresión usada para calcular tiempo transcurrido.

### Ejercicio 5.2 — Intermedio

¿Por qué no se compara simplemente `current_time >= start_time + duration`?

### Ejercicio 5.3 — Práctica

Calcula la resta modular para inicio `UINT32_MAX - 1` y valores actuales
`UINT32_MAX`, 0 y 1.

### Ejercicio 5.4 — Básico

¿Por qué la condición del bucle usa `< milliseconds`?

### Ejercicio 5.5 — Avanzado

Predice el efecto de sustituir `<` por `<=` en una espera de 1 ms.

### Ejercicio 5.6 — Intermedio

¿Por qué es correcto terminar en 106 si el inicio es 100 y la duración es 5?

### Ejercicio 5.7 — Avanzado

Explica qué requisito del algoritmo satisface un reloj que repite varias veces
el mismo valor.

### Ejercicio 5.8 — Práctica

Simula una espera de 4 ms con inicio 250 y pasos de 2 ms. Indica lecturas y
valor final.

---

## 6. Resolución, rango y precondiciones

### Ejercicio 6.1 — Básico

¿Cuál es la resolución del contador usado por `delay_ms()`?

### Ejercicio 6.2 — Intermedio

Explica por qué una espera de 1 ms puede tener incertidumbre inferior a un tick
respecto al tiempo de pared.

### Ejercicio 6.3 — Práctica

Convierte `2^32` milisegundos a días.

### Ejercicio 6.4 — Avanzado

¿Por qué quepan casi 49,71 días en el tipo no hace recomendable esa espera?

### Ejercicio 6.5 — Básico

Enumera cuatro contextos en los que no debe hacerse una espera no nula.

### Ejercicio 6.6 — Avanzado

Explica el deadlock de llamar a la función desde una ISR AVR normal.

### Ejercicio 6.7 — Intermedio

¿Qué ocurriría con un backend cuyo `hal_time_millis()` siempre devolviese 42?

### Ejercicio 6.8 — Práctica

Propón una precondición verificable en revisión de código para cada llamada de
producción actual.

---

## 7. Milisegundos, microsegundos y timers

### Ejercicio 7.1 — Básico

Compara el mecanismo de `hal_time_delay_ms()` con `hal_time_delay_us()`.

### Ejercicio 7.2 — Intermedio

¿Cuál de las dos depende de la ISR de Timer1 para avanzar?

### Ejercicio 7.3 — Avanzado

¿Cómo puede una ISR alargar una espera basada en `_delay_loop_2()`?

### Ejercicio 7.4 — Práctica

Elige la API adecuada para 2 µs, 500 µs, 1 s y un blink no bloqueante.

### Ejercicio 7.5 — Básico

¿Qué timer usaba la aplicación mediante Arduino `delay()` y cuál usa ahora?

### Ejercicio 7.6 — Intermedio

¿Por qué Timer0 puede seguir configurado después de la migración?

### Ejercicio 7.7 — Avanzado

Corrige la frase: “`v0.15` elimina Timer0 del firmware”.

### Ejercicio 7.8 — Práctica

Haz una tabla con escala, fuente, coste de CPU, resolución y uso actual para las
dos esperas del proyecto.

---

## 8. Migración y comportamiento de aplicación

### Ejercicio 8.1 — Básico

¿En qué tres lugares se usa la nueva función?

### Ejercicio 8.2 — Intermedio

¿Por qué los dos bucles de 1 s siguen siendo infinitos?

### Ejercicio 8.3 — Avanzado

¿Qué cambio de producto se habría introducido al añadir reintentos del HX711?

### Ejercicio 8.4 — Básico

Ordena las etapas del arranque alrededor de la espera de 3 s.

### Ejercicio 8.5 — Intermedio

¿Qué ocurre con un botón pulsado durante la espera inicial?

### Ejercicio 8.6 — Intermedio

¿Qué ocurre con un byte USART recibido durante la misma espera?

### Ejercicio 8.7 — Avanzado

Explica por qué recibir un comando no implica que se ejecute después.

### Ejercicio 8.8 — Práctica

Diseña una prueba física que distinga recepción USART durante la espera de
ejecución posterior del comando.

---

## 9. Dependencias Arduino y portabilidad

### Ejercicio 9.1 — Básico

¿Qué include desaparece de `app.cpp`?

### Ejercicio 9.2 — Intermedio

Enumera cinco APIs Arduino que `app.cpp` ya no usa.

### Ejercicio 9.3 — Básico

¿Qué archivo de producción continúa incluyendo `Arduino.h`?

### Ejercicio 9.4 — Intermedio

¿Qué responsabilidades conserva el Arduino Core en `v0.15`?

### Ejercicio 9.5 — Avanzado

¿Por qué `app.cpp` puede seguir siendo C++ sin depender de Arduino?

### Ejercicio 9.6 — Intermedio

¿Por qué conservar backends Arduino en el árbol no significa que se enlacen?

### Ejercicio 9.7 — Avanzado

Explica cómo `v0.15` reduce el trabajo necesario para el punto de entrada
bare-metal siguiente.

### Ejercicio 9.8 — Práctica

Propón dos búsquedas `rg` para auditar dependencias Arduino reales en aplicación
y en todo `src/`.

---

## 10. Fake temporal y estado `static`

### Ejercicio 10.1 — Básico

¿Qué función productiva sustituye el fake?

### Ejercicio 10.2 — Básico

Resume la función de las seis variables `static` del fake.

### Ejercicio 10.3 — Intermedio

¿Qué diferencia existe entre `last_returned_time` y `current_time` tras una
lectura?

### Ejercicio 10.4 — Práctica

Con inicio 10, paso 2 y dos lecturas por valor, escribe las primeras seis
devoluciones.

### Ejercicio 10.5 — Intermedio

¿Por qué `reads_per_time_value == 0` se normaliza a uno?

### Ejercicio 10.6 — Avanzado

¿Qué ocurriría si un test configurase `time_step == 0` y llamase a una espera
no nula?

### Ejercicio 10.7 — Intermedio

¿Por qué `setUp()` debe reiniciar el fake antes de cada test?

### Ejercicio 10.8 — Práctica

Diseña una extensión del fake que permita entregar una secuencia arbitraria sin
cambiar la interfaz productiva.

---

## 11. Lectura de los seis tests

### Ejercicio 11.1 — Básico

¿Qué dos asserts realiza el test de cero?

### Ejercicio 11.2 — Práctica

Explica por qué la espera de 1 ms desde 100 realiza dos lecturas.

### Ejercicio 11.3 — Práctica

Explica por qué repetir cada valor tres veces produce cuatro lecturas para una
espera de 1 ms.

### Ejercicio 11.4 — Práctica

Enumera las seis lecturas de la espera de 5 ms desde 100.

### Ejercicio 11.5 — Avanzado

¿Qué mutación concreta detectaría el test de deadline exacto si se usase `<=`?

### Ejercicio 11.6 — Avanzado

¿Qué propiedad distinta cubre el test de salto de 3 ms?

### Ejercicio 11.7 — Práctica

Reconstruye las cuatro lecturas del test de rollover.

### Ejercicio 11.8 — Intermedio

¿Por qué estos tests no miden segundos reales del reloj del PC?

---

## 12. PlatformIO, regresión y memoria

### Ejercicio 12.1 — Básico

¿Qué hace `test_build_src = yes`?

### Ejercicio 12.2 — Intermedio

Explica el orden `-<*>` seguido de `+<hal_time_delay.c>`.

### Ejercicio 12.3 — Avanzado

¿Qué error de enlazado aparecería si la suite incluyese también
`hal_time_avr.c` sin stubs de AVR?

### Ejercicio 12.4 — Básico

Enumera las ocho suites y suma sus casos.

### Ejercicio 12.5 — Intermedio

¿Por qué ejecutar las siete suites anteriores es relevante para este refactor?

### Ejercicio 12.6 — Básico

Compara SRAM y Flash de `v0.14` y `v0.15`.

### Ejercicio 12.7 — Avanzado

¿Por qué no se debe sumar la memoria `static` del fake a la SRAM del Nano?

### Ejercicio 12.8 — Práctica

Escribe los comandos PlatformIO para ejecutar solo la suite nueva, toda la
regresión y el build Nano.

---

## 13. Síntesis, diagnóstico y evolución

### Ejercicio 13.1 — Avanzado

Diagnostica una placa que se queda para siempre en la primera espera de 3 s y
cuya USART todavía recibe bytes.

### Ejercicio 13.2 — Avanzado

Diagnostica el caso opuesto: el contador avanza, pero la aplicación no muestrea
botones durante la espera.

### Ejercicio 13.3 — Práctica

Escribe pseudocódigo de una cuenta atrás no bloqueante con deadline.

### Ejercicio 13.4 — Avanzado

Enumera tres cambios de comportamiento que exigiría probar esa cuenta atrás.

### Ejercicio 13.5 — Intermedio

¿Qué diferencia hay entre “el algoritmo soporta rollover” y “el hardware fue
validado durante 49 días”?

### Ejercicio 13.6 — Práctica

Diseña una checklist de revisión para cualquier futura llamada a
`hal_time_delay_ms()`.

### Ejercicio 13.7 — Avanzado

Resume en tres frases qué elimina `v0.15`, qué conserva y qué prepara.

### Ejercicio 13.8 — Práctica

Explica la lección completa a otra persona usando solo las palabras contrato,
backend, contador modular, busy wait, fake y punto de entrada.

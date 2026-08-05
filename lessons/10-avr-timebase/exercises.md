# Ejercicios — Lección 10

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. En los cálculos temporales escribe
siempre unidades y distingue frecuencia, periodo, cuentas y valor de TOP.

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varias piezas del diseño.
- **Avanzado**: justificar, predecir o diagnosticar.
- **Práctica**: calcular, experimentar o modificar una copia temporal.

---

## 1. Historia y alcance

### Ejercicio 1.1 — Básico

Indica el tag inicial, el primer commit y el tag final de la etapa.

### Ejercicio 1.2 — Básico

Enumera los diez commits de la etapa en orden y resume cada papel.

### Ejercicio 1.3 — Intermedio

¿Qué dos operaciones delegaba `hal_time_arduino.cpp` en Arduino antes de
`v0.9`?

### Ejercicio 1.4 — Intermedio

¿Qué mecanismos implementan esas dos operaciones en el backend AVR final?

### Ejercicio 1.5 — Avanzado

Explica por qué `v0.9` no es todavía firmware bare metal completo.

### Ejercicio 1.6 — Intermedio

¿Qué puede probarse y qué no puede inferirse sobre los commits de revert y
reapply documentales?

### Ejercicio 1.7 — Avanzado

¿Por qué es valioso que no cambien los periodos de debounce, blink o timeout?

### Ejercicio 1.8 — Básico

Indica el primer commit de la siguiente etapa y su objetivo principal.

---

## 2. Arquitectura e inicialización

### Ejercicio 2.1 — Básico

Enumera las tres operaciones publicadas por `hal_time.h` en `v0.9`.

### Ejercicio 2.2 — Intermedio

¿Por qué fue necesario añadir `hal_time_init()` si ya existían las otras dos
operaciones?

### Ejercicio 2.3 — Intermedio

¿Por qué la implementación Arduino de `hal_time_init()` tiene un cuerpo vacío?

### Ejercicio 2.4 — Avanzado

Explica por qué una función vacía puede seguir siendo una parte útil y correcta
del contrato.

### Ejercicio 2.5 — Intermedio

¿Por qué `app_init()` llama a la HAL temporal antes de botones e indicadores?

### Ejercicio 2.6 — Avanzado

¿Qué acoplamiento aparecería si `app.cpp` configurase `TCCR1B` directamente?

### Ejercicio 2.7 — Intermedio

Dibuja el recorrido de `hal_time_millis()` antes y después de la migración.

### Ejercicio 2.8 — Avanzado

¿Qué demuestra que los consumidores no necesitasen cambiar su API?

---

## 3. Frecuencia, prescaler y compare

### Ejercicio 3.1 — Básico

Convierte 16 MHz a ciclos por segundo y calcula la duración ideal de un ciclo.

### Ejercicio 3.2 — Intermedio

Calcula la frecuencia de Timer1 y la duración de su tick con prescaler 64.

### Ejercicio 3.3 — Intermedio

Calcula cuántos ticks forman 1 ms.

### Ejercicio 3.4 — Intermedio

Justifica por qué `OCR1A` vale 249 y no 250.

### Ejercicio 3.5 — Avanzado

¿Qué periodo produciría `OCR1A = 250` con la misma configuración?

### Ejercicio 3.6 — Práctica

Calcula el `OCR1A` ideal para 2 ms y para 10 ms con prescaler 64.

### Ejercicio 3.7 — Avanzado

¿Por qué una división aritméticamente exacta no garantiza tiempo físico
perfecto?

### Ejercicio 3.8 — Práctica

Para prescalers 1, 8, 64, 256 y 1024, calcula si 1 ms puede representarse con
cuentas enteras y un TOP de 16 bits a 16 MHz.

---

## 4. CTC y registros Timer1

### Ejercicio 4.1 — Básico

Explica en tus palabras qué significa CTC.

### Ejercicio 4.2 — Intermedio

Enumera la función de `TCCR1A`, `TCCR1B`, `TCNT1`, `OCR1A`, `TIMSK1` y `TIFR1`.

### Ejercicio 4.3 — Intermedio

¿Por qué poner `TCCR1B = 0U` detiene Timer1 durante la configuración?

### Ejercicio 4.4 — Intermedio

Calcula el valor binario de `TCCR1B` si `WGM12`, `CS11` y `CS10` ocupan los bits
3, 1 y 0 respectivamente.

### Ejercicio 4.5 — Avanzado

¿Por qué se escribe `TIMSK1 = _BV(OCIE1A)` en vez de usar OR con su valor
anterior?

### Ejercicio 4.6 — Intermedio

¿Por qué `TIFR1 = _BV(OCF1A)` limpia un flag aunque se escriba un uno?

### Ejercicio 4.7 — Avanzado

¿Qué problema evita limpiar un flag pendiente antes de habilitar la fuente?

### Ejercicio 4.8 — Práctica

Reconstruye en una tabla el valor relevante de cada registro después de
`hal_time_init()`.

---

## 5. Interrupción y concurrencia

### Ejercicio 5.1 — Básico

¿Qué representa `TIMER1_COMPA_vect`?

### Ejercicio 5.2 — Intermedio

Resume la secuencia desde el compare match hasta el retorno al flujo principal.

### Ejercicio 5.3 — Intermedio

¿Por qué la ISR solo incrementa una variable?

### Ejercicio 5.4 — Avanzado

Enumera cinco operaciones que no deberían añadirse a esta ISR y justifica dos.

### Ejercicio 5.5 — Intermedio

Distingue la habilitación local `OCIE1A` de la habilitación global del bit I.

### Ejercicio 5.6 — Avanzado

¿Qué sucede con un compare match si la región crítica del HX711 dura menos de
1 ms y las interrupciones se restauran después?

### Ejercicio 5.7 — Avanzado

¿Por qué una región crítica de varios milisegundos puede hacer perder tiempo
software aunque Timer1 siga comparando?

### Ejercicio 5.8 — Práctica

Diseña una medición con un pin de diagnóstico para estimar la duración de la
ISR sin escribir Serial dentro de ella.

---

## 6. `static`, `volatile` y atomicidad

### Ejercicio 6.1 — Básico

Descompón `static volatile uint32_t elapsed_milliseconds` palabra por palabra.

### Ejercicio 6.2 — Intermedio

¿Por qué `volatile` es necesario para la variable compartida con la ISR?

### Ejercicio 6.3 — Avanzado

Enumera cuatro garantías que `volatile` no proporciona.

### Ejercicio 6.4 — Intermedio

¿Por qué un ATmega328P no puede leer un `uint32_t` en una sola operación natural?

### Ejercicio 6.5 — Avanzado

Usa la transición `0x0000FFFF → 0x00010000` para construir una lectura rasgada
posible.

### Ejercicio 6.6 — Intermedio

¿Por qué `current_time` ya no necesita ser `volatile`?

### Ejercicio 6.7 — Avanzado

¿Por qué se restaura `previous_state` en vez de ejecutar siempre `sei()`?

### Ejercicio 6.8 — Práctica

Propón un método alternativo de lectura coherente sin deshabilitar interrupciones
y compara su complejidad con la solución histórica.

---

## 7. Rollover y consumidores

### Ejercicio 7.1 — Básico

Calcula cuánto tarda aproximadamente un contador de milisegundos `uint32_t` en
desbordar.

### Ejercicio 7.2 — Intermedio

Calcula `now - previous` para `previous = 0xFFFFFFF0` y `now = 0x00000010`.

### Ejercicio 7.3 — Avanzado

¿Por qué la resta no signada es preferible a `now >= previous + interval`?

### Ejercicio 7.4 — Intermedio

Enumera los cinco módulos de producción que consumen `hal_time_millis()` y su
uso.

### Ejercicio 7.5 — Avanzado

¿Qué condición debe cumplir el intervalo para interpretar sin ambigüedad la
distancia modular?

### Ejercicio 7.6 — Intermedio

¿Por qué el backend no debe reiniciar el contador antes del rollover?

### Ejercicio 7.7 — Avanzado

Un parpadeo falla tras el rollover, pero los botones no. ¿Dónde buscarías
primero y por qué?

### Ejercicio 7.8 — Práctica

Escribe un programa native mínimo que atraviese el rollover y compruebe tres
intervalos mediante resta `uint32_t`.

---

## 8. Bucle de microsegundos

### Ejercicio 8.1 — Básico

¿Qué cabecera proporciona `_delay_loop_2()` y qué anchura tiene su contador?

### Ejercicio 8.2 — Intermedio

Calcula cuántas iteraciones corresponden a 1, 2 y 70 us a 16 MHz.

### Ejercicio 8.3 — Intermedio

¿Qué significa que cada iteración consuma cuatro ciclos?

### Ejercicio 8.4 — Avanzado

¿Por qué la duración real puede ser ligeramente mayor que la duración calculada
del cuerpo del bucle?

### Ejercicio 8.5 — Avanzado

Explica por qué `_delay_loop_2(0)` tarda aproximadamente 16,384 ms a 16 MHz.

### Ejercicio 8.6 — Intermedio

¿Cómo evita `hal_time_delay_us(0)` ese comportamiento especial?

### Ejercicio 8.7 — Avanzado

¿Por qué una espera ocupada es aceptable para el reloj HX711 y no para un
parpadeo de 500 ms?

### Ejercicio 8.8 — Práctica

Diseña una prueba con analizador lógico para comparar peticiones de 1, 2 y 70 us.

---

## 9. Bloques y preprocesador

### Ejercicio 9.1 — Intermedio

Calcula `HAL_TIME_DELAY_MAX_CHUNK_US`.

### Ejercicio 9.2 — Intermedio

Descompón una petición de 16 384 us en bloques e iteraciones.

### Ejercicio 9.3 — Avanzado

Descompón una petición de 65 535 us y comprueba la suma.

### Ejercicio 9.4 — Avanzado

¿Por qué se convierte `chunk_us` a `uint32_t` antes de multiplicar?

### Ejercicio 9.5 — Básico

¿Qué hace `#ifndef F_CPU` y cuándo se evalúa?

### Ejercicio 9.6 — Intermedio

Enumera las cuatro familias de comprobaciones de frecuencia/tamaño del backend.

### Ejercicio 9.7 — Avanzado

¿Por qué conservar checks aparentemente redundantes bajo el guard de 16 MHz?

### Ejercicio 9.8 — Práctica

Predice qué `#error` debería aparecer al compilar sin `F_CPU`, con 8 MHz y con
una frecuencia no divisible en ciclos enteros por microsegundo.

---

## 10. Coexistencia, propiedad y build

### Ejercicio 10.1 — Intermedio

Separa los servicios temporales que pertenecen a Timer1 de los que aún dependen
de Timer0/Arduino.

### Ejercicio 10.2 — Básico

Enumera las tres llamadas directas a `delay()` que permanecen en `app.cpp`.

### Ejercicio 10.3 — Avanzado

¿Por qué no se eliminan esas llamadas dentro de la misma etapa?

### Ejercicio 10.4 — Intermedio

Enumera cinco funciones o bibliotecas que entrarían en conflicto con la
propiedad de Timer1.

### Ejercicio 10.5 — Avanzado

¿Por qué usar D9 como GPIO ordinario no implica necesariamente un conflicto,
pero usar su PWM Arduino sí?

### Ejercicio 10.6 — Intermedio

Explica cómo `build_src_filter` selecciona los backends activos.

### Ejercicio 10.7 — Avanzado

Predice los dos errores de linker al incluir ambos backends o excluir ambos.

### Ejercicio 10.8 — Intermedio

¿Por qué los tests native no compilan `hal_time_avr.c`?

---

## 11. Validación y memoria

### Ejercicio 11.1 — Básico

Indica cuántos tests pasan en cada suite y el total.

### Ejercicio 11.2 — Intermedio

¿Qué aporta la regresión native a esta migración?

### Ejercicio 11.3 — Avanzado

Enumera cinco propiedades del backend que los tests native no prueban.

### Ejercicio 11.4 — Intermedio

¿Qué errores puede detectar el build AVR que no detecta el compilador native?

### Ejercicio 11.5 — Avanzado

¿Qué demuestra la validación física y qué afirmación de precisión no permite?

### Ejercicio 11.6 — Intermedio

Calcula el cambio de RAM y flash entre `v0.8` y `v0.9`.

### Ejercicio 11.7 — Avanzado

Relaciona el incremento exacto de SRAM con una declaración del backend.

### Ejercicio 11.8 — Práctica

Diseña una matriz que asigne cada riesgo a native, build, osciloscopio o prueba
funcional física.

---

## 12. Diagnóstico y alternativas

### Ejercicio 12.1 — Avanzado

El tiempo avanza ocho veces más lento. Enumera tres causas concretas a revisar.

### Ejercicio 12.2 — Avanzado

El contador permanece en cero. Propón una secuencia de diagnóstico desde la
llamada de inicialización hasta el bit global I.

### Ejercicio 12.3 — Avanzado

Los timeouts HX711 aumentan tras el cambio. Separa las comprobaciones del camino
de milisegundos y del camino de microsegundos.

### Ejercicio 12.4 — Intermedio

Compara usar Timer0, Timer1 y Timer2 para esta etapa.

### Ejercicio 12.5 — Avanzado

¿Qué ventajas y costes tendría leer directamente `TCNT1` en lugar de mantener
un tick ISR de 1 ms?

### Ejercicio 12.6 — Avanzado

¿Por qué un scheduler completo no era una sustitución proporcional para esta
HAL?

### Ejercicio 12.7 — Intermedio

¿Qué limitación del reloj físico no puede corregirse únicamente cambiando
`volatile` o la región crítica?

### Ejercicio 12.8 — Práctica

Propón cómo portarías la interfaz a un STM32 sin cambiar los consumidores.

---

## 13. Integración y siguiente etapa

### Ejercicio 13.1 — Intermedio

Recorre una actualización de debounce desde Timer1 hasta la decisión del botón.

### Ejercicio 13.2 — Intermedio

Recorre un pulso de reloj del HX711 desde el driver hasta `_delay_loop_2()`.

### Ejercicio 13.3 — Avanzado

¿Por qué la ISR puede quedar pendiente durante la lectura HX711 sin alargar el
pulse high, y qué límite temporal debe respetarse?

### Ejercicio 13.4 — Avanzado

Explica la diferencia entre comportamiento conservado y mecanismo sustituido
usando un indicador como ejemplo.

### Ejercicio 13.5 — Práctica

Diseña una práctica segura para observar un evento de 1 s derivado del contador
sin modificar Timer1 desde otro módulo.

### Ejercicio 13.6 — Intermedio

Enumera seis criterios que justifican que `v0.9` esté terminado.

### Ejercicio 13.7 — Avanzado

¿Por qué la siguiente etapa añade tests de `scale` antes de migrar EEPROM o
Serial?

### Ejercicio 13.8 — Práctica

Escribe un resumen técnico de diez líneas que distinga Timer1, ISR, contador,
lectura atómica, rollover y busy loop.

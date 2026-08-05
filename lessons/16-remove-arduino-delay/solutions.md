# Soluciones — Lección 16

## 1. Historia, alcance y commits

### Solución 1.1

El tag inicial es `v0.14-direct-avr-uart`; el primer commit es `f6d2afe`; la
estrategia comienza en `90a01ba`; y el tag final es
`v0.15-remove-arduino-delay`, sobre `a20ab4f`.

### Solución 1.2

`f6d2afe` corrige documentación; `90a01ba` diseña la retirada; `bd26d8d`
implementa la API; `42904f6` añade tests; `6bdd881` refactoriza la aplicación;
`407c156` documenta validación; y `a20ab4f` integra la rama mediante merge.

### Solución 1.3

Es el primer descendiente de `v0.14` y forma parte del camino real hasta
`v0.15`. Ocultarlo haría que la lección describiese una historia idealizada en
vez del historial que Git conserva.

### Solución 1.4

El commit elimina dos aperturas de bloque que absorbían las secciones siguientes
de las notas UART y completa datos de memoria. Como detalle residual, los textos
`37. Link-time validation` y `39. Memory usage` quedan sin `##`, por lo que ya no
rompen el resto pero tampoco renderizan como encabezados Markdown.

### Solución 1.5

La estrategia fija alcance, contrato, casos límite, pruebas y no objetivos. Así
se puede revisar la decisión antes de mezclarla con detalles de código y se
evita convertir un cambio de dependencia en un rediseño accidental.

### Solución 1.6

Hay un commit de implementación, uno de test, uno de refactor, tres documentales
si contamos diseño y validación dentro de documentación, y un merge. En una
clasificación más fina: corrección documental, diseño, feature, test, refactor,
validación documental y merge.

### Solución 1.7

El primer padre es `f6d2afe`, estado de `main` antes de integrar la feature. El
segundo es `407c156`, punta de la rama que desciende del mismo commit e incluye
estrategia, implementación, tests, migración y validación.

### Solución 1.8

Una tabla válida relacionaría `f6d2afe` con tres notas corregidas; `90a01ba` con
`remove-arduino-delay-notes.md`; `bd26d8d` con `hal_time.h` y
`hal_time_delay.c`; `42904f6` con PlatformIO y `test_time_delay`; `6bdd881` con
`app.cpp`; `407c156` con notas finales y seed; y `a20ab4f` con la integración.

---

## 2. Problema y arquitectura

### Solución 2.1

Dos `delay(1000)` dentro de bucles fatales y un `delay(3000)` antes de la tara
automática.

### Solución 2.2

Debounce e indicadores consultaban `hal_time_millis()` sobre Timer1. El HX711
usaba `hal_time_delay_us()` con un bucle AVR por ciclos. Las esperas largas aún
usaban Arduino `delay()` y su infraestructura temporal asociada a Timer0.

### Solución 2.3

`app.cpp -> hal_time_delay_ms() -> hal_time_millis() -> hal_time_avr.c ->
Timer1/ISR`. La cabecera `hal_time.h` define la frontera pública entre las dos
primeras capas.

### Solución 2.4

Cambia el proveedor de `hal_time_millis()`: en producción es
`hal_time_avr.c`; en la suite es `fake_hal_time.c`. `hal_time_delay.c` es la
misma unidad real en ambos ejecutables.

### Solución 2.5

Porque su algoritmo solo necesita tiempo transcurrido. Incluir `OCR1A`, `TCCR1B`
o una ISR lo acoplaría al ATmega328P, impediría enlazar el fake sencillo y
duplicaría responsabilidades del backend.

### Solución 2.6

Define cómo esperar usando una fuente pública, no cómo producir ticks físicos.
Los backends configuran o simulan el reloj; la política común interpreta las
lecturas y decide cuándo retornar.

### Solución 2.7

La aplicación conocería Timer1 y, por tanto, el microcontrolador y periférico
concretos. Cambiar a otro timer, a otro MCU o a un fake obligaría a modificar la
lógica de aplicación.

### Solución 2.8

Interpretar `t`: aplicación. Esperar 3000 ms: política común de tiempo. Leer el
contador: contrato y backend temporal. Atender Compare Match A y configurar
`OCR1A`: backend AVR.

---

## 3. API, tipos y caso cero

### Solución 3.1

```c
void hal_time_delay_ms(
    uint32_t milliseconds
);
```

### Solución 3.2

`void` indica que no devuelve resultado. `uint32_t` es un entero unsigned de
exactamente 32 bits. `milliseconds` expresa tanto la magnitud como la unidad del
argumento, reduciendo ambigüedad.

### Solución 3.3

Declara el literal como `unsigned long`. En el AVR objetivo ese tipo tiene 32
bits y evita que un literal pensado como duración se trate como `int` de 16
bits. La conversión al parámetro queda alineada con la intención.

### Solución 3.4

C++ aplica name mangling y C no. `extern "C"` dice al compilador C++ que use el
linkage de C, de modo que la llamada de `app.cpp` encuentre el símbolo generado
por `hal_time_delay.c`.

### Solución 3.5

Debe volver inmediatamente sin leer `hal_time_millis()`. El fake conserva cero
lecturas y su siguiente valor sin cambios.

### Solución 3.6

Hace que el caso cero no dependa de un reloj inicializado o capaz de avanzar y
define una propiedad observable. También evita entrar en una región crítica
solo para descubrir que no había que esperar.

### Solución 3.7

`start_time` tiene duración automática: nace al ejecutar la función y desaparece
al retornar. Es `const`, así que la función no puede reasignarlo, aunque el reloj
global siga cambiando.

### Solución 3.8

Se realizan cero consultas. Si el fake se configuró con 100, el siguiente valor
sigue siendo 100 porque nunca se ejecutó `hal_time_millis()`.

---

## 4. Espera ocupada, ISR y atomicidad

### Solución 4.1

Es un bucle que consulta repetidamente una condición hasta que cambia. No cede
el flujo principal ni duerme la CPU; consume ciclos durante toda la espera.

### Solución 4.2

Llama a `hal_time_millis()`, obtiene una copia atómica, resta `start_time`,
convierte o interpreta el resultado como `uint32_t`, compara con la duración y
salta al inicio mientras sea menor.

### Solución 4.3

Quedan bloqueados el llamador y el superloop: no hay `app_update()`, botones ni
transiciones de aplicación. Pueden seguir ejecutándose ISR habilitadas, entre
ellas Timer1 y recepción USART.

### Solución 4.4

La duración depende de que `TIMER1_COMPA_vect` incremente el contador. Si se
impide esa ISR durante todo el `while`, todas las lecturas entregan el mismo
valor y la condición permanece verdadera para siempre.

### Solución 4.5

La CPU mueve ocho bits por acceso y el objeto tiene 32. Sin protección, una ISR
podría incrementar el contador entre los bytes leídos y producir una mezcla de
dos instantes.

### Solución 4.6

`volatile` obliga a efectuar accesos observables y evita reutilizar una copia
indefinidamente. No transforma cuatro accesos de ocho bits en una instrucción
atómica ni excluye a la ISR.

### Solución 4.7

Cada lectura deshabilita interrupciones solo el tiempo necesario para copiar 32
bits y restaura el estado. Entre lecturas, Timer1 puede avanzar. Una región de
tres segundos impediría todos los ticks y haría imposible terminar.

### Solución 4.8

Una secuencia válida muestra: superloop entra en `delay_ms`; Timer1 interrumpe y
suma un tick; USART interrumpe dos veces y publica dos bytes; el bucle consulta
el contador entre eventos; al alcanzar el deadline vuelve al superloop. Los
bytes quedan pendientes, no interpretados.

---

## 5. Resta unsigned, rollover y deadline

### Solución 5.1

```c
(uint32_t)(hal_time_millis() - start_time)
```

Dentro del razonamiento puede escribirse como
`(uint32_t)(current_time - start_time)`.

### Solución 5.2

Porque `start_time + duration` puede desbordar y quedar numéricamente por debajo
del inicio. La resta modular expresa directamente la distancia recorrida en el
contador circular.

### Solución 5.3

Con inicio 4.294.967.294: para actual 4.294.967.295 la resta vale 1; para actual
0 vale 2 módulo `2^32`; para actual 1 vale 3.

### Solución 5.4

Mientras el transcurrido sea menor, todavía falta tiempo. Al ser igual ya se ha
cumplido la duración y debe salir. Así evita añadir un tick extra.

### Solución 5.5

Desde 100, la lectura 101 produciría elapsed 1. Con `<= 1` el bucle continuaría
y saldría en 102, convirtiendo una espera de un tick en dos para ese reloj.

### Solución 5.6

`106 - 100 = 6`, que no es menor que 5. El contrato exige no retornar antes de
cinco ticks; no exige observar exactamente el valor absoluto 105.

### Solución 5.7

Demuestra que la función no confía en que una lectura implique avance. Sigue
sondeando mientras la resta sea insuficiente y termina solo cuando aparece un
valor que satisface el plazo.

### Solución 5.8

La lectura inicial devuelve 250. Las condiciones devuelven 252, con elapsed 2,
y 254, con elapsed 4, donde termina. Son tres lecturas en total y el último valor
devuelto es 254.

---

## 6. Resolución, rango y precondiciones

### Solución 6.1

Un milisegundo por tick de Timer1.

### Solución 6.2

La función captura un contador cuantizado, no la fase dentro del milisegundo. Si
entra justo antes del siguiente compare match, el primer tick puede llegar casi
de inmediato; el error de fase es inferior a un periodo del contador.

### Solución 6.3

`2^32 ms = 4.294.967.296 ms`. Dividiendo entre `1000 × 60 × 60 × 24` resulta
aproximadamente 49,71027 días.

### Solución 6.4

Porque durante todo ese tiempo el superloop no procesaría la aplicación y la
CPU permanecería sondeando. Para esperas largas deben usarse estados, deadlines
o modos de bajo consumo.

### Solución 6.5

Antes de `hal_time_init()`, dentro de una ISR, con interrupciones globales
deshabilitadas durante toda la llamada o en una región que bloquee Timer1. También
fallaría con un backend que no avanza.

### Solución 6.6

Al entrar en una ISR AVR normal, el hardware limpia el bit global de
interrupciones. La espera necesita otra ISR para incrementar el tiempo, pero esa
ISR no puede ejecutarse hasta salir de la primera; la primera no sale porque
espera el incremento.

### Solución 6.7

Una espera de cero retornaría. Cualquier espera no nula capturaría 42 y vería
siempre una resta cero, por lo que el bucle sería infinito.

### Solución 6.8

Para las llamadas actuales puede comprobarse que ocurren después de
`hal_time_init()`, desde `app_init()` en contexto normal, con interrupciones
restauradas y fuera de regiones críticas. Además, sus duraciones 1000/3000 ms
son apropiadas para el comportamiento bloqueante decidido.

---

## 7. Milisegundos, microsegundos y timers

### Solución 7.1

`delay_ms()` sondea un contador incrementado por Timer1. `delay_us()` calcula
iteraciones de `_delay_loop_2()` según `F_CPU` y consume ciclos en bloques.

### Solución 7.2

`hal_time_delay_ms()`. La espera en microsegundos cuenta ciclos y no necesita la
ISR para progresar.

### Solución 7.3

La ISR interrumpe el bucle por ciclos y ejecuta instrucciones adicionales. El
contador de iteraciones conserva su número, pero el tiempo de pared incluye la
latencia de la ISR y por tanto aumenta.

### Solución 7.4

2 µs y 500 µs: `hal_time_delay_us()`. 1 s bloqueante con el comportamiento
actual: `hal_time_delay_ms()`. Un blink no bloqueante: guardar deadline con
`hal_time_millis()` y comprobarlo desde actualizaciones sucesivas.

### Solución 7.5

Arduino `delay()` dependía de la infraestructura de Timer0. La nueva espera
observa el contador del proyecto generado por Timer1.

### Solución 7.6

Porque el firmware sigue usando el framework Arduino y su startup puede
configurarlo antes de `setup()`. El hito deja de consumir su API, pero no
reemplaza esa inicialización.

### Solución 7.7

`v0.15` elimina la dependencia de `app.cpp` respecto de Arduino `delay()` y usa
Timer1 para las esperas. Timer0 puede continuar configurado o interrumpiendo
mientras el Core siga formando parte del ejecutable.

### Solución 7.8

La tabla debe reflejar: microsegundos, ciclos de CPU, busy wait, resolución por
`F_CPU` y uso HX711; milisegundos, ticks Timer1, busy wait con ISR activa,
resolución 1 ms y usos de 1/3 s.

---

## 8. Migración y comportamiento de aplicación

### Solución 8.1

En el bucle fatal por fallo de inicialización HX711, en el bucle fatal por factor
de calibración inválido y antes de la tara automática de arranque.

### Solución 8.2

Solo se sustituyó la operación de espera dentro de cada `while (true)`. No se
añadió ninguna condición de salida, recuperación ni reset.

### Solución 8.3

Cambiaría la política de fallo: el sistema intentaría recuperar hardware en vez
de permanecer detenido. Habría que definir frecuencia, límite, mensajes, estado
de LEDs y efecto de reconexiones, además de probarlos.

### Solución 8.4

Inicialización, carga de calibración, mensajes, espera de 3 s, tara automática,
mensajes de controles y entrada en actualizaciones normales.

### Solución 8.5

No se muestrea porque el superloop todavía no llama a la actualización del
botón. Una pulsación completa dentro de la espera puede pasar inadvertida.

### Solución 8.6

La ISR USART puede introducirlo en el ring buffer aunque la lógica de aplicación
no lo procese todavía.

### Solución 8.7

Recibir es trabajo del backend en ISR; interpretar es trabajo posterior de
consola/aplicación. La tara que sigue a la espera descarta entrada pendiente para
mantener la política de operaciones ocupadas.

### Solución 8.8

Durante la cuenta atrás se envía, por ejemplo, `t`. Se verifica mediante
instrumentación o comportamiento RX que el byte llegó, y después se comprueba
que no comienza una segunda tara al terminar la automática. Un `t` enviado
después sí debe iniciar una tara.

---

## 9. Dependencias Arduino y portabilidad

### Solución 9.1

`#include <Arduino.h>`.

### Solución 9.2

Por ejemplo: `Serial`, `millis()`, `delay()`, `pinMode()` y `digitalWrite()`.
Tampoco usa directamente `digitalRead()` o `EEPROM`.

### Solución 9.3

`src/main.cpp`.

### Solución 9.4

Startup desde reset, inicialización propia del framework, llamada a `setup()` y
repetición de `loop()`. También puede conservar configuración de Timer0.

### Solución 9.5

C++ es un lenguaje, Arduino es un framework. El archivo puede usar tipos,
funciones o características C++ propias del proyecto sin llamar a ninguna API
Arduino.

### Solución 9.6

Porque `build_src_filter` excluye `hal_gpio_arduino.cpp`,
`hal_time_arduino.cpp`, `hal_storage_arduino.cpp` y
`hal_serial_arduino.cpp` del entorno Nano. Presencia en disco y presencia en el
link son cosas distintas.

### Solución 9.7

Deja `app_init()` y `app_update()` libres de símbolos Arduino. El siguiente
`main()` puede llamarlas directamente después del startup AVR sin modificar la
lógica de dominio.

### Solución 9.8

Ejemplos: `rg -n 'Arduino|\b(delay|millis|pinMode|digitalRead|digitalWrite)\s*\('
src/app.cpp` y `rg -n '#include <Arduino.h>|\b(delay|millis)\s*\(' src`.

---

## 10. Fake temporal y estado `static`

### Solución 10.1

`hal_time_millis()`.

### Solución 10.2

`current_time` es el próximo valor; `configured_time_step`, el salto;
`configured_reads_per_time_value`, la repetición; `reads_at_current_time`, el
avance dentro de esa repetición; `read_call_count`, el spy total; y
`last_returned_time`, el último valor observado.

### Solución 10.3

La función guarda y devuelve el valor actual antes de preparar el siguiente.
Tras una lectura que completa cadencia, `last_returned_time` conserva el valor
entregado y `current_time` ya contiene ese valor más el paso.

### Solución 10.4

10, 10, 12, 12, 14, 14. Después de la sexta lectura queda preparado 16.

### Solución 10.5

Una cadencia de cero no describe un número útil de lecturas. Normalizarla evita
un fake accidentalmente inválido y hace que cada valor avance al menos con la
cadencia mínima de uno.

### Solución 10.6

El fake devolvería siempre el mismo valor. La resta sería cero y el test quedaría
bloqueado dentro de la propia unidad bajo prueba.

### Solución 10.7

Las variables `static` viven durante todo el proceso. Sin reset, contadores,
valor actual y configuración de un caso contaminarían el siguiente, haciendo el
resultado dependiente del orden.

### Solución 10.8

Se puede añadir internamente un array y un índice de secuencia, con funciones de
configuración exclusivas del fake. `hal_time_millis()` devolvería la siguiente
entrada o repetiría la última. `hal_time.h` y la unidad productiva no cambiarían.

---

## 11. Lectura de los seis tests

### Solución 11.1

Comprueba que `read_call_count` sea cero y que el siguiente tiempo siga siendo
100.

### Solución 11.2

La primera lectura captura `start_time = 100` y prepara 101. La primera
evaluación del `while` devuelve 101; elapsed vale 1 y termina. Total: dos.

### Solución 11.3

La lectura inicial es la primera devolución de 100. Las dos primeras
evaluaciones del bucle aún devuelven 100; al completar la tercera lectura queda
preparado 101. La siguiente evaluación devuelve 101 y termina: cuatro lecturas.

### Solución 11.4

100 para la marca inicial, seguido de 101, 102, 103, 104 y 105 para las
condiciones. En 105 la resta vale 5 y el bucle sale.

### Solución 11.5

Con `<=`, el último valor sería 106 y habría siete lecturas. El test espera 105
y seis, por lo que detectaría el tick adicional.

### Solución 11.6

Que el algoritmo acepta sobrepasar el deadline cuando el reloj no entrega cada
valor intermedio. Evita una implementación errónea que espere igualdad exacta.

### Solución 11.7

4.294.967.294 inicial; 4.294.967.295 con elapsed 1; 0 con elapsed 2; 1 con
elapsed 3 y salida. Son cuatro lecturas.

### Solución 11.8

El fake avanza por llamada según una configuración lógica. No consulta reloj
del sistema ni duerme; por ello una espera simulada de milisegundos se ejecuta
en microsegundos de CPU y es determinista.

---

## 12. PlatformIO, regresión y memoria

### Solución 12.1

Hace que el motor de tests compile también fuentes de `src/` junto con los
archivos del directorio de test.

### Solución 12.2

Los filtros se aplican en orden. `-<*>` excluye todo `src/`; la regla posterior
vuelve a incluir solo `hal_time_delay.c`, evitando arrastrar aplicación y
backends.

### Solución 12.3

Sin cabeceras/stubs AVR, fallaría la compilación por `avr/io.h` y registros. Si
se simulasen esos headers, además competiría con el fake por definir
`hal_time_millis()`, causando multiple definition al enlazar.

### Solución 12.4

Button 10, HX711 18, level 14, operation 14, scale 32, calibration storage 40,
console 43 y time delay 6. Total: 177.

### Solución 12.5

La migración toca una interfaz compartida y `app.cpp`. Las regresiones confirman
que botones, driver, niveles, indicadores, escala, persistencia y consola no
perdieron comportamiento al integrar el cambio.

### Solución 12.6

Ambos usan 203 bytes de SRAM. La Flash baja de 11.762 a 11.664 bytes, una
reducción de 98 bytes.

### Solución 12.7

El fake solo se enlaza en el ejecutable para PC de `native_time_delay`. El
entorno Nano compila el backend real y excluye todos los archivos bajo la suite
de test.

### Solución 12.8

```bash
pio test -e native_time_delay
pio test
pio run -e nanoatmega328new
```

También pueden enumerarse los ocho `pio test -e ...` para controlar cada suite
de forma explícita.

---

## 13. Síntesis, diagnóstico y evolución

### Solución 13.1

La USART operativa indica que las interrupciones globales probablemente siguen
habilitadas, pero no demuestra que Timer1 Compare Match A esté habilitado. Se
revisarían `hal_time_init()`, `TIMSK1/OCIE1A`, la configuración de Timer1, el
vector correcto y si otro módulo reconfiguró el periférico.

### Solución 13.2

Es el comportamiento esperado. El contador avanza en una ISR, mientras los
botones dependen del muestreo dentro del superloop. La espera bloquea ese
muestreo aunque no bloquee interrupciones.

### Solución 13.3

Al entrar se guarda `deadline_start = hal_time_millis()` y se cambia a un estado
`WAITING_STARTUP_TARE`. En cada `app_update()` se siguen atendiendo entradas y
se comprueba `now - deadline_start >= 3000`; al cumplirse, se pasa al estado de
tara.

### Solución 13.4

Habría que probar botones durante la cuenta atrás, política de comandos recibidos
entonces, orden y repetición de mensajes, transición única a tara y rollover del
deadline. También la coexistencia con otros estados y cancelaciones si se
admiten.

### Solución 13.5

El primero es una propiedad matemática y un test de unidad con valores cerca de
`UINT32_MAX`. El segundo requeriría mantener hardware real funcionando durante
ese intervalo y medir su comportamiento; `v0.15` no aporta esa campaña física.

### Solución 13.6

La checklist debería confirmar: tiempo inicializado, contexto no ISR,
interrupciones activas, Timer1 no bloqueado, duración razonable, bloqueo aceptable,
política de input definida, watchdog compatible y alternativa no bloqueante
considerada para esperas largas.

### Solución 13.7

`v0.15` elimina `Arduino.h` y `delay()` de `app.cpp`. Conserva busy waits,
duraciones, bucles fatales y tara de arranque. Prepara un punto de entrada AVR
directo porque la aplicación ya solo depende de interfaces del proyecto.

### Solución 13.8

La aplicación usa un contrato para pedir una espera sin conocer el hardware. Un
backend incrementa un contador modular; la política común lo sondea mediante un
busy wait y un fake reproduce la misma interfaz en tests. Al quedar limpia la
aplicación, solo resta sustituir el punto de entrada Arduino.

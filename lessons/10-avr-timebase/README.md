# Lección 10 — Base de tiempo AVR

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.8-avr-gpio-backend
```

y:

```text
v0.9-avr-timebase
```

La referencia anterior exacta es:

```text
65c3fcf127603ef0850e839ce553e84e959d0281
```

La primera modificación de la etapa es:

```text
6dfefc65fb60aee09b6fec9c730004f2616b88e4
```

La referencia final exacta es:

```text
5e461a096f310acb4b7dae5636bfafa94428d3fa
```

El tag anotado `v0.9-avr-timebase` tiene como objeto:

```text
1b887b6d6a51bea4f4b495319167eef45c680ab8
```

y apunta al commit final indicado arriba.

En `v0.8`, la aplicación ya hablaba con una HAL temporal propia, pero su
backend de producto todavía delegaba las operaciones en Arduino:

```text
hal_time_millis()   → millis()
hal_time_delay_us() → delayMicroseconds()
```

En `v0.9`, la interfaz sigue ocultando la plataforma, pero la implementación
activa pasa a poseer hardware AVR:

```text
hal_time_millis()   → Timer1 CTC → ISR → contador uint32_t
hal_time_delay_us() → _delay_loop_2() → ciclos de CPU
```

La etapa se construye en diez commits:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `6dfefc6` | Define alcance, Timer1, fórmulas y validación prevista |
| 2 | `3f090d6` | Añade `hal_time_init()` sin activar aún el backend AVR |
| 3 | `9ffb6f8` | Crea y aísla el backend AVR mientras está incompleto |
| 4 | `426fa1d` | Implementa Timer1 CTC, la ISR y la lectura atómica |
| 5 | `172f9e5` | Implementa la espera de microsegundos por ciclos |
| 6 | `0c28479` | Selecciona el backend AVR para el build del Nano |
| 7 | `487840a` | Registra arquitectura, build y validación física |
| 8 | `7489ab8` | Revierte el cierre documental anterior |
| 9 | `232296b` | Reaplica exactamente ese cierre documental |
| 10 | `5e461a0` | Registra los valores definitivos de flash y SRAM |

Git demuestra la secuencia de revert y reapply, pero no registra su motivo. La
lección no inventa uno. Los commits 8 y 9 no forman una segunda implementación:
al terminar ambos, los documentos vuelven al contenido del commit 7.

El firmware tampoco se vuelve completamente bare metal aquí. Continúan el
framework Arduino, `setup()`, `loop()`, `Serial`, EEPROM y tres llamadas
directas a `delay()` dentro de `app.cpp`. La migración sustituye la base de
tiempo usada por la HAL, no todas las dependencias temporales del programa.

## Archivos de la lección

- `README.md`: explicación histórica, electrónica y de lenguaje.
- `annotated-source/`: firmware, configuración y tests de `v0.9` anotados.
- `exercises.md`: 104 ejercicios graduados.
- `solutions.md`: 104 soluciones razonadas.

La fuente anotada conserva las directivas, declaraciones, sentencias y
configuración activa del tag. Los comentarios didácticos pertenecen únicamente
al repositorio de estudio.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Qué diferencia existe entre reloj de CPU, timer y contador de software.
2. Por qué una base de tiempo no es la hora civil.
3. Qué cambia al reemplazar el backend temporal y qué permanece estable.
4. Por qué la HAL necesita ahora inicialización explícita.
5. Por qué `hal_time_init()` se llama antes que los consumidores del tiempo.
6. Qué recursos temporales posee todavía Arduino.
7. Por qué se reserva Timer1 y se conserva Timer0.
8. Qué significa que Timer1 sea de 16 bits.
9. Qué función realiza un prescaler.
10. Cómo se obtienen 250 kHz desde 16 MHz y un divisor de 64.
11. Por qué 250 cuentas forman 1 ms.
12. Por qué `OCR1A` vale 249 y no 250.
13. Qué significa CTC y qué registro actúa como TOP.
14. Cómo cooperan `TCCR1A`, `TCCR1B`, `TCNT1` y `OCR1A`.
15. Qué diferencia existe entre `TIMSK1` y `TIFR1`.
16. Por qué un flag AVR puede limpiarse escribiendo un uno.
17. Qué representan `_BV(WGM12)`, `_BV(CS11)` y `_BV(CS10)`.
18. Qué es un vector de interrupción y qué genera `ISR()`.
19. Por qué la ISR debe ser corta y determinista.
20. Por qué el contador compartido es `static volatile uint32_t`.
21. Qué aporta `volatile` y qué no aporta.
22. Por qué una CPU de 8 bits no lee atómicamente 32 bits.
23. Cómo una lectura partida puede mezclar dos instantes.
24. Cómo la HAL crítica protege la fotografía del contador.
25. Por qué se restaura el estado previo de interrupciones.
26. Cómo funciona el rollover de aproximadamente 49,7 días.
27. Por qué la resta no signada conserva comparaciones temporales correctas.
28. Qué hace `_delay_loop_2()` y cuánto cuesta cada iteración.
29. Por qué el argumento cero no representa una espera nula.
30. Cómo y por qué se dividen las esperas grandes en bloques.
31. Para qué sirven las comprobaciones del preprocesador.
32. Qué prueban los tests, el build AVR y la validación física.
33. Qué limitaciones conserva el backend histórico.
34. Cómo prepara `v0.9` las pruebas nativas de `scale` de la siguiente etapa.

---

## 2. El cambio arquitectónico real

### 2.1 Antes de `v0.9`

Los consumidores ya utilizaban el contrato de `hal_time.h`:

```text
button.cpp
level_indicator.cpp
operation_indicator.cpp
app.cpp
hx711_platform.c
        |
        v
hal_time.h
        |
        v
hal_time_arduino.cpp
        |
        v
Arduino Core
```

La abstracción existía, pero la última implementación llamaba a
`millis()` y `delayMicroseconds()`.

### 2.2 Después de `v0.9`

Los mismos consumidores y el mismo contrato se conectan a otra unidad:

```text
consumidores
    |
    v
hal_time.h
    |
    v
hal_time_avr.c
    |              |
    v              v
Timer1 CTC    _delay_loop_2()
```

No se modifican los periodos de debounce, parpadeo, timeout o impresión. La
frontera creada en `v0.6` permite cambiar el mecanismo sin reescribir la lógica.

### 2.3 El único cambio visible para la aplicación

La API incorpora:

```c
void hal_time_init(void);
```

`app_init()` la llama antes de inicializar botones e indicadores. El backend
Arduino implementa una función vacía; el backend AVR configura Timer1. Una
operación común puede tener costes distintos sin romper el contrato.

---

## 3. Tres significados diferentes de tiempo

### 3.1 Reloj de CPU

El Nano de esta etapa ejecuta el ATmega328P a:

```text
F_CPU = 16 000 000 Hz
```

La frecuencia indica ciclos por segundo. Un ciclo ideal dura:

```text
1 / 16 000 000 s = 62,5 ns
```

No significa que cada instrucción dure un ciclo ni que exista ya un contador
de milisegundos. Es la referencia a partir de la cual se deriva el timer.

### 3.2 Timer/Counter de hardware

Timer1 es un periférico que puede incrementar su registro `TCNT1` a partir de
un reloj seleccionado. Funciona en paralelo con la CPU: el programa no tiene
que ejecutar un `++` por cada tick físico.

### 3.3 Contador de software

`elapsed_milliseconds` es una variable de 32 bits incrementada por una ISR cada
vez que el hardware completa un intervalo. Representa tiempo transcurrido
modular, no fecha, zona horaria ni una medida absoluta independiente del reloj.

---

## 4. Por qué Timer1 y no Timer0 o Timer2

### 4.1 Timer0 permanece en manos de Arduino

Arduino usa Timer0 para mantener `millis()`, `micros()` y el soporte de
`delay()`. `app.cpp` todavía contiene:

```text
delay(1000)  en dos bucles de error
delay(3000)  antes de la tara automática
```

Modificar Timer0 en esta etapa rompería esas dependencias o mezclaría dos
problemas. Por eso permanece intacto.

### 4.2 Timer1 se reserva para el proyecto

Timer1 tiene 16 bits y compare match. El proyecto no utiliza PWM en D9/D10,
Servo ni input capture, de modo que puede tomar posesión de él sin conflicto
con requisitos existentes.

### 4.3 Timer2 queda libre

Timer2 no interviene. Mantenerlo libre conserva opciones futuras para PWM,
generación de tonos u otra base temporal.

La decisión no afirma que Timer1 sea universalmente la mejor elección. Es la
elección adecuada bajo las dependencias reales de esta versión.

---

## 5. De 16 MHz a un evento cada milisegundo

La fórmula general en CTC es:

```text
frecuencia_timer = F_CPU / prescaler
cuentas_intervalo = frecuencia_timer × periodo
OCR1A = cuentas_intervalo - 1
```

Para este proyecto:

```text
frecuencia_timer = 16 000 000 / 64
                  = 250 000 Hz

duración_tick = 1 / 250 000 s
              = 4 us

cuentas_en_1_ms = 1 000 us / 4 us
                 = 250

OCR1A = 250 - 1
      = 249
```

### 5.1 Por qué se resta uno

El contador recorre valores inclusivos desde cero:

```text
0, 1, 2, ..., 248, 249
```

Esa secuencia contiene 250 estados. Poner `OCR1A = 250` produciría 251 cuentas
y un periodo de 1004 us, no 1 ms.

### 5.2 El error típico del off-by-one

Confundir cantidad de cuentas con último valor contado es un error de frontera.
La misma idea aparece en arrays: diez elementos se indexan del 0 al 9.

### 5.3 Exactitud aritmética y exactitud física

La división es exacta para un reloj nominal de 16 MHz. La frecuencia física
real depende de la tolerancia y deriva del resonador u oscilador de la placa.
`OCR1A = 249` no convierte una referencia imperfecta en un reloj de laboratorio.

---

## 6. Timer1 en modo CTC

CTC significa Clear Timer on Compare Match. En esta configuración:

1. `TCNT1` comienza en cero.
2. Incrementa con el reloj prescalado.
3. El hardware compara continuamente `TCNT1` con `OCR1A`.
4. Al coincidir, activa el flag `OCF1A`.
5. La interrupción Compare Match A puede quedar pendiente.
6. El modo limpia el contador para iniciar otro intervalo.

El hardware repite la base periódica. La ISR no reinicia manualmente `TCNT1` en
cada milisegundo, lo que evita añadir latencia de software al periodo.

La referencia primaria es el capítulo Timer/Counter1 del
[datasheet oficial del ATmega328P](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf).

---

## 7. Registros configurados

### 7.1 `TCCR1A`, `TCCR1B` y `TCCR1C`

Los registros de control seleccionan modo, salidas compare y reloj:

```c
TCCR1A = 0U;
TCCR1B = 0U;
TCCR1C = 0U;
```

Primero se borra `TCCR1B`, por lo que `CS12:0 = 000` y Timer1 queda detenido.
La configuración posterior no ocurre mientras el contador avanza.

Al arrancar:

```c
TCCR1B =
    _BV(WGM12) |
    _BV(CS11) |
    _BV(CS10);
```

La combinación expresa:

| Bits | Resultado |
| --- | --- |
| `WGM12 = 1`, restantes WGM a 0 | CTC con `OCR1A` como TOP |
| `CS11 = 1`, `CS10 = 1`, `CS12 = 0` | Reloj dividido por 64 |

`_BV(bit)` construye una máscara equivalente a `1 << bit`. El OR reúne bits
independientes del mismo registro.

### 7.2 `TCNT1`

```c
TCNT1 = 0U;
```

Reinicia el contador físico. Es un registro de 16 bits sobre una CPU de 8 bits,
pero la escritura ocurre dentro de la región crítica de inicialización.

### 7.3 `OCR1A`

```c
OCR1A = (uint16_t)HAL_TIME_TIMER1_COMPARE_VALUE;
```

Guarda 249, el TOP de la secuencia. El cast documenta que el resultado calculado
por macros se escribe en un registro de 16 bits.

### 7.4 `TIMSK1`

```c
TIMSK1 = 0U;
/* ... */
TIMSK1 = _BV(OCIE1A);
```

Primero se deshabilitan todas las fuentes de interrupción de Timer1. Después se
habilita únicamente Compare Match A. `TIMSK1` controla qué fuentes pueden pedir
servicio; no almacena el hecho de que un evento ya ocurrió.

### 7.5 `TIFR1`

```c
TIFR1 = _BV(OCF1A);
```

`TIFR1` contiene flags de eventos. En este periférico, un flag se limpia
escribiendo un uno en su bit. Una asignación a cero no tendría el significado
intuitivo de borrar. Esta semántica W1C debe leerse en el datasheet, no deducirse
por analogía con una variable ordinaria.

---

## 8. Orden de inicialización y toma de propiedad

Arduino prepara el microcontrolador antes de llamar a `setup()`. El backend
proyecto se ejecuta después, al principio de `app_init()`:

```c
void app_init(void)
{
    hal_time_init();
    Serial.begin(115200);
    /* ... */
}
```

El orden garantiza que cualquier `button_init()` o indicador que fotografíe
`hal_time_millis()` ya encuentre una base configurada.

### 8.1 Secuencia interna

`hal_time_init()` realiza:

1. Entrar en región crítica y guardar `SREG`.
2. Detener Timer1.
3. Borrar la configuración anterior.
4. Deshabilitar interrupciones locales de Timer1.
5. Reiniciar `TCNT1` y el contador software.
6. Programar `OCR1A`.
7. Limpiar un compare flag pendiente.
8. Habilitar Compare Match A.
9. Seleccionar CTC y prescaler 64, arrancando el timer.
10. Restaurar el estado previo de interrupciones.

### 8.2 Por qué la región crítica cubre toda la secuencia

No debe ejecutarse una ISR con la configuración a medias ni modificarse el
contador software entre su reset y la activación final. Además, las operaciones
sobre registros de 16 bits requieren especial cuidado en una CPU de 8 bits.

### 8.3 Restaurar no es lo mismo que habilitar

`hal_critical_exit(previous_state)` repone la fotografía anterior. Si el
llamador ya tenía interrupciones deshabilitadas, no las habilita por sorpresa.

---

## 9. La rutina de servicio de interrupción

El código completo es deliberadamente pequeño:

```c
ISR(TIMER1_COMPA_vect)
{
    ++elapsed_milliseconds;
}
```

`TIMER1_COMPA_vect` identifica la fuente. La macro `ISR()` de AVR libc genera
la declaración y atributos necesarios para enlazarla con la tabla de vectores,
además del retorno especial de interrupción.

### 9.1 Qué ocurre al entrar

De forma simplificada:

1. Timer1 produce un compare match.
2. Se activa `OCF1A`.
3. Si `OCIE1A` y el bit global I permiten interrupciones, la CPU termina la
   instrucción actual.
4. Salta al vector Compare A.
5. Se ejecuta el incremento.
6. El retorno restaura la ejecución interrumpida.

### 9.2 Por qué debe ser corta

Mientras se atiende una ISR ordinaria no se ejecuta el flujo principal y, por
defecto, no se anidan otras interrupciones. Serial, cálculos en coma flotante,
esperas y lógica de aplicación aumentarían latencia y jitter sin necesidad.

### 9.3 Una ISR no es un hilo convencional

Puede interrumpir al código principal entre instrucciones, pero comparte la
misma memoria y la misma CPU. No posee aislamiento automático. Esa concurrencia
es suficiente para crear carreras en variables multibyte.

---

## 10. `static volatile uint32_t`

La declaración es:

```c
static volatile uint32_t elapsed_milliseconds = 0U;
```

Cada palabra aporta una propiedad distinta:

| Elemento | Significado aquí |
| --- | --- |
| `static` | Linkage interno y duración durante toda la ejecución |
| `volatile` | Cada acceso debe observar la memoria compartida con la ISR |
| `uint32_t` | Contador no signado de exactamente 32 bits |
| `= 0U` | Estado inicial explícito |

### 10.1 Lo que aporta `volatile`

Sin `volatile`, el compilador podría asumir que una variable no modificada por
el flujo visible conserva su valor y reutilizar una lectura. La ISR es un cambio
asíncrono que debe ser observable.

### 10.2 Lo que no aporta

`volatile` no proporciona:

- atomicidad;
- exclusión mutua;
- una copia coherente de varios bytes;
- protección frente a otra ISR;
- orden temporal físico exacto;
- detección de rollover.

Es necesario para este objeto, pero no suficiente para leerlo correctamente.

---

## 11. Por qué la lectura de 32 bits no es atómica

El ATmega328P mueve datos de ocho bits de forma natural. Obtener un `uint32_t`
requiere varias operaciones. Imaginemos:

```text
antes del incremento: 0x0000FFFF
después:              0x00010000
```

Si el código principal lee algunos bytes, entra la ISR y luego lee los demás,
podría formar una combinación que nunca existió como contador completo.

La solución histórica es:

```c
uint32_t hal_time_millis(void)
{
    const hal_critical_state_t previous_state =
        hal_critical_enter();

    const uint32_t current_time =
        elapsed_milliseconds;

    hal_critical_exit(previous_state);
    return current_time;
}
```

La variable local deja de ser `volatile`: es una fotografía estable ya separada
del objeto compartido. La sección crítica contiene solo la copia multibyte.

### 11.1 Atomicidad del acceso frente a precisión del reloj

La protección garantiza coherencia de bytes. No garantiza que la llamada se
produzca exactamente sobre una frontera de milisegundo. El valor puede ser el
anterior o el posterior al evento, pero nunca una mezcla inválida.

---

## 12. Rollover del contador

Un `uint32_t` recorre `2^32` valores. A un incremento por milisegundo:

```text
2^32 ms / 1000 / 60 / 60 / 24 ≈ 49,7103 días
```

Después de `0xFFFFFFFF` aparece `0x00000000`. No es una corrupción: es aritmética
modular no signada.

Los consumidores comparan intervalos así:

```c
if ((uint32_t)(now - previous) >= interval)
{
    /* El intervalo ha transcurrido. */
}
```

Ejemplo alrededor del rollover:

```text
previous = 0xFFFFFFF0
now      = 0x00000010
now - previous = 0x00000020 = 32 ms
```

La comparación directa `now >= previous + interval` es más frágil porque la
suma o el contador pueden envolver. La resta representa distancia modular
mientras los intervalos considerados no sean ambiguamente grandes.

---

## 13. Consumidores del contador

En `v0.9`, `hal_time_millis()` sirve a:

| Consumidor | Uso |
| --- | --- |
| `button.cpp` | debounce y pulsación larga |
| `level_indicator.cpp` | fase del parpadeo de nivel crítico |
| `operation_indicator.cpp` | patrones de calibración, tara y resultado |
| `app.cpp` | impresión periódica del peso |
| `hx711_platform.c` | timeout de disponibilidad del HX711 |

Todos reciben milisegundos desde Timer1 sin incluir `<avr/io.h>` ni conocer la
ISR. La propiedad del hardware queda confinada al backend.

Los tests native continúan sustituyendo esta frontera con relojes falsos. Por
eso pueden saltar directamente al rollover o avanzar 500 ms sin esperar tiempo
real.

---

## 14. La segunda escala: esperas de microsegundos

El HX711 necesita pulsos cortos y una espera de al menos 60 us para power-down.
Crear y configurar un timer para cada pausa de 1 us añadiría más complejidad que
la propia espera. `v0.9` usa:

```c
_delay_loop_2(loop_iterations);
```

La documentación de
[AVR libc](https://avrdudes.github.io/avr-libc/avr-libc-user-manual-2.2.0.pdf)
establece que el bucle usa un contador de 16 bits y consume cuatro ciclos de CPU
por iteración, sin contar el coste de preparar el par de registros.

Para 16 MHz:

```text
16 ciclos/us / 4 ciclos/iteración = 4 iteraciones/us
```

Por tanto:

```text
1 us  → 4 iteraciones
2 us  → 8 iteraciones
70 us → 280 iteraciones
```

### 14.1 Espera ocupada

La CPU ejecuta el bucle y no realiza otra tarea del flujo principal. Esto es
aceptable para pausas de protocolo muy cortas, pero sería una mala base para
parpadeos o periodos de segundos.

### 14.2 Duración solicitada frente a duración física

Las cuatro operaciones por iteración forman el cuerpo calibrado. La preparación
del contador, el bucle exterior por bloques y una interrupción permitida añaden
overhead. La función es apropiada para garantizar pausas cortas del HX711, no
para prometer pulsos con error cero medidos desde la entrada hasta el retorno.

---

## 15. El caso especial de cero

`_delay_loop_2()` usa un contador descendente de 16 bits. Pasar cero no significa
terminar inmediatamente: al decrementar se envuelve y recorre 65 536 iteraciones.

A 16 MHz:

```text
65 536 × 4 ciclos / 16 000 000 ciclos/s
= 0,016384 s
= 16,384 ms
```

Por eso el backend no llama al primitivo directamente. Usa:

```c
while (microseconds > 0U)
{
    /* formar y ejecutar un bloque */
}
```

Si la petición es cero, el cuerpo no se ejecuta. Este detalle muestra por qué
una API de bajo nivel debe leerse según su contrato real, no según una intuición
sobre el número pasado.

---

## 16. División en bloques

El argumento del bucle solo puede almacenar 16 bits. Con cuatro iteraciones por
microsegundo, el mayor bloque entero seguro es:

```text
UINT16_MAX / 4 = 65 535 / 4 = 16 383 us
```

La macro es:

```c
#define HAL_TIME_DELAY_MAX_CHUNK_US \
    (UINT16_MAX / HAL_TIME_DELAY_ITERATIONS_PER_US)
```

Una petición de 65 535 us se divide así:

```text
16 383 + 16 383 + 16 383 + 16 383 + 3 = 65 535 us
```

Cada bloque de 16 383 us produce:

```text
16 383 × 4 = 65 532 iteraciones
```

que cabe en `uint16_t`. Multiplicar después de convertir `chunk_us` a
`uint32_t` evita que el intermedio desborde antes del cast final.

### 16.1 Por qué no usar 16 384 us

```text
16 384 × 4 = 65 536
```

Ese valor se convertiría en cero al reducirse a 16 bits, justo el valor que el
primitivo interpreta como 65 536 iteraciones. Podría coincidir accidentalmente
en número de iteraciones, pero depender de esa codificación especial haría más
difícil razonar sobre el contrato y el caso cero. El diseño limita a 65 532.

---

## 17. Comprobaciones en tiempo de compilación

El preprocesador rechaza configuraciones no demostradas:

```c
#ifndef F_CPU
#error "F_CPU must be defined"
#endif

#if F_CPU != 16000000UL
#error "hal_time_avr.c currently requires F_CPU = 16 MHz"
#endif
```

También comprueba:

- divisibilidad exacta para producir 1 ms;
- que el número de cuentas quepa en Timer1;
- ciclos enteros por microsegundo;
- divisibilidad por los cuatro ciclos del bucle.

### 17.1 Directivas, no sentencias

`#if` y `#error` actúan antes de compilar C. No generan ramas ejecutables ni
consumen SRAM. Una configuración inválida impide crear el firmware.

### 17.2 Por qué hay comprobaciones redundantes bajo 16 MHz

El guard estricto ya fija una frecuencia que satisface las restantes. Las
comprobaciones adicionales documentan los supuestos matemáticos y protegen una
futura relajación del primer guard.

### 17.3 `UL`

El sufijo `UL` hace los literales `unsigned long`. En AVR, esto permite realizar
las fórmulas de frecuencia con el ancho esperado y evita aritmética signada de
16 bits.

---

## 18. Interacción entre interrupciones y HX711

`hal_time_delay_us()` no deshabilita interrupciones. Esto tiene dos casos:

### 18.1 Fuera de una región crítica

Una ISR puede interrumpir el busy loop. La pausa física será igual o mayor que
la formada por el bucle. Para power-down del HX711, una duración algo mayor que
70 us no viola el requisito mínimo.

### 18.2 Dentro de la transferencia HX711

El driver protege el desplazamiento de 24 bits y los pulsos de ganancia con:

```text
hx711_platform_enter_critical()
...
hx711_platform_exit_critical()
```

Durante ese tramo, la ISR de Timer1 queda pospuesta. Los pulsos no se alargan
por esa interrupción y el compare flag pendiente se atiende al restaurar el
estado global.

### 18.3 Un matiz sobre flags pendientes

El flag de compare no es una cola ilimitada. Si las interrupciones permanecen
deshabilitadas durante varios periodos completos, varios eventos pueden quedar
representados por un único flag y el contador software perdería milisegundos.
La corrección práctica depende de mantener regiones críticas mucho menores que
1 ms. La transferencia del HX711 de este proyecto se diseñó para ser corta y se
validó físicamente.

---

## 19. Coexistencia temporal con Arduino

Después de activar el backend existen dos sistemas:

```text
Tiempo del proyecto:
Timer1 → hal_time_millis()

Servicios Arduino restantes:
Timer0 → millis(), micros() y delay()
```

`millis()` ya no es la fuente de los módulos que usan la HAL, aunque continúa
disponible dentro del Core. Las tres llamadas directas a `delay()` de `app.cpp`
siguen bloqueando con apoyo de Arduino.

Esta coexistencia es deliberada. La Lección 10 cambia una responsabilidad. La
eliminación del `delay()` Arduino se reserva para `v0.15`, donde puede estudiarse
sin confundirla con la configuración de Timer1.

---

## 20. Propiedad y conflictos de Timer1

Una vez que `hal_time_avr.c` configura Timer1, el proyecto asume propiedad
exclusiva. No pueden añadirse sin rediseño:

- PWM Arduino en D9 y D10;
- bibliotecas Servo basadas en Timer1;
- input capture de Timer1;
- otra base temporal que cambie `OCR1A` o el prescaler;
- una biblioteca que sobrescriba `TCCR1A/B` o `TIMSK1`.

El conflicto no tiene por qué producir un error de compilación. Dos módulos
pueden escribir los mismos registros y degradarse mutuamente en ejecución. La
propiedad debe documentarse arquitectónicamente.

### 20.1 Recursos no utilizados

El proyecto no emplea las salidas OC1A/OC1B ni input capture. Que un bit del
timer tenga una función alternativa en un pin no obliga a usar físicamente ese
pin para generar la interrupción interna.

---

## 21. Selección del backend con PlatformIO

El entorno del Nano contiene:

```ini
build_src_filter =
    +<*>
    -<hal_gpio_arduino.cpp>
    -<hal_time_arduino.cpp>
```

`+<*>` incluye las fuentes de `src/`. Las dos reglas negativas retiran las
implementaciones Arduino de GPIO y tiempo. Quedan activas:

```text
hal_gpio_avr.c
hal_time_avr.c
hal_critical_avr.c
```

### 21.1 Desarrollo aislado

Antes de activar el backend, el commit `9ffb6f8` excluyó:

```ini
-<hal_time_avr.c>
```

Así pudo añadirse una unidad incompleta sin enlazarla al producto. El commit
`0c28479` cambió la exclusión a `hal_time_arduino.cpp` cuando el backend AVR ya
implementaba todo el contrato.

### 21.2 Si se incluyesen ambos

Ambos backends definen:

```text
hal_time_init
hal_time_millis
hal_time_delay_us
```

El linker encontraría definiciones múltiples. Si se excluyesen ambos, los
consumidores producirían referencias indefinidas.

### 21.3 Los entornos native

Cada suite incluye solo su módulo real y un fake de dependencias. No compila
`hal_time_avr.c`, por lo que el PC no necesita registros AVR ni una ISR real.

---

## 22. C, C++ e interfaz enlazable

`hal_time_avr.c` se compila como C. `app.cpp`, botones e indicadores incluyen la
cabecera desde C++. `hal_time.h` usa:

```c
#ifdef __cplusplus
extern "C" {
#endif
```

Esto evita name mangling al procesar la cabecera como C++. Los símbolos pedidos
por C++ coinciden con los definidos por C.

El backend Arduino conserva `extern "C"` en cada definición porque su archivo
es `.cpp`. El backend AVR no necesita escribirlo en las definiciones: el
compilador C ya usa linkage C.

### 22.1 La macro `ISR()` no forma parte de la HAL

El vector es un detalle privado del backend. Ningún consumidor debe conocerlo.
La API pública expone operaciones temporales, no el mecanismo de interrupción.

---

## 23. Qué verifican los tests nativos

Las cuatro suites heredadas pasan sin cambios:

| Suite | Casos | Responsabilidad real probada |
| --- | ---: | --- |
| Botón | 10 | debounce, pulsación y rollover |
| HX711 | 18 | protocolo, timeout, signo, ganancia y potencia |
| Nivel | 14 | umbrales, histéresis y parpadeo |
| Operaciones | 14 | patrones y prioridad temporal |
| **Total** | **56** | **lógica situada sobre la HAL** |

Los fakes controlan el tiempo. Demuestran que sustituir el backend no cambió
las reglas de los consumidores.

No demuestran:

- que `OCR1A` se escriba físicamente;
- que el vector de interrupción se dispare;
- que el reloj de la placa sea exacto;
- que `_delay_loop_2()` produzca pulsos correctos en el Nano;
- que Timer1 no entre en conflicto con hardware externo.

En `v0.9` no se añadió una suite native del backend AVR. Esa unidad depende de
registros y vectores específicos y se validó mediante build y hardware.

---

## 24. Tres planos de validación

### 24.1 Regresión native

Resultado histórico:

```text
10 + 18 + 14 + 14 = 56 tests superados
```

Detecta regresiones lógicas por encima de la frontera HAL.

### 24.2 Build para ATmega328P

El entorno `nanoatmega328new` compiló correctamente. Esto comprueba, entre
otras cosas:

- nombres reales de registros y vectores;
- disponibilidad de `_delay_loop_2()`;
- definición de `F_CPU`;
- compatibilidad C/C++;
- selección de un único backend;
- ajuste estático de flash y SRAM.

Compilar no demuestra que el timer avance con la frecuencia esperada.

### 24.3 Validación física

La documentación de producción registra en el Nano:

- arranque y Serial correctos;
- calibración persistente cargada;
- tara inicial y manual;
- comunicación y lecturas HX711;
- botones cortos y largos con debounce;
- parpadeos de nivel y calibración;
- indicaciones de tara, éxito y error;
- flujo completo de calibración;
- persistencia después de reiniciar.

No se observó una regresión temporal visible. Eso demuestra integración
funcional, pero no equivale a una caracterización metrológica del reloj con
instrumentación durante días.

---

## 25. Uso de memoria

`v0.8` registró:

```text
RAM:   744 bytes
Flash: 12450 bytes
```

`v0.9` registró:

```text
RAM:   748 bytes
Flash: 12620 bytes
```

Diferencia:

```text
RAM:   +4 bytes
Flash: +170 bytes
```

Los cuatro bytes de SRAM coinciden con el nuevo `uint32_t` estático. La ISR,
configuración, lectura crítica, bucle por bloques y comprobaciones que sobreviven
al preprocesado aportan código de programa.

Las macros de cálculo y comentarios no reservan variables en SRAM. Algunas
comprobaciones `#if` desaparecen antes de generar código.

---

## 26. La secuencia revert y reapply

El historial incluye:

```text
487840a  añade el cierre documental
7489ab8  lo revierte
232296b  revierte la reversión y lo reaplica
```

### 26.1 Estado final

Después de `232296b`, los documentos recuperan el contenido de `487840a`. No se
reimplementa Timer1 ni se alterna el backend: los commits afectan únicamente a
`docs/avr-timebase-notes.md` y `docs/project-seed.md`.

### 26.2 Qué puede afirmarse

Puede afirmarse qué bytes se añadieron, retiraron y recuperaron, quién creó los
commits y en qué orden. El mensaje no explica por qué se tomó la decisión
intermedia, por lo que una causa concreta sería especulación.

### 26.3 Por qué no se borra de la lección

El repositorio de producción es la autoridad histórica. Un revert es una parte
normal de Git: crea otro commit y conserva lo ocurrido. El repositorio de
estudio debe explicar esa evolución, no reemplazarla por una historia ideal.

---

## 27. Errores frecuentes al estudiar el backend

### 27.1 Creer que `OCR1A = 250`

Confunde número de estados con último valor. La secuencia 0..249 contiene 250
cuentas.

### 27.2 Confundir `TIMSK1` y `TIFR1`

La máscara habilita fuentes; el registro de flags recuerda eventos. No son dos
nombres para la misma función.

### 27.3 Borrar `TIFR1` escribiendo cero

El flag OCF1A se limpia escribiendo uno. Es una semántica de hardware W1C.

### 27.4 Pensar que `volatile` hace atómica la lectura

Obliga a ejecutar accesos, pero los cuatro bytes pueden seguir separados por
una ISR.

### 27.5 Habilitar interrupciones a ciegas al salir

Llamar siempre a `sei()` rompería secciones críticas anidadas. Debe restaurarse
el `SREG` anterior.

### 27.6 Llamar `_delay_loop_2(0)` para no esperar

El cero representa el recorrido completo del contador de 16 bits.

### 27.7 Llamar bare metal completo a `v0.9`

GPIO y tiempo del proyecto son directos, pero continúan runtime, Serial, EEPROM
y `delay()` de Arduino.

### 27.8 Suponer que un timer de 16 bits produce un contador de 16 bits

Timer1 genera el ritmo; el tiempo público se acumula en un `uint32_t` software.

### 27.9 Creer que las interrupciones pendientes se acumulan sin límite

Un flag no cuenta cuántos compare matches ocurrieron mientras no se atendía.

### 27.10 Interpretar una espera ocupada como exactitud absoluta

El cuerpo tiene ciclos conocidos, pero existen overhead, tolerancia de reloj e
interrupciones cuando no se está en región crítica.

---

## 28. Diagnóstico razonado

### Síntoma: el tiempo avanza demasiado rápido o lento de forma constante

Revisar `F_CPU`, frecuencia física de la placa, prescaler y `OCR1A`. Un factor de
ocho suele apuntar a una frecuencia o prescaler mal asumidos.

### Síntoma: el contador nunca cambia

Comprobar que `hal_time_init()` se llama, que `TCCR1B` selecciona reloj, que
`OCIE1A` está habilitado, que el flag global I puede activarse y que el vector
se enlaza.

### Síntoma: el linker informa de definiciones múltiples

Revisar si `hal_time_arduino.cpp` y `hal_time_avr.c` quedaron incluidos a la vez.

### Síntoma: aparecen referencias indefinidas a `hal_time_*`

Comprobar que no se excluyeron ambos backends o que un fake implementa todo el
contrato en la suite correspondiente.

### Síntoma: el HX711 empieza a dar timeouts

Separar dos caminos: el timeout usa milisegundos; los pulsos usan
`hal_time_delay_us()`. Verificar que Timer1 avanza, que la espera genera pulsos
válidos y que la región crítica se restaura.

### Síntoma: los parpadeos se congelan durante la tara inicial

`delay(3000)` sigue siendo bloqueante por diseño histórico. No es una prueba de
que Timer1 esté detenido; la aplicación simplemente no ejecuta actualizaciones
cooperativas durante esa espera.

### Síntoma: tras unos 49,7 días falla un periodo

Buscar comparaciones directas o aritmética signada. Los consumidores deben usar
resta `uint32_t`, como prueban los tests existentes.

### Síntoma: se pierden milisegundos bajo una sección crítica larga

Medir cuánto tiempo permanecen deshabilitadas las interrupciones. Si excede el
periodo de 1 ms repetidamente, un único flag no representa todos los eventos.

### Síntoma: PWM de D9/D10 deja de comportarse como Arduino

Timer1 ya pertenece a la HAL temporal. Usar ese PWM contradice la asignación de
recursos de `v0.9`.

---

## 29. Alternativas de diseño

### 29.1 Mantener `millis()` detrás de la HAL

Era la opción de `v0.8`: sencilla y validada, pero no avanzaba hacia la propiedad
directa de la plataforma.

### 29.2 Reutilizar Timer0

Evitaría un segundo tick, pero obligaría a coordinarse con Arduino antes de
eliminar sus `delay()`, `millis()` y `micros()`. Mezclaría hitos.

### 29.3 Usar Timer2

Es posible, pero Timer2 tiene ocho bits y otras capacidades. Timer1 estaba libre
y su anchura hace directa la configuración, aunque 249 también cabría en 8 bits.

### 29.4 Consultar `TCNT1` sin ISR

Podría construirse un tiempo combinando contador y overflows, pero aumentaría la
complejidad de lectura. El tick de 1 ms ofrece una API simple.

### 29.5 Usar una librería de scheduler

Resolvería un problema más amplio que el necesario e introduciría otra
dependencia justo durante una migración de plataforma.

### 29.6 Usar `_delay_us()` con coma flotante

AVR libc ofrece abstracciones superiores, pero el proyecto eligió un primitivo
entero explícito, con división en bloques y supuestos visibles.

### 29.7 Hacer todo no bloqueante en este commit

Eliminar las esperas sería una mejora distinta de la sustitución del backend.
Se conserva deliberadamente `delay()` para poder atribuir cualquier regresión
al cambio de Timer1.

---

## 30. Limitaciones de `v0.9`

La versión histórica funciona, pero no pretende resolver:

- frecuencias de CPU distintas de 16 MHz;
- calibración contra una referencia temporal externa;
- compensación de deriva térmica del oscilador;
- tickless scheduling o bajo consumo;
- sueño profundo con mantenimiento de tiempo;
- un API `micros()` del proyecto;
- contabilidad de múltiples ticks perdidos bajo interrupciones largas;
- pruebas unitarias nativas del registro Timer1;
- eliminación de Timer0 o del Arduino Core;
- eliminación de las tres llamadas directas a `delay()`;
- arbitraje dinámico de Timer1 con PWM o Servo.

Estas limitaciones no invalidan el hito. Definen su frontera.

---

## 31. Recorridos completos

### 31.1 Debounce de un pulsador

```text
Timer1 alcanza 249
→ compare match
→ TIMER1_COMPA_vect
→ elapsed_milliseconds++
→ button_update()
→ hal_time_millis()
→ copia atómica del uint32_t
→ resta now - previous
→ decisión de debounce
```

La lógica del botón no sabe que el tiempo procede de Timer1.

### 31.2 Un bit del HX711

```text
hx711_driver.c
→ hx711_platform_write_pin(PD_SCK, HIGH)
→ hx711_platform_delay_us(1)
→ hal_time_delay_us(1)
→ 4 iteraciones de _delay_loop_2()
→ lectura DOUT
→ PD_SCK LOW
→ otra pausa corta
```

Durante la transferencia protegida, la ISR de Timer1 queda pospuesta.

### 31.3 Arranque

```text
runtime Arduino
→ setup()
→ app_init()
→ hal_time_init()
→ Timer1 detenido y limpiado
→ OCR1A = 249
→ Compare A habilitado
→ CTC + prescaler 64
→ estado global de interrupciones restaurado
→ resto de módulos inicializados
```

### 31.4 Rollover

```text
elapsed_milliseconds = 0xFFFFFFFF
→ siguiente ISR
→ 0x00000000
→ consumidor calcula now - previous en uint32_t
→ intervalo correcto alrededor de la frontera
```

---

## 32. Prácticas recomendadas

### Práctica A — Rehacer las fórmulas

Calcula `OCR1A` para 1 ms con prescalers 1, 8, 64, 256 y 1024 a 16 MHz.
Descarta los resultados que no quepan o no sean enteros.

### Práctica B — Seguir los bits

Consulta el datasheet y escribe los valores binarios finales de `TCCR1A`,
`TCCR1B`, `TIMSK1` y `TIFR1` usados durante la inicialización.

### Práctica C — Simular una lectura rasgada

Representa `0x0000FFFF` como cuatro bytes y coloca un incremento entre dos
lecturas. Construye al menos una combinación imposible.

### Práctica D — Probar aritmética modular en el PC

Escribe un programa con `uint32_t previous = UINT32_MAX - 10` y avanza `now`
atravesando cero. Comprueba `now - previous`.

### Práctica E — Calcular los bloques

Para peticiones de 0, 1, 16 383, 16 384 y 65 535 us, enumera bloques e
iteraciones enviados a `_delay_loop_2()`.

### Práctica F — Medir con osciloscopio o analizador lógico

En una copia experimental, conmuta un pin cada 1000 ticks y observa periodo y
jitter. No modifiques el tag histórico ni conectes una carga sin resistencia.

### Práctica G — Provocar errores de build

En una copia temporal, incluye ambos backends temporales y observa el error de
símbolos duplicados. Después excluye ambos y compara con las referencias
indefinidas.

### Práctica H — Diseñar una prueba de tiempo perdido

Propón un experimento que deshabilite interrupciones durante más de 2 ms y
compare el contador software con una señal externa. Explica por qué no debe
integrarse ese bloqueo en producción.

---

## 33. Criterio de terminado histórico

El tag `v0.9-avr-timebase` cierra la etapa porque:

- la estrategia se documentó antes de implementar;
- la HAL tiene inicialización explícita;
- Timer1 funciona en CTC con intervalo nominal de 1 ms;
- existe una ISR corta de Compare Match A;
- el contador software es privado, volátil y de 32 bits;
- la lectura multibyte está protegida;
- el rollover no signado se conserva;
- la espera de microsegundos ya no llama a Arduino;
- las peticiones grandes se fragmentan;
- el caso cero se maneja antes de `_delay_loop_2()`;
- frecuencias no soportadas fallan durante la compilación;
- PlatformIO selecciona un solo backend temporal;
- las 56 pruebas nativas pasan;
- el firmware AVR compila;
- el sistema se validó físicamente;
- el uso final de memoria quedó registrado;
- las dependencias Arduino restantes quedaron explícitas.

Esto prueba el hito que realmente se propuso, no un firmware bare metal final.

---

## 34. Relación con la siguiente lección

La siguiente etapa empieza en:

```text
b5125f5742355cafd4c2bdfc0301c69b8c0e1db8
docs: define native scale test strategy
```

y termina en:

```text
v0.10-native-scale-tests
```

Después de migrar GPIO y tiempo, el proyecto aumenta la red de seguridad antes
de tocar almacenamiento y consola. La Lección 11 estudiará cómo probar `scale`
en el PC sustituyendo el HX711, incluida inicialización, factor, tara, cuentas
netas, conversión de peso y propagación de errores.

La secuencia mantiene el criterio del proyecto:

```text
cambiar una responsabilidad
→ validar
→ ampliar cobertura
→ continuar la migración
```

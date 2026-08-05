# Soluciones — Lección 10

Estas soluciones explican el razonamiento esperado. Otra respuesta puede ser
válida si respeta el hardware, el contrato y el estado histórico de `v0.9`.

---

## 1. Historia y alcance

### Solución 1.1

- Tag inicial: `v0.8-avr-gpio-backend`.
- Primer commit: `6dfefc6`, `docs: define AVR timebase strategy`.
- Tag final: `v0.9-avr-timebase`.

### Solución 1.2

El orden es:

1. `6dfefc6` — define la estrategia.
2. `3f090d6` — añade inicialización a la HAL.
3. `9ffb6f8` — crea y aísla el backend incompleto.
4. `426fa1d` — implementa milisegundos con Timer1.
5. `172f9e5` — implementa microsegundos por busy loop.
6. `0c28479` — activa el backend AVR.
7. `487840a` — registra arquitectura y validación.
8. `7489ab8` — revierte ese cierre documental.
9. `232296b` — reaplica el cierre.
10. `5e461a0` — corrige los valores finales de memoria.

### Solución 1.3

`hal_time_millis()` delegaba en `millis()` y `hal_time_delay_us()` en
`delayMicroseconds()`. Ambas funciones pertenecían al backend Arduino, no al
contrato público.

### Solución 1.4

Los milisegundos proceden de Timer1 en CTC, una ISR y un contador software de
32 bits. Los microsegundos se forman con `_delay_loop_2()` y un cálculo entero
específico de 16 MHz.

### Solución 1.5

El build mantiene `framework = arduino`. Arduino sigue aportando arranque,
`setup()`, `loop()`, Serial, EEPROM, Timer0 y tres `delay()` directos. Solo GPIO,
regiones críticas y tiempo detrás de la HAL tienen backend AVR directo.

### Solución 1.6

Git prueba que se añadió un bloque documental, se eliminó y se recuperó, sin
cambios de firmware en esos tres commits. No prueba el motivo de la reversión,
porque ni asunto ni cuerpo lo explican; asignarle una causa sería especular.

### Solución 1.7

Mantener constantes conserva el comportamiento esperado y aísla la variable
experimental: el mecanismo que genera el tiempo. Si también se cambiasen
periodos, una regresión sería más difícil de atribuir.

### Solución 1.8

Comienza en `b5125f5`, `docs: define native scale test strategy`. La etapa añade
pruebas nativas del módulo `scale` antes de continuar migrando servicios.

---

## 2. Arquitectura e inicialización

### Solución 2.1

```c
void hal_time_init(void);
uint32_t hal_time_millis(void);
void hal_time_delay_us(uint16_t microseconds);
```

### Solución 2.2

Las operaciones anteriores podían delegar en un runtime ya inicializado. El
backend AVR posee Timer1 y debe configurarlo una vez antes de ofrecer tiempo;
la API necesitaba expresar explícitamente ese ciclo de vida.

### Solución 2.3

Arduino prepara Timer0 y sus servicios antes de llamar a `setup()`. El backend
Arduino no posee otro estado que preparar, así que su inicialización correcta
es una no-op.

### Solución 2.4

Permite que el consumidor ejecute siempre la misma secuencia sin `#ifdef` ni
conocimiento de plataforma. El contrato promete que el backend quedará listo;
en una plataforma que ya lo está, cumplir la promesa no requiere instrucciones.

### Solución 2.5

`button_init()` e indicadores pueden leer el contador para guardar una marca
inicial. Si Timer1 aún no estuviese listo, esas fotografías pertenecerían a una
base inexistente o posteriormente reiniciada.

### Solución 2.6

`app.cpp` pasaría a depender del ATmega328P, de nombres de registros y de la
elección de Timer1. Cambiar a STM32 o a un fake exigiría modificar la aplicación,
rompiendo la frontera HAL.

### Solución 2.7

Antes: consumidor → `hal_time.h` → `hal_time_arduino.cpp` → Arduino. Después:
consumidor → la misma cabecera → `hal_time_avr.c` → Timer1/AVR libc. Cambia la
definición enlazada, no la llamada del consumidor.

### Solución 2.8

Demuestra que la interfaz ya expresaba las necesidades correctas. No demuestra
por sí solo que el nuevo backend funcione físicamente; para eso hacen falta
build y validación sobre el Nano.

---

## 3. Frecuencia, prescaler y compare

### Solución 3.1

`16 MHz = 16 000 000 ciclos/s`. El periodo ideal es
`1 / 16 000 000 s = 62,5 ns` por ciclo.

### Solución 3.2

`16 000 000 / 64 = 250 000 Hz`. Cada tick dura
`1 / 250 000 s = 4 us`.

### Solución 3.3

`1 ms = 1000 us`; `1000 / 4 = 250 ticks`.

### Solución 3.4

Timer1 cuenta de cero hasta TOP, ambos incluidos. Los valores 0..249 son 250
cuentas, por eso `OCR1A = 250 - 1`.

### Solución 3.5

0..250 son 251 ticks. `251 × 4 us = 1004 us`, equivalente a unos
996,016 Hz de interrupción, no 1000 Hz.

### Solución 3.6

Para 2 ms: `500 ticks`, TOP `499`. Para 10 ms: `2500 ticks`, TOP `2499`.
Ambos caben en 16 bits.

### Solución 3.7

Las fórmulas parten de 16 MHz nominales. Tolerancia inicial, temperatura y
envejecimiento del oscilador cambian la frecuencia física; el timer deriva con
su fuente.

### Solución 3.8

- `/1`: 16 000 ticks, TOP 15 999, válido.
- `/8`: 2 000 ticks, TOP 1 999, válido.
- `/64`: 250 ticks, TOP 249, válido.
- `/256`: 62,5 ticks, no exacto.
- `/1024`: 15,625 ticks, no exacto.

Los tres primeros caben en 16 bits; el proyecto elige 64.

---

## 4. CTC y registros Timer1

### Solución 4.1

Clear Timer on Compare Match hace que el contador se reinicie automáticamente
al alcanzar el valor de comparación usado como TOP. Así genera intervalos
periódicos sin que la ISR escriba `TCNT1` cada vez.

### Solución 4.2

- `TCCR1A/B`: modo, salidas compare y selección de reloj.
- `TCNT1`: cuenta actual.
- `OCR1A`: comparación y TOP en este CTC.
- `TIMSK1`: habilitación de fuentes de interrupción.
- `TIFR1`: flags de eventos pendientes.

### Solución 4.3

Los bits `CS12:0` están en `TCCR1B`. Al borrarlos quedan `000`, que selecciona
ninguna fuente de reloj; `TCNT1` deja de avanzar.

### Solución 4.4

Bits 3, 1 y 0 a uno producen `0000 1011`, es decir `0x0B` bajo esa numeración.

### Solución 4.5

La asignación completa establece una propiedad exclusiva: solo Compare A queda
habilitado. OR conservaría fuentes antiguas de overflow, captura o Compare B
que el proyecto no desea poseer.

### Solución 4.6

OCF1A tiene semántica write-one-to-clear definida por hardware. El uno no se
almacena como en RAM; ordena al periférico retirar el evento pendiente.

### Solución 4.7

Evita que una coincidencia de la configuración anterior dispare inmediatamente
una ISR al habilitar `OCIE1A`, antes de completar un intervalo nuevo controlado
por el proyecto.

### Solución 4.8

Resultado relevante: `TCCR1A = 0`, `TCCR1C = 0`, `TCNT1` comienza en 0,
`OCR1A = 249`, `TIMSK1 = _BV(OCIE1A)` y `TCCR1B` contiene WGM12+CS11+CS10.
`TIFR1` recibió la máscara de limpieza; su lectura posterior depende de eventos.

---

## 5. Interrupción y concurrencia

### Solución 5.1

Es el nombre simbólico del vector de Timer1 Compare Match A. `ISR()` lo asocia
con la función que atenderá ese evento.

### Solución 5.2

El hardware detecta igualdad, activa OCF1A y, si las habilitaciones local/global
lo permiten, la CPU termina la instrucción actual y salta al vector. La ISR
incrementa el contador y retorna al punto interrumpido.

### Solución 5.3

Mantiene pequeñas latencia, jitter y tiempo bloqueado para el flujo principal
y otras interrupciones. La aplicación puede interpretar el tick fuera del
contexto de interrupción.

### Solución 5.4

No debería imprimir por Serial, bloquear, leer muchas muestras, hacer coma
flotante ni ejecutar la FSM. Serial puede depender de interrupciones y bloquear;
una FSM larga retrasaría otras fuentes y añadiría jitter periódico.

### Solución 5.5

`OCIE1A` permite que esa fuente de Timer1 solicite servicio. El bit I de `SREG`
permite globalmente que la CPU acepte interrupciones enmascarables. Se necesitan
ambos.

### Solución 5.6

El flag queda pendiente y la ISR se ejecuta al restaurar las interrupciones.
Si solo ocurrió un compare, se conserva un incremento, aunque atendido con
latencia.

### Solución 5.7

OCF1A es un bit, no un contador de eventos. Dos o más compare matches mientras
ya está activo siguen representándose como un único pendiente; al salir solo se
atiende una ISR y se pierden ticks software.

### Solución 5.8

Una opción experimental es poner un pin HIGH al inicio y LOW al final de la ISR
y medir su ancho con analizador lógico. Debe usarse una copia de diagnóstico,
acceso GPIO mínimo y ninguna impresión Serial que altere la medida.

---

## 6. `static`, `volatile` y atomicidad

### Solución 6.1

`static` da duración estática y linkage interno; `volatile` obliga a observar
accesos asíncronos; `uint32_t` fija 32 bits no signados; el nombre identifica el
contador privado del backend.

### Solución 6.2

La ISR puede modificarla sin que el flujo principal contenga una asignación
visible. `volatile` impide que el compilador reutilice indefinidamente una copia
o elimine accesos necesarios.

### Solución 6.3

No aporta atomicidad, exclusión mutua, coherencia multibyte ni protección frente
a interrupciones. Tampoco garantiza exactitud física del reloj.

### Solución 6.4

La ruta de datos natural es de 8 bits. Mover 32 bits requiere varias lecturas de
byte e instrucciones, entre las cuales puede entrar una ISR.

### Solución 6.5

Por ejemplo, el flujo principal podría leer los bytes bajos `FF FF`, ejecutarse
el incremento a `00 00 01 00` y luego leer bytes altos nuevos. Según el orden
generado, puede construir `0x0001FFFF`, valor que nunca fue el contador completo.

### Solución 6.6

Se asigna una vez dentro de la región protegida y después solo la usa el mismo
flujo. Ninguna ISR conoce esa variable automática ni puede modificarla.

### Solución 6.7

Si la función fue llamada dentro de otra región crítica, el estado anterior ya
tenía I=0. Ejecutar siempre `sei()` rompería el anidamiento y habilitaría
interrupciones antes de tiempo.

### Solución 6.8

Podría leerse dos veces hasta obtener dos valores iguales o usar una secuencia
versionada escrita por la ISR. Es más compleja, necesita demostrar orden y aún
puede fallar bajo actualización frecuente; una región crítica de cuatro bytes
es más clara en este AVR.

---

## 7. Rollover y consumidores

### Solución 7.1

`2^32 ms = 4 294 967 296 ms`. Dividir entre 1000, 60, 60 y 24 produce
aproximadamente 49,7103 días.

### Solución 7.2

La resta modular es `0x20`, es decir 32 ms: 16 ms desde FFFFFFF0 hasta cero y
16 ms desde cero hasta 00000010.

### Solución 7.3

La suma `previous + interval` puede envolver antes de comparar y una relación
de orden ordinaria no representa bien el círculo modular. La resta calcula la
distancia transcurrida directamente.

### Solución 7.4

`button.cpp`: debounce/hold; `level_indicator.cpp`: blink crítico;
`operation_indicator.cpp`: patrones; `app.cpp`: impresión periódica;
`hx711_platform.c`: timeout del ADC.

### Solución 7.5

Debe ser menor que la mitad del rango si se quieren comparar posiciones
modulares con orden inequívoco; en este proyecto los intervalos son minúsculos
frente a `2^31` ms.

### Solución 7.6

Reiniciarlo introduciría una discontinuidad arbitraria que los consumidores
tendrían que coordinar. El rollover natural ya tiene semántica bien definida y
los módulos usan aritmética compatible.

### Solución 7.7

En la comparación temporal del indicador, porque el botón demuestra que el
backend y al menos otra resta modular siguen funcionando. Buscaría suma de
deadline, tipos signados o comparación directa específica del blink.

### Solución 7.8

El programa debe usar `uint32_t`, elegir una marca cerca de `UINT32_MAX`, avanzar
valores atravesando cero y afirmar que las diferencias esperadas son, por
ejemplo, 5, 16 y 32 ms. No necesita esperar tiempo real.

---

## 8. Bucle de microsegundos

### Solución 8.1

Lo declara `<util/delay_basic.h>`. Recibe un contador `uint16_t`.

### Solución 8.2

Hay cuatro iteraciones por microsegundo: 1 us → 4; 2 us → 8; 70 us → 280.

### Solución 8.3

Las instrucciones del bucle descendente tardan cuatro clocks por vuelta en el
AVR objetivo. No incluye el overhead de cargar el contador ni de la función
exterior.

### Solución 8.4

Se añade preparación de registros, cálculo y control de bloques. Además, si las
interrupciones están habilitadas, una ISR puede pausar el bucle y alargar tiempo
de pared.

### Solución 8.5

El contador descendente de 16 bits envuelve y ejecuta 65 536 vueltas.
`65 536 × 4 / 16 MHz = 0,016384 s`.

### Solución 8.6

La función exterior usa `while (microseconds > 0U)`. Con cero no entra, por lo
que nunca llama al primitivo.

### Solución 8.7

Uno o 70 us son pausas de protocolo pequeñas y simples. Bloquear 500 ms impediría
medir, atender la FSM y actualizar otros indicadores; para eso ya existe
temporización cooperativa por marcas.

### Solución 8.8

Conmutaría un pin inmediatamente antes y después de cada llamada y mediría
varias capturas. Registraría mínimo, máximo y jitter, indicando que el propio
GPIO y las instrucciones de instrumentación añaden overhead.

---

## 9. Bloques y preprocesador

### Solución 9.1

`65 535 / 4 = 16 383 us` mediante división entera.

### Solución 9.2

Bloques: 16 383 us y 1 us. Iteraciones: 65 532 y 4. La suma temporal solicitada
es 16 384 us.

### Solución 9.3

Cuatro bloques de 16 383 y uno de 3:
`4 × 16 383 + 3 = 65 535`. Iteraciones: cuatro veces 65 532 y finalmente 12.

### Solución 9.4

Evita que la multiplicación ocurra con solo 16 bits y desborde antes de poder
comprobar o reducir el resultado. El bloque garantiza que el resultado final
cabe, pero el tipo del intermedio también debe ser seguro.

### Solución 9.5

Comprueba durante el preprocesado si la macro no fue definida y detiene el build
con `#error`. No es una condición ejecutada en el Nano.

### Solución 9.6

Existencia y valor soportado de `F_CPU`; divisibilidad exacta para 1 ms; ajuste
de cuentas en 16 bits; ciclos enteros por us y divisibilidad por cuatro.

### Solución 9.7

Documentan los invariantes matemáticos y protegen una futura ampliación que
elimine el guard estricto. También convierten supuestos silenciosos en errores
claros.

### Solución 9.8

Sin macro se activa `F_CPU must be defined`; como `#error` no obliga al
preprocesador a dejar de analizar inmediatamente, la herramienta también puede
informar del guard estricto posterior. Con 8 MHz o una frecuencia extraña se
activa `currently requires F_CPU = 16 MHz` antes de que los checks más generales
sean relevantes para aceptar el backend.

---

## 10. Coexistencia, propiedad y build

### Solución 10.1

Timer1 sirve `hal_time_millis()` y el contador del proyecto. Timer0 permanece
bajo Arduino para `millis()`, `micros()` y `delay()`. Los microsegundos de la
HAL usan ciclos de CPU, no Timer1.

### Solución 10.2

Dos `delay(1000)` en bucles permanentes de error y un `delay(3000)` antes de la
tara automática.

### Solución 10.3

Eliminar bloqueos es otro cambio de comportamiento/arquitectura. Mantenerlos
reduce el hito a sustituir la fuente de la HAL y facilita atribuir regresiones.

### Solución 10.4

PWM D9, PWM D10, Servo basado en Timer1, input capture, otra interrupción que
reconfigure compare/prescaler y cualquier biblioteca que escriba TCCR1/TIMSK1.

### Solución 10.5

GPIO ordinario usa DDR/PORT/PIN y no necesita la unidad waveform de Timer1. El
PWM de D9/D10 sí depende de modo, TOP y compare del timer que la HAL ya posee.

### Solución 10.6

Incluye todas las fuentes, excluye `hal_gpio_arduino.cpp` y
`hal_time_arduino.cpp`; por tanto enlaza las unidades AVR que quedan incluidas.
Los entornos native aplican filtros propios.

### Solución 10.7

Con ambos aparecen multiple definitions para las tres funciones HAL. Sin ambos,
aparecen undefined references desde consumidores que piden esas funciones.

### Solución 10.8

Un PC no posee `TCCR1B`, vectores AVR ni el periférico. Las suites prueban los
consumidores enlazando fakes controlables; el backend físico se verifica por
otros planos.

---

## 11. Validación y memoria

### Solución 11.1

Botón 10, HX711 18, nivel 14 y operaciones 14: total 56, fallos 0.

### Solución 11.2

Demuestra que la lógica sobre la HAL conserva debounce, timeout, rollover,
histéresis y patrones. Reduce el riesgo de que la integración haya cambiado el
contrato observable.

### Solución 11.3

No prueba registros, valor de `OCR1A`, ejecución del vector, frecuencia física,
duración de busy loops, conflictos Timer1 ni cableado real.

### Solución 11.4

Nombres de registros/vectores, cabeceras AVR, `_delay_loop_2`, `F_CPU`, ABI
C/C++, símbolos duplicados/ausentes y ajuste de memoria del target.

### Solución 11.5

Demuestra integración funcional con HX711, botones, indicadores, Serial y
calibración. No cuantifica precisión, deriva o jitter frente a una referencia
metrológica durante largos periodos.

### Solución 11.6

RAM: `748 - 744 = +4 bytes`. Flash: `12620 - 12450 = +170 bytes`.

### Solución 11.7

`static volatile uint32_t elapsed_milliseconds` necesita exactamente cuatro
bytes de almacenamiento estático, coherente con el incremento observado.

### Solución 11.8

Ejemplo: rollover lógico → native; nombres de registros → build; periodo/jitter
→ osciloscopio; arranque/calibración → prueba física; símbolos enlazados →
build; tolerancia de pulsos HX711 → analizador lógico y prueba física.

---

## 12. Diagnóstico y alternativas

### Solución 12.1

Revisaría frecuencia real/F_CPU, bits del prescaler y valor de TOP. También si
otra biblioteca reconfiguró Timer1. Un factor exacto sugiere configuración de
reloj, no deriva térmica pequeña.

### Solución 12.2

Confirmar llamada a `hal_time_init()`, reloj seleccionado en `TCCR1B`, `TCNT1`
avanzando, `OCR1A`, flag OCF1A, máscara OCIE1A, vector enlazado y bit global I
restaurado.

### Solución 12.3

Camino ms: Timer1, ISR, lectura atómica y cálculo del timeout. Camino us: factor
de iteraciones, bloque, GPIO PD_SCK y región crítica. Medir ambos evita atribuir
todo al mismo mecanismo.

### Solución 12.4

Timer0 ya pertenece a Arduino; tocarlo mezclaría dependencias. Timer1 está libre,
es de 16 bits y resulta claro. Timer2 podría funcionar, pero se conserva para
otros usos y ofrece menos anchura.

### Solución 12.5

Podría aumentar resolución y reducir frecuencia de ISR, pero necesita combinar
overflows/compare con una lectura coherente de TCNT1. La API y pruebas serían
más complejas; el tick de 1 ms es suficiente.

### Solución 12.6

La necesidad era ofrecer milisegundos y pausas cortas detrás de una HAL. Un
scheduler añade políticas de tareas, colas y prioridades que no resuelven un
requisito existente y dificultan validar una migración incremental.

### Solución 12.7

La tolerancia y deriva del oscilador. Atomicidad corrige coherencia de memoria,
no la frecuencia física que impulsa el timer.

### Solución 12.8

Mantendría `hal_time.h` y escribiría `hal_time_stm32.c`: configuraría un timer o
tick propio, haría lectura atómica apropiada a Cortex-M e implementaría la pausa
con timer/DWT. El build enlazaría solo ese backend.

---

## 13. Integración y siguiente etapa

### Solución 13.1

Compare Timer1 → ISR incrementa ms → `button_update()` llama
`hal_time_millis()` → copia crítica → resta contra marca anterior → aplica
periodo de debounce → actualiza el evento estable.

### Solución 13.2

El driver eleva PD_SCK mediante el adaptador → pide 1 us →
`hx711_platform_delay_us()` → `hal_time_delay_us()` → calcula cuatro iteraciones
→ `_delay_loop_2()` → continúa con lectura/bajada.

### Solución 13.3

La transferencia entra en región crítica, de modo que Timer1 no interrumpe el
pulse. El flag puede atenderse al salir. La región debe durar menos de un periodo
si se quiere evitar que varios compare matches colapsen en un solo pendiente.

### Solución 13.4

El indicador conserva `if (now - previous >= interval)` y los mismos periodos.
Antes `now` procedía indirectamente de Timer0/Arduino; después procede del
contador Timer1. Regla y salida se conservan; origen del dato cambia.

### Solución 13.5

En el loop experimental, guardar una marca `previous`, consultar la HAL y
conmutar un GPIO cuando la resta alcance 1000. No tocar registros Timer1 desde
el módulo; medir el pin con analizador lógico.

### Solución 13.6

Cualquier seis entre: diseño documentado, API inicializable, CTC a 1 ms, ISR
corta, lectura atómica, rollover conservado, busy loop propio, guards, backend
seleccionado, 56 tests, build AVR, prueba física y memoria registrada.

### Solución 13.7

`scale` es una frontera funcional crítica entre driver y aplicación. Añadir
tests antes de migrar EEPROM/Serial amplía la red de seguridad y evita acumular
varias responsabilidades no cubiertas durante cambios posteriores.

### Solución 13.8

Un resumen válido debe decir que Timer1 divide 16 MHz por 64, compara en 249 y
genera una ISR por ms; esta incrementa un `uint32_t volatile`; el principal lo
lee atómicamente; el rollover se trata con resta no signada; y las pausas HX711
usan `_delay_loop_2()` por bloques, no el contador de milisegundos.

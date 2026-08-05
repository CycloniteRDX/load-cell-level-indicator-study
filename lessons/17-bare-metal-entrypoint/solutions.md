# Soluciones — Lección 17

## 1. Historia, alcance y commits

### Solución 1.1

La etapa parte de `v0.15-remove-arduino-delay`, comienza con `105afac` y termina
en `v0.16-direct-avr-entrypoint`, cuyo commit es `65be292`.

### Solución 1.2

`105afac` diseño; `2e4e426` aislamiento de build; `aced3d9` implementación;
`28aac93` entorno temporal; `b652331` selección de producción; `2a50327`
validación documental; `65be292` merge.

### Solución 1.3

Se añade `docs/avr-entrypoint-notes.md`, se modifica `docs/project-seed.md`, se
modifica `platformio.ini`, `src/main.cpp` se renombra a
`src/main_arduino.cpp` y se añade `src/main_avr.cpp`.

### Solución 1.4

El contenido C++ no cambia, pero el nombre convierte una dependencia implícita
en una implementación identificable y seleccionable. Permite conservar la
referencia Arduino y excluirla del build directo sin confundirla con el nuevo
punto de entrada.

### Solución 1.5

Permite compilar, cargar y probar la alternativa sin sustituir inmediatamente
la producción conocida. Así se puede volver a la referencia y atribuir fallos
al cambio de entry point.

### Solución 1.6

`aced3d9 — feat: add direct AVR entry point`.

### Solución 1.7

El primer padre es `a20ab4f`, estado de `main` en `v0.15`. El segundo es
`2a50327`, punta de la rama con los seis cambios del hito. El merge integra esa
rama sin reescribir su secuencia.

### Solución 1.8

Una respuesta válida relaciona: estrategia con revisión documental;
aislamiento con diff/filtros; implementación con fuente; entorno con build;
selección con build y ELF; validación con hardware/memoria; merge con topología
Git.

---

## 2. Bootloader, runtime, framework y aplicación

### Solución 2.1

El bootloader acepta cargas y salta a la aplicación. El runtime prepara ABI,
memoria y llamada a `main()`. Arduino Core aportaba el modelo `init()`,
`setup()` y `loop()` además de sus APIs.

### Solución 2.2

`reset → bootloader → startup AVR → main() → sei() → app_init()`.

### Solución 2.3

El `main()` aportado por Arduino Core.

### Solución 2.4

El vector de reset y las rutinas previas pertenecen al startup estándar que
continúa enlazado. El hito sustituye únicamente el `main()` del framework y su
modelo de callbacks.

### Solución 2.5

Carga serie: bootloader. Copiar `.data`: runtime. Configurar Timer1: HAL de
tiempo durante `app_init()`. Repetir `app_update()`: `main_avr.cpp`.

### Solución 2.6

En esta placa puede ejecutarse primero el bootloader. Después el vector de
aplicación entra en el startup, que prepara el entorno C/C++, y solo entonces
llama a `main()`.

### Solución 2.7

Se reemplaza `Arduino main() → init() → setup()/loop()` por
`project main() → sei() → app_init()/app_update()`.

### Solución 2.8

Arduino: `reset → bootloader → runtime → Core main → init → setup → app_init →
loop → app_update → loop → app_update`. Directa: `reset → bootloader → runtime
→ main_avr → sei → app_init → app_update → app_update`.

---

## 3. Lectura de `main_avr.cpp`

### Solución 3.1

```cpp
int main(void)
```

### Solución 3.2

`int` declara el tipo de retorno, `main` identifica el punto de entrada del
programa y `(void)` expresa ausencia de parámetros en esa forma.

### Solución 3.3

La extensión determina el frontend C++. El archivo incluye una interfaz
implementada en C++ y usa `true`; que el estilo sea procedural no lo convierte
en C.

### Solución 3.4

No. `main` tiene tratamiento especial como punto de entrada. `extern "C"` se
necesita en interfaces C ordinarias consumidas desde C++, no para redeclarar la
función especial.

### Solución 3.5

Una vez, antes del `while (true)`.

### Solución 3.6

Reemplaza las invocaciones repetidas que Arduino Core hacía a `loop()`, cuyo
cuerpo llamaba a `app_update()`.

### Solución 3.7

Se reinicializarían periféricos y estados en cada vuelta, se repetirían mensajes
y tara inicial, y la aplicación difícilmente alcanzaría operación estable.

### Solución 3.8

Includes: infraestructura de interrupciones e interfaz de aplicación. `main`:
ciclo de vida. `sei`: permiso global. `app_init`: inicialización única.
`while`: superloop. `app_update`: iteración de lógica.

---

## 4. Interrupciones y orden de inicialización

### Solución 4.1

`<avr/interrupt.h>`.

### Solución 4.2

El bit I, permiso global de interrupciones, dentro de `SREG`.

### Solución 4.3

`TIMER1_COMPA_vect` para el milisegundo y `USART_RX_vect` para recepción serie.

### Solución 4.4

Solo abre el permiso global. Los registros de modo, frecuencia, flags y bits de
habilitación individual siguen siendo responsabilidad de `hal_time_init()` y
`hal_serial_init()`.

### Solución 4.5

`OCIE1A` para Timer1 Compare Match A y `RXCIE0` para USART0 RX Complete.

### Solución 4.6

`app_init()` configura Timer1 y luego pide 3000 ms. La función espera a que
cambie el contador. Con I=0 la ISR no corre, el contador permanece fijo y la
función nunca retorna; `sei()` se vuelve inalcanzable.

### Solución 4.7

Porque las fuentes individuales aún están deshabilitadas hasta que cada backend
termina su configuración. Permiso global por sí solo no fuerza esas ISR.

### Solución 4.8

Solo hay ISR si global=1, periférico=1 y existe evento pendiente. Las otras tres
combinaciones de permisos bloquean la ejecución aunque el evento exista.

---

## 5. Runtime, `.data`, `.bss` y C++

### Solución 5.1

Tabla de vectores, stack, registro cero/ABI, copia de `.data`, borrado de
`.bss`, constructores globales y llamada a `main()` son ejemplos válidos.

### Solución 5.2

`.data` recibe valores no nulos predefinidos copiados desde Flash a SRAM.
`.bss` reserva objetos estáticos sin inicializador efectivo y los pone a cero.

### Solución 5.3

Variables que el lenguaje garantiza inicialmente a cero comenzarían con valores
indeterminados, pudiendo activar estados, contadores o flags incorrectos.

### Solución 5.4

En la imagen de Flash; el startup lo copia a la dirección de SRAM del objeto.

### Solución 5.5

Después de preparar las secciones necesarias y antes de llamar a `main()`.

### Solución 5.6

El compilador y las unidades existentes aún dependen de ABI, startup, secciones
y posibles rutinas auxiliares. La ausencia de clases complejas reduce coste,
pero no elimina esas precondiciones.

### Solución 5.7

El primero evita los archivos de startup y el segundo evita bibliotecas estándar
del enlace. No se usan porque sustituirían otra capa y obligarían al proyecto a
reimplementar responsabilidades fuera del alcance.

### Solución 5.8

Por ejemplo `static uint8_t initialized = 0x5A;` para `.data` y
`static uint8_t zeroed;` para `.bss`; al inicio deben valer 0x5A y 0.

---

## 6. Timer0, Timer1 y bootloader

### Solución 6.1

Arduino usaba Timer0; el proyecto usa Timer1 en modo CTC.

### Solución 6.2

La configuración procedía de Arduino `init()`. Producción ya no llama esa
función ni usa `millis()`, `micros()` o `delay()` del Core.

### Solución 6.3

No. Que esté libre de la configuración Arduino solo significa que el firmware
actual no lo usa. Reservarlo exigiría una decisión explícita futura.

### Solución 6.4

No. Compilar otra aplicación no borra automáticamente la sección de bootloader.

### Solución 6.5

PlatformIO/AVRDUDE abre el puerto, resetea la placa, el bootloader recibe y
escribe la aplicación, después salta a su vector y el runtime llama a `main()`.

### Solución 6.6

Que ambos formatos de aplicación pueden cargarse por el mismo bootloader y que
alternar entre ellos no lo sustituye ni rompe el camino de despliegue.

### Solución 6.7

La carga normal escribe la región de aplicación. Los fuses son configuración
no volátil separada que controla reloj, boot y otras propiedades; el hito no los
modifica.

### Solución 6.8

Cargar y observar banner; reset manual y repetir; abrir monitor y repetir;
cortar alimentación, esperar y reconectar; comprobar tara, comandos y
persistencia después de cada ruta.

---

## 7. Entornos PlatformIO y filtros

### Solución 7.1

`nanoatmega328new`.

### Solución 7.2

`platform = atmelavr`, `board = nanoatmega328new` y
`monitor_speed = 115200`.

### Solución 7.3

`framework = arduino`.

### Solución 7.4

`platform` selecciona ecosistema y herramientas; `board` aporta parámetros de
la placa/MCU y carga; `framework` añade un modelo de software como Arduino.

### Solución 7.5

`main_arduino.cpp`, `hal_gpio_arduino.cpp`, `hal_time_arduino.cpp`,
`hal_storage_arduino.cpp` y `hal_serial_arduino.cpp`.

### Solución 7.6

`main_avr.cpp`.

### Solución 7.7

Para que la comparación solo cambie el entry point/Core. Ambos usan los mismos
backends AVR ya seleccionados en hitos anteriores.

### Solución 7.8

Directo: `main_avr` más GPIO/time/storage/serial AVR. Referencia:
`main_arduino` y Core, pero las mismas cuatro implementaciones AVR de HAL.

---

## 8. Linkage, selección y arquitectura

### Solución 8.1

El archivo puede existir en el repositorio. Solo se vuelve objeto si el build lo
compila y solo contribuye al ELF si el linker lo incorpora y no lo elimina.

### Solución 8.2

Símbolos duplicados o conflicto del modelo de entrada, normalmente alrededor de
`main()` y de las expectativas `setup()`/`loop()`.

### Solución 8.3

Define callbacks `setup()` y `loop()`. El `main()` real lo aporta Arduino Core y
es quien invoca esos callbacks.

### Solución 8.4

En las cabeceras de módulos C consumidos desde C++, para evitar name mangling y
conservar símbolos compatibles.

### Solución 8.5

`main_avr.cpp`, `app.h` y `app.cpp` son C++; se enlazan con sus nombres C++ de
forma coherente. Las fronteras C ya tenían sus guardas desde hitos anteriores.

### Solución 8.6

Ninguno. Cambian configuración, documentación y entry points.

### Solución 8.7

Que la aplicación está desacoplada del framework: la misma API de ciclo de vida
puede ser llamada por Arduino o por un `main()` propio.

### Solución 8.8

Una respuesta válida muestra `main_avr → app`; desde `app`, `console →
hal_serial_avr`, `scale → hx711_driver`, y ramas a `hal_gpio_avr`,
`hal_time_avr/delay` y `hal_storage_avr`.

---

## 9. Build, ELF y LTO

### Solución 9.1

Compilar transforma cada unidad en código objeto. Enlazar resuelve símbolos,
elige secciones y produce el ejecutable final.

### Solución 9.2

Includes ausentes, errores de tipos/sintaxis, símbolos sin definir,
definiciones duplicadas y selección incorrecta de fuentes son válidos.

### Solución 9.3

Un `main()` y dos ISR relevantes.

### Solución 9.4

En la evidencia del tag aparecen `__vector_11` y `__vector_18`.

### Solución 9.5

`src/` muestra posibilidades. El ELF muestra qué código y símbolos llegaron al
binario real después de filtros, compilación, LTO y enlace.

### Solución 9.6

El optimizador puede sustituir una llamada por el cuerpo de la función y luego
eliminar el símbolo independiente. La conducta permanece dentro del llamador.

### Solución 9.7

Por ejemplo `setup`, `loop`, `initVariant`, `serialEventRun`, símbolos Timer0,
HardwareSerial y el objeto global Serial.

### Solución 9.8

Comprobar un solo `main`, vectores requeridos, ausencia de familias Arduino,
mapa/secciones y memoria; interpretar nombres de funciones del proyecto con
cautela por LTO y confirmar con prueba funcional.

---

## 10. Validación física y regresión

### Solución 10.1

Ocho suites y 177 tests.

### Solución 10.2

10 botón, 18 HX711, 14 nivel, 14 operación, 32 scale, 40 almacenamiento, 43
consola y 6 espera; suman 177.

### Solución 10.3

El bucle es infinito y probarlo exigiría una salida o instrumentación artificial.
Fuente, build, ELF y hardware observan más directamente los riesgos sin añadir
hooks de producción.

### Solución 10.4

Que el orden real permita a Timer1 interrumpir durante la espera inicial y a
USART0 recibir en el microcontrolador con sus registros y vectores verdaderos.

### Solución 10.5

Cualquier cinco de: banner, retardo inicial, tara, Timer1, UART TX/RX, comandos,
botones, LEDs, HX711, peso, calibración, EEPROM, reset y ciclo de alimentación.

### Solución 10.6

Las suites sustituyen hardware y no ejecutan el entry point ni el startup del
ELF Nano. Pueden pasar aunque el build de placa no arranque.

### Solución 10.7

Regresión: 177 tests. Integración: funcionamiento conjunto en Nano. Despliegue:
cargas alternadas y resets. Persistencia: calibración conservada en EEPROM.

### Solución 10.8

Una matriz válida cruza carga/reset/power-cycle con banner y tara; comandos
dentro/fuera de busy state; escritura/reinicio/lectura EEPROM; estados y
parpadeo de LEDs.

---

## 11. Memoria, bare-metal y dependencias

### Solución 11.1

Arduino: 203 bytes SRAM y 11.664 bytes Flash. Directo: 194 bytes SRAM y 11.356
bytes Flash.

### Solución 11.2

194−203 = −9 bytes SRAM. 11.356−11.664 = −308 bytes Flash.

### Solución 11.3

El linker ya extrae solo código usado y LTO reorganiza/elimina piezas. La cifra
es la diferencia marginal entre dos configuraciones de este programa concreto.

### Solución 11.4

Firmware sin SO ni framework Arduino, con `main()` y backends de hardware del
proyecto, pero conservando toolchain, runtime AVR, metadatos y bootloader.

### Solución 11.5

PlatformIO, plataforma Atmel AVR, AVR-GCC, AVR-LibC, metadata Nano, AVRDUDE y
bootloader son ejemplos.

### Solución 11.6

PlatformIO/plataforma/GCC: toolchain; AVR-LibC/startup: runtime; definición de
placa: metadata; AVRDUDE y bootloader: despliegue.

### Solución 11.7

La dependencia de aplicación define APIs y modelo de ejecución usados por el
código. La de toolchain transforma y enlaza el código, pero no impone por sí
sola `setup()`, `loop()` o `Serial`.

### Solución 11.8

Ejemplo: “Producción usa un `main()` propio y backends AVR directos sin Arduino
Core; mantiene AVR-GCC/AVR-LibC, PlatformIO, los metadatos Nano y su bootloader”.

---

## 12. Riesgos, no objetivos y documentación

### Solución 12.1

Por ejemplo: no custom startup, no linker script, no cambio de fuses, no ISP,
no watchdog, no scheduler, no conversión total a C y no rediseño no bloqueante.

### Solución 12.2

Falta `sei()`: bloqueo en cuenta atrás. Dos entry points: fallo de enlace. Core
retenido: símbolos Arduino y consumo de memoria inesperados.

### Solución 12.3

Cambiaría simultáneamente layout, startup y entrada. Un fallo podría proceder de
cualquiera, haciendo más difícil comparar con la referencia y aislar la causa.

### Solución 12.4

La frase “The relevant project interrupt symbols are:” aparece dos veces
consecutivas en la sección de validación de enlace.

### Solución 12.5

Es texto Markdown repetido. Las definiciones ejecutables se verifican en fuentes
y ELF, donde solo debe existir un vector de cada clase.

### Solución 12.6

Confirmaría carga y reset, inspeccionaría un único `main`, vectores y mapa,
revisaría `sei()`/orden, observaría TX con instrumento y comprobaría si existe
un reset loop o bloqueo en la espera.

### Solución 12.7

Un hito de watchdog podría definir política de timeout, inicialización temprana,
reset cause y tests. Uno de sueño debería definir wake sources y energía. Ambos
alteran comportamiento y merecen evidencia separada.

### Solución 12.8

Primero distinguir sin banner, banner sin cuenta atrás y cuenta atrás sin tara.
Después revisar carga/reset; `main`/`sei`/Timer1; respuesta HX711; mensajes de
error; y finalmente lógica de tara y persistencia.

---

## 13. Síntesis y modificación controlada

### Solución 13.1

Se aísla el callback Arduino como referencia. Se añade un `main()` que habilita
interrupciones, inicializa una vez y ejecuta el superloop. Producción elimina
Arduino Core conservando runtime, bootloader y comportamiento.

### Solución 13.2

Reset entra al bootloader, luego startup y `main_avr`; `sei()` y `app_init()`
configuran HAL. El superloop llama a `app_update`, que solicita a `scale`, esta
al driver HX711 y el driver a GPIO/tiempo AVR.

### Solución 13.3

Primero se decide, luego se separa la referencia, se implementa la alternativa,
se crea un entorno de prueba, se selecciona solo tras validar y finalmente se
registra evidencia. El merge integra una secuencia auditable.

### Solución 13.4

En AVR tras reset no debe suponerse ese estado. Aunque otro startup lo hiciese,
llamar explícitamente a `sei()` documenta y establece la precondición del
proyecto; solo sería redundante, no sustituto de los bits periféricos.

### Solución 13.5

Unitarios protegen lógica aislada; ELF confirma selección y símbolos; hardware
confirma startup, interrupciones, bootloader y periféricos reales. Son evidencias
complementarias.

### Solución 13.6

La primera salida puede aparecer antes de la espera según el orden interno, pero
el bloqueo estable ocurre en `hal_time_delay_ms(3000UL)` porque
`elapsed_milliseconds` no avanza sin ISR global.

### Solución 13.7

El resultado exacto depende del builder, pero se espera conflicto de modelo o
definición de `main`. La práctica debe hacerse en una copia y registrar el log,
no asumir el texto del error.

### Solución 13.8

`v0.16` cierra la retirada técnica de Arduino Core. `v1.0` es el hito de
integración y declaración del prototipo funcional; esa decisión de producto y
su documentación pertenecen a la siguiente etapa.

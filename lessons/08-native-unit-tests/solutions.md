# Soluciones — Lección 08

Estas respuestas desarrollan el razonamiento. Una formulación distinta es
correcta si conserva el contrato y distingue lo simulado de lo físico.

---

## 1. Historia y alcance

### Solución 1.1

La etapa parte de `v0.6-project-hal`; su primer cambio es `7dcaf4e`,
`docs: define native unit test strategy`; y termina en
`v0.7-native-unit-tests`, cuyo commit es `c30da21`.

### Solución 1.2

El orden es:

1. `7dcaf4e` — estrategia.
2. `dae4449` — fundación del botón.
3. `10afc08` — debounce y hold.
4. `0bad2ef` — fundación HX711.
5. `1874422` — errores, ganancia y potencia.
6. `f8abf31` — indicador de nivel.
7. `e660f8a` — indicador de operaciones.
8. `c30da21` — cobertura final documentada.

### Solución 1.3

Primero se fija qué se quiere probar, con qué herramientas, qué queda fuera y
cuándo se considerará terminada la rama. Esto reduce cambios improvisados y
permite evaluar después si la implementación cumple el propósito.

### Solución 1.4

Hay cuatro suites y 56 tests: 10 del botón, 18 del HX711, 14 del indicador de
nivel y 14 del indicador de operaciones.

### Solución 1.5

Se prueban `button.cpp`, `hx711_driver.c`, `level_indicator.cpp` y
`operation_indicator.cpp`.

### Solución 1.6

Demuestra que la HAL y las interfaces existentes ya ofrecían costuras de
sustitución suficientes. Los tests pueden enlazar el código real con fakes sin
añadir bifurcaciones de test ni alterar el comportamiento entregado.

### Solución 1.7

Entre los no objetivos están: reemplazar backends Arduino, eliminar el
framework, acceder directamente a registros, probar EEPROM, probar Serial,
añadir CI, reorganizar todo `src/`, convertir todo a C o simular el montaje
físico completo.

### Solución 1.8

Los tests crean una línea base antes de cambiar la implementación GPIO. Cuando
se introduzcan `DDRx`, `PORTx` y `PINx`, las reglas superiores del botón, HX711
e indicadores seguirán comprobadas. Esto ayuda a separar una regresión lógica
de un fallo del backend nuevo.

---

## 2. Unidad, native e integración

### Solución 2.1

Es la ejecución aislada de un módulo de producción mediante su interfaz pública,
sustituyendo dependencias externas por implementaciones controlables y
comprobando su comportamiento con expectativas automáticas.

### Solución 2.2

Significa que el ejecutable se compila para el ordenador anfitrión con su GCC y
se ejecuta como un programa del sistema operativo. No se carga al Nano.

### Solución 2.3

No. Compilan una selección portable de C/C++ para el host. Las fuentes Arduino y
AVR quedan excluidas mediante filtros.

### Solución 2.4

Es una función `static`, privada a su unidad de traducción. Además, interesa
probar el contrato público del botón, no acoplar la suite a un detalle interno
que podría refactorizarse sin cambiar comportamiento.

### Solución 2.5

Es una validación de build para el target AVR. Comprueba preprocesado,
compilación y enlazado del producto, pero no ejecuta la lógica ni valida el
hardware físico.

### Solución 2.6

Por ejemplo: ejecución rápida, ausencia de placa, tiempo simulado instantáneo,
estímulos repetibles, fronteras exactas y código de salida automatizable.

### Solución 2.7

Por ejemplo: CPU y conjunto de instrucciones, tamaños/alineamiento de tipos,
toolchain, registros, temporización, memoria disponible y presencia de un
sistema operativo.

### Solución 2.8

Porque no reproduce el backend real, tensiones, cableado, ruido, timing físico,
interrupciones AVR, alimentación, ADC ni mecánica. También podría existir un
error en el propio fake o en la expectativa.

---

## 3. HAL y dobles de prueba

### Solución 3.1

Es una frontera donde se puede seleccionar otra implementación sin editar el
consumidor. Aquí son las cabeceras HAL o `hx711_platform.h` cuyos símbolos puede
definir un backend real o falso.

### Solución 3.2

Es una implementación pequeña y funcional de una dependencia, construida para
que el test controle entradas y observe salidas de forma determinista.

### Solución 3.3

Actúan como stub al devolver niveles y tiempos prefijados, y como spy al contar
pulsos, entradas críticas, salidas críticas y delays, o al guardar estados de
LED.

### Solución 3.4

La cara de control contiene `fake_hal_reset`, `fake_hal_set_time_ms`,
`fake_hal_set_pin_input` y getters. La cara de producción define
`hal_gpio_*` y `hal_time_*`, que son los símbolos que consume `button.cpp`.

### Solución 3.5

Porque es una operación exclusiva del banco de pruebas. Acoplar producción a
ella contaminaría el contrato, impediría usar el backend real sin condicionales
y haría que el producto conociera cómo se prueba.

### Solución 3.6

En producción: `button.cpp → hal_gpio.h → hal_gpio_arduino.cpp → Arduino → pin`.
En native: `button.cpp → hal_gpio.h → fake_hal.cpp → array de niveles`.

### Solución 3.7

Ambos definirían los mismos símbolos, como `hal_gpio_read`. El enlazador debería
informar de definiciones múltiples; además se perdería una selección inequívoca
del backend.

### Solución 3.8

Solo modela las observaciones necesarias para el protocolo: ready, bits, flancos,
tiempo, región crítica y delays solicitados. No modela tensiones, ruido, reloj
analógico, consumo, settling, oscilador ni tolerancias físicas.

---

## 4. Configuración y enlazado

### Solución 4.1

`nanoatmega328new`, `native_button`, `native_hx711`,
`native_level_indicator` y `native_operation_indicator`.

### Solución 4.2

Selecciona la suite de `test/` que ejecuta el entorno, por ejemplo
`test_button`. No elige el archivo de producción.

### Solución 4.3

Permite incorporar fuentes de `src/` al ejecutable de pruebas. Después,
`build_src_filter` decide cuáles.

### Solución 4.4

`-<*>` excluye inicialmente todas las fuentes bajo `src/`; `+<button.cpp>`
reincorpora únicamente la unidad real del botón.

### Solución 4.5

Añade `src/` a las rutas de búsqueda de cabeceras para el preprocesador. No
incluye ni compila automáticamente todos sus `.c` o `.cpp`.

### Solución 4.6

`test_main.c`, `fake_hx711_platform.c`, `hx711_driver.c` y las fuentes de Unity,
además de las cabeceras consumidas durante el preprocesado.

### Solución 4.7

Introducirían el punto de entrada Arduino y una red amplia de dependencias no
necesaria. La suite dejaría de aislar el módulo y podría requerir Serial, EEPROM,
backends reales y otros símbolos.

### Solución 4.8

Botón: `button.cpp`; HX711: `hx711_driver.c`; nivel:
`level_indicator.cpp`; operaciones: `operation_indicator.cpp`.

---

## 5. Unity, AAA y aislamiento

### Solución 5.1

`UNITY_BEGIN()` inicializa el runner. `UNITY_END()` cierra, imprime el resumen y
devuelve un resultado que indica éxito o fallo del ejecutable.

### Solución 5.2

Registra y ejecuta un caso concreto, rodeándolo del ciclo `setUp → test →
tearDown`.

### Solución 5.3

Antes de cada caso, no una sola vez por suite. Así cada test parte del estado
reiniciado.

### Solución 5.4

No hay hardware, memoria dinámica, ficheros ni otros recursos que liberar. Todo
el estado persistente se restaura en `setUp()` mediante los resets.

### Solución 5.5

Preparar, actuar y comprobar.

### Solución 5.6

Arrange: inicializar botón, tiempo y nivel del pin. Act: llamar a
`button_was_pressed()`. Assert: comprobar `false` antes de la frontera y `true`
cuando el nivel lleva estable el debounce completo.

### Solución 5.7

No. Varias aserciones pueden describir una sola propiedad compuesta, como una
inicialización. Deben mantener un fallo localizable y no mezclar comportamientos
independientes sin necesidad.

### Solución 5.8

Un caso podría depender del orden: encontrar un LED ya encendido, un reloj
avanzado o un pin configurado por el anterior. Aparecerían fallos intermitentes
o tests que solo pasan al ejecutar la suite completa.

---

## 6. Tiempo simulado y rollover

### Solución 6.1

En la variable `static uint32_t current_time_ms` de `fake_hal.cpp`.

### Solución 6.2

Porque se suma 1000 a una variable. No se llama a una espera del sistema
operativo ni se consume tiempo físico proporcional.

### Solución 6.3

A 39 ms todavía debe devolver `false`; exactamente a 40 ms debe aceptar la
transición y devolver el evento una vez.

### Solución 6.4

`UINT32_MAX - 20` es `0xFFFFFFEB`. Al sumar 40 se obtiene, módulo \(2^{32}\),
`19` (`0x00000013`). Hay 20 incrementos hasta el máximo y 20 más después del
rollover contando correctamente la aritmética modular.

### Solución 6.5

La resta `now - then` en un tipo sin signo produce el tiempo transcurrido módulo
\(2^{32}\), siempre que el intervalo relevante no exceda el rango ambiguo del
contador.

### Solución 6.6

Hace avanzar el reloj simulado en cada consulta a `millis()`. Así un bucle de
espera del driver no queda infinito y alcanza de forma determinista el timeout.

### Solución 6.7

No. Solo cambia la variable temporal. El test debe llamar después a
`operation_indicator_update()`, igual que el superloop debe ejecutar el módulo.

### Solución 6.8

Entrar en `VERY_LOW` en un instante conocido; avanzar 249 ms y comprobar que el
LED conserva su fase; avanzar 1 ms, llamar a `update_visual()` y comprobar que
la fase cambia.

---

## 7. Suite del botón

### Solución 7.1

Con pull-up, `true/HIGH` es liberado y `false/LOW` es pulsado.

### Solución 7.2

32 pines, indexados de 0 a 31.

### Solución 7.3

El modo comprueba qué configuración solicitó el módulo; el nivel representa el
estímulo leído. Un pin puede estar configurado como pull-up y, aun así, el test
debe poder simular que externamente se lleva a bajo.

### Solución 7.4

Tras `button_init()`, se consulta `fake_hal_get_pin_mode(pin)` y se compara con
`FAKE_GPIO_MODE_INPUT_PULLUP`.

### Solución 7.5

Por ejemplo: LOW en 100 ms, HIGH en 110, LOW en 120 y permanecer LOW hasta 160.
Cada cambio reinicia el debounce; solo al completar 40 ms desde el último cambio
se acepta una pulsación.

### Solución 7.6

El campo `hold_event_reported` se establece tras informar el hold y bloquea
nuevos eventos hasta la liberación.

### Solución 7.7

Porque la liberación rearma `hold_event_reported`. Sin probarla, un error podría
permitir solo un hold durante toda la vida del objeto o producir varios sin
soltar.

### Solución 7.8

Ejemplo: inicializar con el pin ya pulsado, mantenerlo más del hold y definir si
debe generar evento según el contrato. Otra opción es `hold_ms = 0` y comprobar
la frontera explícita. Primero debe decidirse la semántica deseada.

---

## 8. Modelo falso del HX711

### Solución 8.1

El pin de datos configurado y el pin de reloj configurado.

### Solución 8.2

Ready falso significa que `DOUT` está alto fuera de una transferencia. El HX711
indica dato disponible llevando `DOUT` a bajo.

### Solución 8.3

Para conservar solo los 24 bits que el chip puede entregar y descartar cualquier
parte alta del valor de 32 bits usado por el test.

### Solución 8.4

Con índice cero, la posición es `23 - 0 = 23`. Se desplaza la palabra 23 bits,
se aplica `& 1` y se convierte el resultado a booleano.

### Solución 8.5

El flanco de bajo a alto de `PD_SCK`, mientras se está dentro de la región
crítica de lectura.

### Solución 8.6

Cada región crítica representa una nueva trama de lectura. Reiniciar índice y
conteo evita mezclar los pulsos de operaciones anteriores.

### Solución 8.7

Cuenta entradas y salidas, guarda el estado simulado que se devolvió al entrar y
el estado que el driver entregó al salir, y registra si la transferencia estaba
protegida.

### Solución 8.8

Si devolviera bits LSB-first y la expectativa también se calculase LSB-first,
podrían aceptar un protocolo incorrecto. Si contase ambos flancos pero los tests
esperasen cifras basadas en ambos, ocultaría un número real de pulsos erróneo.

---

## 9. Suite del driver HX711

### Solución 9.1

18 tests.

### Solución 9.2

25: canal A, ganancia 128; 26: canal B, ganancia 32; 27: canal A, ganancia 64.

### Solución 9.3

`-1`, porque los 24 bits son todos uno y se extiende el bit de signo al entero
de 32 bits.

### Solución 9.4

Es el mínimo de un entero con signo de 24 bits, \(-2^{23}\). Prueba la frontera
en la que solo el bit de signo está activo y todos los bits inferiores son cero.

### Solución 9.5

Debe conservar el valor anterior; el test verifica que el driver no publica un
dato parcial o inválido cuando devuelve timeout.

### Solución 9.6

Si no puede completar la lectura necesaria para aplicar la nueva selección, el
objeto debe seguir describiendo la configuración anterior. Estado software y
estado efectivo no deben divergir silenciosamente.

### Solución 9.7

`power_down()` solicita 70 microsegundos y deja reloj alto; `power_up()` por
defecto baja el reloj sin leer; `power_up()` con ganancia no predeterminada la
reaplica.

### Solución 9.8

Comprobar sobre el chip real la transición de `PD_SCK`, el tiempo alto, consumo
o estado de potencia, ready y recuperación de lecturas con la ganancia prevista.

---

## 10. Suite del indicador de nivel

### Solución 10.1

14 tests.

### Solución 10.2

`UNKNOWN` con los tres LED apagados.

### Solución 10.3

Sin estado previo, 100 g pertenece a `LOW`. Una vez dentro de `VERY_LOW`, la
histéresis exige subir hasta 120 g para salir, evitando oscilación cerca de 100.

### Solución 10.4

81 g conserva `LOW`; 80 g cambia a `VERY_LOW`.

### Solución 10.5

La clasificación depende del estado anterior. Reiniciar a `UNKNOWN` garantiza
que cada frontera inicial se evalúe como entrada nueva, no mediante reglas de
histéresis heredadas de la comprobación anterior.

### Solución 10.6

A 249 ms conserva la fase inicial encendida; a 250 ms alterna a apagado tras
llamar a la actualización visual.

### Solución 10.7

Para demostrar que la máquina no obliga a pasar por todos los estados
intermedios. Un cambio grande de peso debe clasificar directamente el valor y
actualizar la salida correcta.

### Solución 10.8

Una tabla posible, según dirección, es:

| Estado de origen | Frontera | Destino |
| --- | ---: | --- |
| `VERY_LOW` | 120 hacia arriba | `LOW` |
| `LOW` | 80 hacia abajo | `VERY_LOW` |
| `LOW` | 520 hacia arriba | `MEDIUM` |
| `MEDIUM` | 480 hacia abajo | `LOW` |
| `MEDIUM` | 1020 hacia arriba | `HIGH` |
| `HIGH` | 980 hacia abajo | `MEDIUM` |

---

## 11. Suite del indicador de operaciones

### Solución 11.1

14 tests.

### Solución 11.2

`OPERATION_INDICATOR_TARE`.

### Solución 11.3

Un modo persistente permanece hasta otra orden y puede parpadear
indefinidamente. Un patrón temporal tiene un número finito de transiciones,
mantiene `temporary_active` y al terminar libera o restaura otro modo.

### Solución 11.4

Todos los LED empiezan encendidos, pasan a apagados, vuelven a encendidos y
terminan apagados, con dos destellos y liberación del estado temporal.

### Solución 11.5

El LED alto alterna para producir tres destellos. Al terminar, se desactiva el
patrón temporal y se aplica el modo de retorno solicitado: cero, tara o ninguno.

### Solución 11.6

Son dos contratos distintos. `clear()` cancela y deja sin indicación; `set_mode`
cancela y establece inmediatamente un modo persistente. Un camino podría estar
correcto y el otro conservar contadores o flags antiguos.

### Solución 11.7

Debe apagar salidas, no iniciar parpadeo y no dejar un patrón temporal activo.
Es un comportamiento seguro y definido ante un valor fuera del enum.

### Solución 11.8

Recorrer exactamente los tres intervalos que completan la secuencia esperada y
después avanzar otro periodo. La expectativa final debe seguir apagada e
inactiva; una transición extra volvería a encender los LED y fallaría.

---

## 12. Cobertura, límites y diagnóstico

### Solución 12.1

\(10 + 18 + 14 + 14 = 56\).

### Solución 12.2

No. La documentación enumera casos y comportamientos; no registra un porcentaje
instrumentado de líneas, ramas o condiciones.

### Solución 12.3

Ejecutar una línea no demuestra que su resultado se haya comprobado, que todas
las combinaciones y fronteras se hayan cubierto, que las expectativas sean
correctas ni que el fake represente fielmente el entorno.

### Solución 12.4

Por ejemplo: tensiones de GPIO, timing de pulsos, ruido del ADC, rebote eléctrico,
consumo, persistencia EEPROM, cableado LED y mecánica de la célula.

### Solución 12.5

La comparación de frontera: `< debounce_ms` frente a `<=`, la marca temporal
que se actualiza en la transición y el instante exacto preparado por el test.

### Solución 12.6

Se han seleccionado simultáneamente dos backends que definen el mismo contrato,
normalmente el fake y `hal_gpio_arduino.cpp`.

### Solución 12.7

Backend GPIO real y su selección de build; correspondencia de pin y registros;
cableado, polaridad y resistencia del LED. También alimentación y estado físico
del pin.

### Solución 12.8

Porque el fallo puede estar en la expectativa, la preparación, el fake o el
build. Cambiar producción para satisfacer un test incorrecto introduciría una
regresión real y ocultaría la causa.

---

## 13. Diseño, práctica y siguiente etapa

### Solución 13.1

Que la dependencia temporal está explícita detrás de un contrato pequeño. El
módulo no posee el reloj ni llama directamente a Arduino, por lo que otra
implementación puede suministrar el mismo dato.

### Solución 13.2

Cada caso tendría que esperar tres segundos reales o introducir condicionales de
test. La suite sería lenta y las fronteras difíciles de controlar. Comparar
marcas temporales permite avanzar el reloj como dato.

### Solución 13.3

Cada módulo necesita una observabilidad pequeña y distinta. Un fake universal
acoplaría suites, acumularía estado no usado y haría más difícil saber qué
contrato necesita realmente cada unidad.

### Solución 13.4

Cuando varias suites repitan la misma semántica estable, los cambios tengan que
sincronizarse y la extracción reduzca complejidad total sin convertir el soporte
en un framework genérico prematuro.

### Solución 13.5

```bash
pio test -e native_button
pio test -e native_hx711
pio test -e native_level_indicator
pio test -e native_operation_indicator
pio run -e nanoatmega328new
```

### Solución 13.6

Ejemplo: cambiar temporalmente en `level_indicator.cpp` la salida de
`VERY_LOW` de 120 a 121 g. Debería fallar la suite de nivel en la frontera de
120 y las demás suites permanecerían ajenas.

### Solución 13.7

Comienza en `1c07787`, `docs: define AVR GPIO backend strategy`. Su objetivo es
implementar la HAL GPIO mediante registros del ATmega328P y seleccionar ese
backend sin reescribir consumidores.

### Solución 13.8

Reducen riesgo porque mantienen comprobadas las políticas de botón, driver e
indicadores mientras cambia la capa inferior. No prueban por sí solos el backend
AVR, ya que los tests nativos lo sustituyen; este necesita compilación,
inspección y validación física específicas.

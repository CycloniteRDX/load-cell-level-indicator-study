# Lección 17 — Punto de entrada AVR bare-metal

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.15-remove-arduino-delay
```

y:

```text
v0.16-direct-avr-entrypoint
```

La referencia anterior exacta es:

```text
a20ab4fdd0595ce1a2a6b3c1c2d54f00244eca7f
```

La primera modificación de la etapa y su documento de estrategia son:

```text
105afacdf9e8dccfffbb52cf2543a056c945cbcc
```

La referencia final exacta es:

```text
65be292f74585d4c3d552c6cff8d4ae3364a8bc9
```

El tag anotado `v0.16-direct-avr-entrypoint` tiene como objeto:

```text
d8c1f05ffc99103c02c2bfcd691c90285e34283b
```

y apunta al commit final indicado arriba.

La etapa contiene siete commits:

| Orden | Commit | Tipo | Papel en la etapa |
| ---: | --- | --- | --- |
| 1 | `105afac` | Diseño | Define la estrategia del punto de entrada directo |
| 2 | `2e4e426` | Build | Renombra y aísla el punto de entrada Arduino |
| 3 | `aced3d9` | Implementación | Añade `main_avr.cpp` |
| 4 | `28aac93` | Build | Añade un entorno Nano bare-metal temporal |
| 5 | `b652331` | Build | Selecciona el entorno directo como producción |
| 6 | `2a50327` | Documentación | Registra build, ELF, hardware y memoria |
| 7 | `65be292` | Merge | Integra `feature/direct-avr-entrypoint` |

La transformación arquitectónica principal es:

```mermaid
flowchart TD
    R["Reset"] --> B["Bootloader Nano"]
    B --> C["Runtime AVR-LibC"]
    C --> M["main_avr.cpp"]
    M --> A["app_init()"]
    A --> U["app_update() para siempre"]
```

El bootloader y el runtime estándar permanecen. Desaparece el modelo de
aplicación de Arduino: su `main()`, `init()`, `setup()` y `loop()`.

## Archivos de la lección

- `README.md`: historia, arranque, runtime, build, ELF y validación.
- `annotated-source/`: firmware, configuración y ocho suites de `v0.16`.
- `exercises.md`: 104 ejercicios graduados.
- `solutions.md`: 104 soluciones razonadas.

La fuente anotada contiene 65 archivos de código o configuración. Conserva las
directivas, declaraciones, sentencias y valores efectivos del tag. Los
comentarios educativos pertenecen únicamente al repositorio de estudio.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Qué dependencia de Arduino quedaba en `v0.15`.
2. Qué diferencia hay entre bootloader, runtime y framework.
3. Qué ocurre desde reset hasta `main()`.
4. Por qué el proyecto no escribe un vector de reset propio.
5. Por qué `main_avr.cpp` sigue siendo C++.
6. Qué significa `int main(void)`.
7. Qué aporta `<avr/interrupt.h>`.
8. Qué hace realmente `sei()`.
9. Qué diferencia hay entre interrupción global y fuente periférica.
10. Por qué `sei()` debe preceder a `app_init()`.
11. Cómo una inversión de ese orden bloquearía el arranque.
12. Por qué `app_init()` se llama exactamente una vez.
13. Cómo sustituye el `while (true)` a las llamadas repetidas a `loop()`.
14. Por qué el firmware no retorna normalmente de `main()`.
15. Qué responsabilidades conserva AVR-LibC antes de `main()`.
16. Cómo se inicializan `.data` y `.bss`.
17. Qué ocurre con los constructores globales de C++.
18. Qué significaría usar `-nostartfiles` o `-nostdlib`.
19. Por qué Timer0 deja de configurarse.
20. Por qué el bootloader no depende del framework de la aplicación.
21. Qué conservan `platform`, `board` y `monitor_speed`.
22. Qué elimina omitir `framework = arduino`.
23. Cómo se aislaron los dos puntos de entrada.
24. Por qué nunca deben enlazarse ambos a la vez.
25. Qué función cumplió el entorno bare-metal temporal.
26. Qué entorno queda como producción.
27. Qué entorno conserva la referencia Arduino.
28. Cómo actúan los filtros de fuentes.
29. Por qué conservar un archivo no significa enlazarlo.
30. Qué cambia y qué no cambia entre ambos builds.
31. Qué demuestra inspeccionar el ELF.
32. Por qué LTO limita las conclusiones basadas en nombres ausentes.
33. Qué validó la inicialización de objetos estáticos.
34. Qué demostró la secuencia de cargas por bootloader.
35. Qué cubrió la validación física completa.
36. Por qué no se añadió una suite unitaria para `main()`.
37. Cómo permanecen los 177 tests de regresión.
38. Cómo interpretar la reducción de SRAM y Flash.
39. Qué significa *bare-metal* en este hito.
40. Qué dependencias de toolchain permanecen.

Comprobación:

- [ ] Puedo separar reset, runtime, framework, aplicación y hardware.

---

## 2. El problema exacto que resuelve `v0.16`

Después de `v0.15`, `app.cpp` ya no incluía `Arduino.h` ni llamaba a ninguna API
de Arduino. Los GPIO, el tiempo, la EEPROM y USART usaban backends AVR directos.
Sin embargo, `src/main.cpp` todavía contenía:

```cpp
void setup(void)
{
    app_init();
}

void loop(void)
{
    app_update();
}
```

y el entorno de producción aún declaraba:

```ini
framework = arduino
```

El Core aportaba su propio `main()`, preparaba servicios Arduino y llamaba a
estos callbacks. El objetivo de la etapa es que el proyecto posea también esa
última parte del flujo sin modificar la lógica de aplicación.

Comprobación:

- [ ] Sé localizar la última dependencia de framework en `v0.15`.

---

## 3. Bootloader, runtime y framework no son lo mismo

En una placa Nano intervienen tres piezas distintas antes o alrededor de la
aplicación:

| Pieza | Momento | Responsabilidad en este proyecto |
| --- | --- | --- |
| Bootloader | Tras reset | Cargar y saltar a la aplicación |
| Runtime AVR | Antes de `main()` | Preparar ABI, memoria y `main()` |
| Arduino Core | Modelo anterior | `init()`, callbacks y APIs Arduino |

Eliminar Arduino Core no borra el bootloader y tampoco elimina el runtime de
AVR-GCC/AVR-LibC. Esta distinción evita interpretar *bare-metal* como “todo el
programa empieza en ensamblador escrito por nosotros”.

Comprobación:

- [ ] Puedo atribuir cada responsabilidad a una sola de las tres piezas.

---

## 4. Secuencia anterior y secuencia nueva

En el build Arduino, la ruta conceptual era:

```text
reset → bootloader → runtime → Arduino main() → init() → setup()
      → loop() → loop() → loop() → ...
```

En producción directa pasa a ser:

```text
reset → bootloader → runtime → project main() → sei() → app_init()
      → app_update() → app_update() → app_update() → ...
```

La relación funcional `setup() → app_init()` y `loop() → app_update()` ya estaba
bien aislada. Por eso la sustitución del entry point puede realizarse sin tocar
`app.cpp`.

Comprobación:

- [ ] Puedo escribir las dos secuencias y señalar la parte reemplazada.

---

## 5. El commit de aislamiento

`2e4e426` renombra:

```text
src/main.cpp → src/main_arduino.cpp
```

Git detecta una similitud del 100 %: no cambia una sola línea efectiva. El
renombrado hace explícito que ese archivo pertenece a un modelo de ejecución
concreto. Al mismo tiempo, el entorno Arduino excluye provisionalmente el futuro
`main_avr.cpp` para que nunca existan dos definiciones de entrada en el mismo
enlace.

Separar antes de implementar permite conservar una referencia conocida y
reduce el riesgo de atribuir un fallo al archivo equivocado.

Comprobación:

- [ ] Entiendo por qué el renombrado es arquitectura de build aunque no cambie C++.

---

## 6. El punto de entrada mínimo del proyecto

La estructura efectiva de `main_avr.cpp` es:

```cpp
#include <avr/interrupt.h>

#include "app.h"

int main(void)
{
    sei();
    app_init();

    while (true)
    {
        app_update();
    }
}
```

Solo coordina el ciclo de vida. No configura pines, Timer1, USART, HX711 ni
EEPROM directamente. Esas responsabilidades siguen dentro de sus módulos y
HAL correspondientes.

Comprobación:

- [ ] Puedo explicar cada sentencia sin trasladar a `main()` tareas ajenas.

---

## 7. Por qué el archivo continúa siendo C++

`main_avr.cpp` usa extensión `.cpp` porque incluye `app.h` y llama a funciones
implementadas en unidades C++. No necesita clases, objetos dinámicos ni
plantillas para ser C++: el lenguaje lo determina la unidad de traducción.

La función especial `main` recibe del compilador el nombre de enlace esperado
por el runtime. No hace falta declarar `extern "C"` para `main()`. En cambio,
las cabeceras de las HAL escritas en C sí mantienen sus guardas `extern "C"`
cuando son incluidas desde módulos C++.

Comprobación:

- [ ] Distingo lenguaje de implementación, estilo procedural y linkage.

---

## 8. La firma `int main(void)`

```cpp
int main(void)
```

`int` es el tipo de retorno definido para el punto de entrada. `void` dentro de
los paréntesis expresa que no recibe parámetros en esta forma. El Nano no
proporciona `argc` ni `argv` como un sistema operativo de escritorio.

Aunque el tipo de retorno sea `int`, el camino normal nunca llega a devolver un
valor. La firma pertenece al contrato del lenguaje y del runtime; el bucle
infinito pertenece al modelo de firmware.

Comprobación:

- [ ] No confundo el tipo declarado con que exista un retorno normal.

---

## 9. Qué aporta `<avr/interrupt.h>`

La cabecera proporciona la macro:

```c
sei();
```

que emite la instrucción AVR para activar el bit global de interrupciones. La
misma cabecera define las herramientas usadas por los backends para declarar
ISR. Incluirla no configura automáticamente Timer1 ni USART0 y tampoco arrastra
Arduino Core.

La macro incluye una barrera de memoria para impedir reordenamientos peligrosos
del compilador alrededor del cambio de estado global.

Comprobación:

- [ ] Sé qué servicio obtiene el archivo al incluir la cabecera.

---

## 10. `sei()` y el bit I de `SREG`

El ATmega328P mantiene el permiso global de interrupciones en el bit I de
`SREG`. `sei()` lo pone a uno. Eso abre una puerta global, pero una interrupción
concreta solo podrá ejecutarse si además:

1. El periférico está configurado.
2. Su fuente individual está habilitada.
3. Se produce o permanece pendiente su condición.
4. Existe el vector correspondiente en el ejecutable.

Por eso ejecutar `sei()` al principio no crea por sí mismo interrupciones de
Timer1 o USART0 antes de que sus inicializadores activen `OCIE1A` y `RXCIE0`.

Comprobación:

- [ ] Puedo diferenciar permiso global, permiso periférico y evento pendiente.

---

## 11. Por qué `sei()` debe ocurrir antes de `app_init()`

Durante `app_init()` se inicializa la base temporal y más adelante se ejecuta:

```c
hal_time_delay_ms(3000UL);
```

La espera consulta un contador que incrementa `TIMER1_COMPA_vect`. Si se llamase
primero a `app_init()` con interrupciones globales deshabilitadas, Timer1 podría
quedar bien configurado pero su ISR no ejecutarse. El contador permanecería
constante y la espera ocupada nunca terminaría.

El orden correcto es, por tanto, una precondición funcional del arranque:

```text
sei() → hal_time_init() dentro de app_init() → delay con ISR activa
```

Comprobación:

- [ ] Puedo demostrar el bloqueo que causa invertir las dos llamadas.

---

## 12. Habilitar pronto no elimina la inicialización segura

Puede parecer peligroso habilitar globalmente las interrupciones antes de
configurar los periféricos. Sin embargo, cada backend sigue el orden local:

```text
configurar periférico
limpiar o estabilizar su estado
habilitar su fuente individual
```

Mientras el bit periférico esté desactivado, el permiso global no basta. Esta
separación conserva la responsabilidad correcta: `main_avr.cpp` controla el
estado global y cada HAL controla su hardware concreto.

Comprobación:

- [ ] Sé por qué `sei()` no sustituye la secuencia de inicialización de una HAL.

---

## 13. `app_init()` se ejecuta exactamente una vez

La llamada aparece antes del bucle infinito:

```cpp
app_init();

while (true)
{
    app_update();
}
```

Esto conserva la semántica de `setup()`: inicialización única de GPIO, tiempo,
consola, báscula, almacenamiento, botones e indicadores. Colocarla dentro del
bucle reconfiguraría periféricos, repetiría la tara inicial y reiniciaría estado
privado de forma continua.

Comprobación:

- [ ] Puedo predecir el fallo de mover `app_init()` al interior del `while`.

---

## 14. `app_update()` se ejecuta para siempre

`while (true)` representa el superloop. `true` es el literal booleano de C++, y
la condición no cambia. Cada iteración llama una vez a `app_update()` y vuelve a
evaluar la condición.

No aparece una espera implícita entre iteraciones. Los ritmos de muestreo,
debounce y parpadeo se controlan mediante tiempo dentro de los módulos. Las
operaciones deliberadamente bloqueantes continúan siendo bloqueantes.

Comprobación:

- [ ] Entiendo por qué un superloop rápido no obliga a ejecutar cada tarea siempre.

---

## 15. Qué ocurriría si `main()` retornase

En un programa hospedado, retornar de `main()` entrega un código al sistema
operativo. El ATmega328P no tiene ese receptor. El runtime de AVR dispone de una
ruta de terminación, pero no representa una continuación útil de la aplicación.

El bucle infinito evita llegar a `exit()` y expresa explícitamente que el
firmware vive mientras haya alimentación o hasta un reset. No se añade un
`return 0;` inalcanzable porque no aporta comportamiento.

Comprobación:

- [ ] Puedo explicar por qué la firma retorna `int` y el firmware no retorna.

---

## 16. El runtime continúa existiendo

El primer código C++ ejecutado por el proyecto no es necesariamente la primera
instrucción tras reset. El startup enlazado por la toolchain realiza antes tareas
como:

- colocar la tabla de vectores;
- preparar el puntero de pila;
- establecer invariantes de la ABI, incluido el registro cero;
- copiar `.data` desde Flash a SRAM;
- poner `.bss` a cero;
- ejecutar constructores globales necesarios;
- llamar a `main()`.

`main_avr.cpp` puede confiar en esas precondiciones porque el build no elimina
los archivos de startup estándar.

Comprobación:

- [ ] Sé qué trabajo permanece antes de la primera línea de `main()`.

---

## 17. `.data` y `.bss`

Los objetos de duración estática se agrupan según su inicialización:

| Sección conceptual | Ejemplo | Trabajo del startup |
| --- | --- | --- |
| `.data` | `static uint8_t x = 7;` | Copiar Flash a SRAM |
| `.bss` | `static uint8_t x;` | Reservar SRAM y ponerla a cero |

Esta inicialización es anterior a `main()`. El proyecto comprobó que objetos
estáticos inicializados y no inicializados conservaban los valores esperados en
el build directo. Por eso “sin Arduino” no equivale a “variables globales con
basura”.

Comprobación:

- [ ] Puedo describir origen, destino y valor inicial de ambas secciones.

---

## 18. Constructores globales y restricciones de C++

AVR-GCC puede ejecutar constructores globales antes de `main()`. Este firmware
usa C++ de estilo procedural y evita depender de objetos globales complejos,
asignación dinámica, excepciones y la biblioteca estándar completa. Aun así, el
runtime conserva el soporte necesario para la inicialización que sí exista.

No se añadieron flags agresivos por intuición. Retirar componentes del runtime
sin inspeccionar el binario podría romper inicialización o símbolos auxiliares
del compilador.

Comprobación:

- [ ] Distingo “usar poco C++” de “no necesitar runtime de C/C++”.

---

## 19. Lo que no se elimina

La etapa no usa:

```text
-nostartfiles
-nostdlib
```

Tampoco crea un vector de reset, startup en ensamblador o linker script propio.
Esas decisiones pertenecen a un nivel distinto: sustituirían el runtime, no el
framework Arduino. Hacerlo simultáneamente multiplicaría los posibles orígenes
de un fallo de arranque.

Comprobación:

- [ ] Puedo delimitar el punto de entrada frente al startup anterior a él.

---

## 20. Qué ocurre con Timer0

Arduino `init()` configuraba Timer0 y su interrupción de overflow para
`millis()`, `micros()` y `delay()`. La producción directa ya no llama a
`init()` y no usa esas APIs. Por tanto, ese servicio temporal de Arduino deja de
estar activo y de aparecer en el ELF.

La base temporal del proyecto sigue siendo:

```text
Timer1 CTC → TIMER1_COMPA_vect → hal_time_millis()
```

Timer0 queda disponible para una necesidad futura, pero el hito no lo configura
ni promete una política nueva sobre él.

Comprobación:

- [ ] Sé por qué retirar Arduino cambia Timer0 sin cambiar Timer1.

---

## 21. El bootloader permanece intacto

El bootloader reside en una región separada de Flash y se ejecuta tras reset
según la configuración del microcontrolador. El archivo de aplicación y la
opción `framework` no lo reescriben por el mero hecho de compilar sin Arduino.

La secuencia validada fue:

```text
cargar firmware AVR directo
cargar firmware de referencia Arduino
cargar firmware AVR directo de nuevo
```

Las tres cargas usaron el camino USB-serie habitual. Esto demuestra que el
cambio afecta a la aplicación enlazada, no al cargador ya instalado.

Comprobación:

- [ ] Puedo explicar por qué puede conservarse la comodidad de carga del Nano.

---

## 22. PlatformIO no es el framework Arduino

El entorno directo conserva:

```ini
platform = atmelavr
board = nanoatmega328new
monitor_speed = 115200
```

`platform` selecciona la familia de toolchain y herramientas. `board` aporta
metadatos del ATmega328P, frecuencia, límites de memoria y carga. La velocidad
configura el monitor. Ninguna de esas líneas obliga por sí sola a usar el modelo
de aplicación Arduino.

La diferencia clave es la ausencia de:

```ini
framework = arduino
```

Comprobación:

- [ ] Puedo retirar el framework sin afirmar que se retira PlatformIO.

---

## 23. Entorno temporal de validación

`28aac93` añadió `nanoatmega328new_baremetal` como entorno paralelo. En ese
momento, el entorno de producción conocido siguió existiendo y el nuevo pudo
compilarse, cargarse y compararse sin reemplazarlo prematuramente.

Esta es una aplicación directa de la filosofía del proyecto: introducir una
alternativa, reunir evidencia y solo después convertirla en valor por defecto.
El entorno temporal desaparece como nombre final una vez seleccionada la ruta.

Comprobación:

- [ ] Entiendo la diferencia entre entorno de validación y entorno definitivo.

---

## 24. Entorno de producción final

El entorno por defecto es:

```text
nanoatmega328new
```

No declara Arduino y excluye:

```text
main_arduino.cpp
hal_gpio_arduino.cpp
hal_time_arduino.cpp
hal_storage_arduino.cpp
hal_serial_arduino.cpp
```

Como `main_avr.cpp` y los backends AVR no están excluidos, son las
implementaciones activas. `default_envs` hace que un `pio run` ordinario elija
esta producción directa.

Comprobación:

- [ ] Puedo determinar las fuentes activas leyendo únicamente el filtro.

---

## 25. Entorno Arduino de referencia

`nanoatmega328new_arduino` conserva:

```ini
framework = arduino
```

y excluye `main_avr.cpp`. Compila `main_arduino.cpp`, por lo que Arduino Core
aporta `main()` y llama a `setup()`/`loop()`. Los cuatro backends Arduino de
GPIO, tiempo, EEPROM y serie siguen excluidos: la referencia utiliza la misma
aplicación y los mismos backends AVR que producción.

Esa comparación controlada aísla el efecto del modelo de entrada y del Core.

Comprobación:

- [ ] Sé qué componentes son iguales y cuál es la variable comparada.

---

## 26. Por qué ambos puntos de entrada no deben enlazarse

El build directo necesita una definición de `main()`: la del proyecto. El build
Arduino ya recibe otra desde el Core y necesita además `setup()`/`loop()`. Si se
mezclasen los dos modelos, aparecerían símbolos duplicados o un flujo ambiguo.

Los filtros convierten una propiedad del repositorio:

```text
dos implementaciones conservadas
```

en una propiedad de cada ejecutable:

```text
exactamente un modelo de entrada enlazado
```

Comprobación:

- [ ] Puedo distinguir archivos presentes de símbolos presentes en un ELF.

---

## 27. El código de aplicación no cambia

Entre `v0.15` y `v0.16` no se modifica `app.cpp`, ninguna HAL ni los módulos de
báscula, calibración o indicadores. La frontera estable permite cambiar la
forma de entrar a la aplicación sin cambiar su significado.

Este hecho es una evidencia arquitectónica: si retirar Arduino hubiera exigido
reescribir toda la lógica, las abstracciones anteriores no habrían aislado bien
las responsabilidades.

Comprobación:

- [ ] Entiendo por qué un diff pequeño puede confirmar una separación profunda.

---

## 28. C y C++ continúan interoperando

`main_avr.cpp` llama a `app_init()` y `app_update()` implementadas en C++ sin
necesitar puente. Los módulos C se llaman a través de cabeceras que protegen sus
declaraciones con `extern "C"` cuando el consumidor es C++.

El entry point no convierte automáticamente todo el proyecto a C. El linker
combina objetos C y C++ siempre que los nombres y convenciones coincidan. La
toolchain sigue usando el driver apropiado para resolver soporte C++ necesario.

Comprobación:

- [ ] Sé dónde hace falta `extern "C"` y dónde no.

---

## 29. Validación de build

La etapa comprobó dos builds de placa:

```text
nanoatmega328new
nanoatmega328new_arduino
```

El primero demuestra que todas las fuentes de producción compilan y enlazan sin
Arduino Core. El segundo preserva una referencia funcional. Un build correcto
detecta includes ausentes, símbolos sin resolver, definiciones duplicadas y
problemas de selección de fuentes; no demuestra por sí solo que el hardware se
comporte correctamente.

Comprobación:

- [ ] Puedo separar compilación, enlace, carga y prueba física.

---

## 30. Qué se inspeccionó en el ELF

La inspección del ejecutable final confirmó:

```text
un main()
una ISR de Timer1 Compare Match A
una ISR de recepción USART0
```

En el ATmega328P esas ISR aparecen mediante símbolos de vector, incluidos
`__vector_11` y `__vector_18`. También se buscó la ausencia de implementaciones
activas de `setup()`, `loop()`, `initVariant()`, `serialEventRun()`,
`timer0_millis`, HardwareSerial y el objeto global `Serial`.

La inspección de símbolos verifica lo realmente enlazado, no solo lo que parece
seleccionado en el archivo de configuración.

Comprobación:

- [ ] Entiendo por qué el ELF es evidencia más directa que listar `src/`.

---

## 31. El matiz de LTO

Link-Time Optimization puede integrar funciones pequeñas dentro de otras o
eliminar símbolos sin uso. Por eso la ausencia de un nombre de una función del
proyecto no demuestra necesariamente que su lógica falte: podría estar
*inlineada*.

En cambio, encontrar símbolos característicos de Arduino que no deberían
existir sí sería una señal fuerte de que el Core continúa enlazado. La evidencia
de ELF debe interpretarse junto con el mapa, el build y la prueba funcional.

Comprobación:

- [ ] No convierto una lista de símbolos en una prueba absoluta sin considerar LTO.

---

## 32. Validación de memoria estática al arrancar

El cambio de entry point podía compilar y aun así fallar si el startup no
preparase los datos. La validación comprobó objetos con valor inicial y objetos
que debían comenzar a cero, además del funcionamiento de estado `static` en los
módulos.

Esta prueba respalda que el runtime estándar sigue presente. No demuestra que
el proyecto haya implementado manualmente `.data` y `.bss`; demuestra justo lo
contrario: la toolchain continúa haciéndolo antes de `main()`.

Comprobación:

- [ ] Sé qué fallo detectaría una variable `.bss` que no empieza en cero.

---

## 33. Validación física del arranque

En el Nano se verificó:

- arranque tras carga, reset manual, monitor serie y ciclo de alimentación;
- banner legible y ausencia de bucle de resets;
- finalización de la espera inicial de tres segundos;
- tara automática;
- Timer1 y USART0 por interrupciones;
- comandos `t`, `c`, `q`, `s` y `x`, en mayúscula y minúscula;
- botones, LEDs y aviso crítico;
- lectura HX711, peso y calibración;
- persistencia EEPROM;
- política de descarte durante operaciones ocupadas.

Esta cobertura es especialmente importante porque el cambio afecta al orden de
arranque y a las interrupciones reales.

Comprobación:

- [ ] Puedo explicar qué riesgos de integración cubre la prueba física.

---

## 34. Por qué no se añade un test unitario de `main()`

El punto de entrada contiene tres decisiones: habilitar interrupciones, llamar
una vez a `app_init()` y llamar para siempre a `app_update()`. Una prueba nativa
de un bucle infinito necesitaría introducir una salida artificial o sustituir
la propia estructura que se intenta comprobar.

Se podrían crear hooks o analizar código, pero añadirlos únicamente para este
test aumentaría la superficie de producción. En este hito resultan más directas
la inspección del fuente, el enlace, el ELF y la validación física.

Esto no significa que `main()` sea “imposible de probar”; significa que el tipo
de evidencia se elige según el riesgo real.

Comprobación:

- [ ] Puedo justificar una frontera de test sin decir que el archivo carece de valor.

---

## 35. La regresión nativa permanece en 177 tests

Las ocho suites continúan intactas:

| Suite | Casos |
| --- | ---: |
| Botón | 10 |
| Driver HX711 | 18 |
| Indicador de nivel | 14 |
| Indicador de operación | 14 |
| `scale` | 32 |
| Registro y almacenamiento | 40 |
| Consola | 43 |
| Espera temporal | 6 |
| **Total** | **177** |

Que no cambien no las vuelve irrelevantes: demuestran que el nuevo ejecutable
usa módulos cuya lógica conserva el comportamiento ya verificado.

Comprobación:

- [ ] Sé qué regresiones detectan las suites y cuál queda fuera de su frontera.

---

## 36. Comparación de memoria

| Entorno | SRAM | Flash |
| --- | ---: | ---: |
| Referencia Arduino | 203 bytes | 11.664 bytes |
| Producción AVR directa | 194 bytes | 11.356 bytes |
| Diferencia | −9 bytes | −308 bytes |

Ambos builds usan la misma aplicación y los mismos backends directos. La
diferencia controlada corresponde a reemplazar el modelo de entrada y retirar
Arduino Core del enlace.

La reducción no significa que todo Core Arduino ocupe únicamente 308 bytes: el
linker ya eliminaba código no usado y LTO puede reorganizar funciones. Es el
coste marginal observado para este firmware concreto.

Comprobación:

- [ ] Puedo interpretar la medida sin generalizarla a cualquier proyecto Arduino.

---

## 37. Evolución commit a commit

### `105afac` — estrategia

Documenta arquitectura, riesgos, no objetivos y definición de terminado.

### `2e4e426` — aislamiento

Renombra el entry Arduino y prepara su exclusión mutua.

### `aced3d9` — implementación

Añade las 34 líneas históricas de `main_avr.cpp`.

### `28aac93` — entorno temporal

Permite construir bare-metal sin convertirlo todavía en producción.

### `b652331` — selección

Hace directa la producción y conserva la referencia Arduino con otro nombre.

### `2a50327` — evidencia

Registra ELF, bootloader, función, regresión y memoria.

### `65be292` — integración

Une la rama al padre `a20ab4f` y recibe el tag `v0.16`.

Comprobación:

- [ ] Puedo explicar qué riesgo reduce cada paso del historial.

---

## 38. Un defecto editorial histórico

En `docs/avr-entrypoint-notes.md` del tag aparece dos veces consecutivas:

```text
The relevant project interrupt symbols are:
```

Es una duplicación documental, no una duplicación de símbolos ni de ISR. La
fuente y el ELF contienen una sola definición de cada vector necesario. La
lección conserva el hecho histórico y separa calidad editorial de corrección
ejecutable.

Comprobación:

- [ ] No interpreto texto duplicado como una propiedad del binario.

---

## 39. Qué significa *bare-metal* aquí

En esta etapa, *bare-metal* significa que la aplicación se ejecuta sin sistema
operativo ni framework Arduino y accede al hardware mediante backends AVR del
propio proyecto. No significa ausencia absoluta de toolchain, bibliotecas o
startup estándar.

La arquitectura conserva:

```text
PlatformIO + plataforma Atmel AVR + AVR-GCC + AVR-LibC
+ metadatos Nano + bootloader
```

Una definición útil debe describir la frontera concreta, no convertir
*bare-metal* en una etiqueta de pureza.

Comprobación:

- [ ] Puedo decir exactamente qué se posee y qué se reutiliza.

---

## 40. Dependencias que permanecen

Producción todavía depende de:

- PlatformIO para orquestar el build;
- la plataforma Atmel AVR;
- AVR-GCC y sus rutinas auxiliares;
- AVR-LibC, cabeceras y startup;
- metadatos de `nanoatmega328new`;
- AVRDUDE y configuración de carga;
- el bootloader instalado en la placa.

Son dependencias de toolchain, runtime o despliegue. Ya no son dependencias del
modelo de aplicación ni de las APIs Arduino.

Comprobación:

- [ ] Sé clasificar cada dependencia restante.

---

## 41. Arquitectura final del hito

```mermaid
flowchart TD
    S["AVR-LibC startup"] --> M["main_avr.cpp"]
    M --> A["app.cpp"]
    A --> C["console.c + USART0"]
    A --> W["scale.cpp + HX711"]
    A --> H["HAL AVR: GPIO, tiempo y EEPROM"]
```

Ningún módulo activo de producción incluye cabeceras Arduino ni llama a sus
APIs. Los archivos de referencia siguen en el árbol, pero los filtros impiden
que formen parte del ELF directo.

Comprobación:

- [ ] Puedo recorrer la arquitectura desde startup hasta cada backend.

---

## 42. No objetivos conscientes

La etapa no intenta:

- reemplazar AVR-LibC;
- escribir startup o tabla de vectores manuales;
- crear un linker script;
- borrar o reprogramar el bootloader;
- cambiar fuses;
- cargar por ISP;
- añadir watchdog, sueño o scheduler;
- hacer no bloqueante la aplicación;
- convertir todos los `.cpp` a C;
- cambiar pines, comandos, EEPROM, Timer1 o USART;
- añadir nuevas funciones del producto.

Esta limitación permite atribuir los resultados al entry point.

Comprobación:

- [ ] Puedo proponer uno de esos trabajos como hito separado.

---

## 43. Fallos previsibles y diagnóstico

| Fallo | Síntoma probable | Evidencia útil |
| --- | --- | --- |
| Falta `sei()` | Bloqueo en espera inicial | Contador Timer1 no avanza |
| Ambos entry points activos | Error de enlace | Símbolos duplicados |
| Core retenido por accidente | Más símbolos y memoria | ELF y configuración |
| Arduino entry sin Core | Falta `main` | Log de enlace |
| Filtro excluye backend AVR | Símbolos HAL sin resolver | Build source list |
| Metadata de placa perdida | Carga o límites incorrectos | Entorno PlatformIO |
| Runtime retirado | Datos estáticos o startup rotos | Prueba `.data`/`.bss` |

Diagnosticar desde la capa correcta evita reescribir `app.cpp` ante un error de
build o de arranque.

Comprobación:

- [ ] Puedo relacionar cada síntoma con una capa antes de modificar código.

---

## 44. Guía de lectura de la fuente anotada

Orden recomendado:

1. `main_arduino.cpp`: modelo anterior conservado.
2. `main_avr.cpp`: nueva secuencia directa.
3. `platformio.ini`: exclusión mutua y entorno por defecto.
4. `app.h`: frontera mínima que consume el entry point.
5. `app.cpp`: inicialización única y superloop sin Arduino.
6. `hal_time_avr.c`: ISR que hace viable la espera inicial.
7. `hal_time_delay.c`: dependencia del contador durante `app_init()`.
8. `hal_serial_avr.c`: segunda ISR necesaria.
9. Las ocho suites: regresión de la lógica reutilizada.

Los archivos sin cambios se incluyen para estudiar el tag como ejecutable
completo y no como fragmento aislado.

Comprobación:

- [ ] Puedo seguir tanto la ruta de arranque como la ruta de una interrupción.

---

## 45. Errores conceptuales frecuentes

### “Quitar Arduino borra el bootloader”

No. El bootloader es una imagen separada y siguió aceptando cargas.

### “`main()` es la primera instrucción tras reset”

No. El bootloader y el runtime actúan antes.

### “`sei()` habilita automáticamente Timer1”

Solo activa el permiso global; la HAL configura y habilita la fuente concreta.

### “Bare-metal significa no usar ninguna biblioteca”

Aquí significa no usar framework ni SO; AVR-LibC y la toolchain permanecen.

### “Un archivo presente siempre acaba en el firmware”

Los filtros y el linker determinan qué objetos y símbolos llegan al ELF.

### “Si los tests no aumentan, la etapa no está probada”

La evidencia principal es build, ELF, bootloader y hardware; los 177 tests
protegen la lógica reutilizada.

### “La reducción de 308 bytes es el tamaño completo de Arduino”

Es la diferencia marginal de estos dos builds concretos.

Comprobación:

- [ ] Puedo corregir cada frase indicando la capa implicada.

---

## 46. Checklist de cierre

- [x] Se reconstruyeron los siete commits reales.
- [x] Se separaron bootloader, runtime y framework.
- [x] Se estudió el renombrado sin cambios efectivos.
- [x] Se explicó `int main(void)`.
- [x] Se justificó mantener C++.
- [x] Se analizó `sei()` y el bit global.
- [x] Se distinguieron permisos globales y periféricos.
- [x] Se demostró el orden `sei()` antes de `app_init()`.
- [x] Se conservó inicialización única y superloop infinito.
- [x] Se explicó la ausencia de retorno normal.
- [x] Se delimitó el startup de AVR-LibC.
- [x] Se explicaron `.data`, `.bss` y constructores.
- [x] Se documentó la retirada de Timer0 Arduino.
- [x] Se conservó y validó el bootloader.
- [x] Se analizaron los dos entornos finales.
- [x] Se explicó la exclusión mutua de entry points.
- [x] Se delimitó la evidencia de build, ELF y LTO.
- [x] Se registró la validación física.
- [x] Se justificó la frontera de tests.
- [x] Se conservaron 177/177 pruebas.
- [x] Se compararon 194/203 bytes de SRAM y 11.356/11.664 de Flash.
- [x] Se incluyeron 65 fuentes/configuraciones anotadas.

---

## 47. Referencias técnicas

- [Datasheet oficial del ATmega328P](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf)
- [Interrupciones en AVR-LibC](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/group__avr__interrupts.html)
- [Secciones de memoria en AVR-LibC](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/mem_sections.html)
- [Preguntas frecuentes de AVR-LibC](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/FAQ.html)
- [Plataforma Atmel AVR de PlatformIO](https://docs.platformio.org/en/latest/platforms/atmelavr.html)
- [`build_src_filter` en PlatformIO](https://docs.platformio.org/en/latest/projectconf/sections/env/options/build/build_src_filter.html)

La fuente histórica principal es el propio tag
`v0.16-direct-avr-entrypoint`, especialmente
`docs/avr-entrypoint-notes.md`.

---

## 48. Siguiente lección

La Lección 18 estudiará la integración del prototipo funcional y la decisión de
convertir el hito técnico bare-metal en una versión de producto:

```text
v1.0-functional-prototype
```

El punto de partida será el commit inmediatamente posterior a `v0.16`, sin
atribuir a esta lección cambios que pertenecen al cierre de `v1.0`.

```text
f9b998b — docs: add project README
```

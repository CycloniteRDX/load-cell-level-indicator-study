# Lección 13 — EEPROM AVR directa

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.11-calibration-storage-hal
```

y:

```text
v0.12-direct-avr-eeprom
```

La referencia anterior exacta es:

```text
6d2e3d3f8b0e16ee0b7686ecf5d871669cde87ef
```

La primera modificación de la etapa es:

```text
aab22608ac93a1c558114087f8ee370d657f018e
```

La referencia final exacta es:

```text
e4ce7eb17233a26fe4c3b36bc4346b468bec35a8
```

El tag anotado `v0.12-direct-avr-eeprom` tiene como objeto:

```text
3c6d64d67050c82f0bf0437f2295ec15497ed3d1
```

y apunta al commit final indicado arriba.

La etapa se construye en seis commits:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `aab2260` | Define la estrategia de EEPROM AVR directa |
| 2 | `9f033ec` | Aísla el backend nuevo mientras se desarrolla |
| 3 | `a0c46ca` | Añade capacidad, rango y lectura por registros |
| 4 | `c8d432f` | Añade escritura síncrona con semántica `update` |
| 5 | `007412f` | Selecciona el backend AVR para el Nano |
| 6 | `e4ce7eb` | Registra compilación y validación física |

El asunto del quinto commit termina literalmente en `backen`. Es un pequeño
typo del historial real, no una diferencia técnica ni un nombre que debamos
reproducir en código nuevo.

Esta etapa no cambia el registro persistente ni la política de calibración.
Sustituye únicamente la implementación física situada debajo de
`hal_storage.h`:

```mermaid
flowchart TD
    A["calibration_storage.cpp"] --> B["hal_storage.h"]
    B --> C["hal_storage_avr.c"]
    C --> D["Registros EEPROM"]
    A --> E["calibration_record.cpp"]
```

La Lección 12 construyó la frontera. La Lección 13 demuestra para qué servía:
eliminar `EEPROM.h` de la ruta activa sin modificar las capas superiores.

## Archivos de la lección

- `README.md`: explicación histórica, hardware, C y ensamblador inline.
- `annotated-source/`: firmware, configuración y seis suites de `v0.12`.
- `exercises.md`: 104 ejercicios graduados.
- `solutions.md`: 104 soluciones razonadas.

La fuente anotada contiene 52 archivos de código o configuración. Conserva
las directivas, declaraciones, sentencias y valores efectivos del tag. Los
comentarios educativos pertenecen únicamente al repositorio de estudio.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Qué dependencia quedaba pendiente después de la Lección 12.
2. Por qué sustituir un backend no obliga a cambiar la HAL.
3. En qué se diferencian Flash, SRAM y EEPROM.
4. Por qué la EEPROM es no volátil pero tiene desgaste limitado.
5. Qué representa `E2END` y por qué la capacidad es `E2END + 1`.
6. Qué funciones cumplen `EEAR`, `EEDR`, `EECR` y `SPMCSR`.
7. Qué significan `EERE`, `EEPE`, `EEMPE`, `EEPM1` y `EEPM0`.
8. Por qué hay que esperar a que `EEPE` vuelva a cero.
9. Cómo se realiza una lectura de un byte.
10. Por qué el acceso de lectura usa una región crítica.
11. Cómo se realiza un erase-and-write de un byte.
12. Para qué se consulta `SPMEN`.
13. Qué ventana temporal existe entre `EEMPE` y `EEPE`.
14. Por qué esa pareja se escribió con ensamblador inline.
15. Qué significan `__asm__` y `__volatile__`.
16. Cómo se dividen plantilla, salidas, entradas y clobbers.
17. Qué son los operandos nombrados `%[eecr]`, `%[eempe]` y `%[eepe]`.
18. Qué expresa la restricción de operando `"I"`.
19. Para qué sirve `_SFR_IO_ADDR(EECR)`.
20. Por qué `sbi` solo sirve en una parte del espacio de E/S.
21. Qué aporta el clobber `"memory"` y qué no aporta.
22. Por qué las esperas largas quedan fuera de la región crítica.
23. Cómo una API síncrona puede mantener las interrupciones activas.
24. Qué semántica se conserva de `EEPROM.update()`.
25. Por qué evitar escrituras no equivale a wear levelling.
26. Cómo se validan rangos sin desbordar `size_t`.
27. Por qué un rango vacío puede comenzar en `capacity`.
28. Cuándo se admite un puntero nulo.
29. Cómo selecciona PlatformIO uno de dos símbolos equivalentes.
30. Por qué enlazar ambos backends produciría definiciones múltiples.
31. Qué significa conservar el backend Arduino como referencia.
32. Qué capas siguen compilándose como C++ y cuál se implementa en C.
33. Qué garantizan los 128 tests nativos en esta etapa.
34. Qué no pueden demostrar esos tests.
35. Qué demostró la validación física sobre compatibilidad persistente.
36. Cómo cambió el uso de memoria entre `v0.11` y `v0.12`.
37. Qué defecto documental quedó dentro del tag.
38. Qué dependencias de Arduino permanecen para etapas posteriores.

---

## 2. Punto de partida: una abstracción ya preparada

En `v0.11`, la aplicación ya utilizaba tres operaciones propias:

```c
size_t hal_storage_capacity(void);

bool hal_storage_read(
    size_t address,
    uint8_t *destination,
    size_t length
);

bool hal_storage_write(
    size_t address,
    const uint8_t *source,
    size_t length
);
```

Sin embargo, la implementación activa aún traducía esas operaciones a:

```text
EEPROM.length()
EEPROM.read()
EEPROM.update()
```

La dependencia de Arduino ya no contaminaba el codec ni la política, pero
seguía existiendo en el extremo físico:

```text
calibration_storage.cpp
        -> hal_storage.h
        -> hal_storage_arduino.cpp
        -> EEPROM.h
```

`v0.12` reemplaza las dos últimas piezas por:

```text
hal_storage_avr.c
        -> avr/io.h
        -> registros del ATmega328P
```

No fue necesario modificar `calibration_storage.cpp`,
`calibration_record.cpp` ni `hal_storage.h`. Esa ausencia de cambios es una
evidencia arquitectónica: la frontera creada en `v0.11` era suficiente.

---

## 3. Lo que cambia y lo que permanece estable

| Aspecto | `v0.11` | `v0.12` |
| --- | --- | --- |
| API de calibración | Igual | Igual |
| HAL de almacenamiento | Igual | Igual |
| Formato de 12 bytes | Igual | Igual |
| Magic, versión y CRC | Igual | Igual |
| Dirección inicial | 0 | 0 |
| Backend Nano | Arduino EEPROM | Registros AVR |
| Backend de tests | Fake nativo | El mismo fake |

El hito cambia el mecanismo, no el comportamiento observable. Esa diferencia
es esencial: una refactorización de infraestructura no debe inventar una nueva
versión del registro si sus bytes no cambian.

---

## 4. Tres memorias con funciones diferentes

El ATmega328P posee tres espacios que conviene no confundir:

| Memoria | Volatilidad | Uso en el proyecto |
| --- | --- | --- |
| Flash | No volátil | Instrucciones y constantes |
| SRAM | Volátil | Variables, pila y estado en ejecución |
| EEPROM | No volátil | Calibración entre reinicios |

La EEPROM interna tiene 1024 bytes y se organiza en celdas direccionables de
un byte. El datasheet especifica al menos 100.000 ciclos de borrado/escritura
por celda. Eso es mucho para una calibración ocasional, pero no autoriza a
escribir continuamente desde el `loop()`.

No se accede a EEPROM como a un array normal de SRAM. La CPU debe controlar un
periférico mediante registros y respetar una secuencia temporal.

---

## 5. El mapa mínimo de registros

| Registro | Papel |
| --- | --- |
| `EEAR` | Dirección EEPROM que se va a leer o escribir |
| `EEDR` | Byte de datos leído o pendiente de escritura |
| `EECR` | Estado, modo y órdenes del controlador EEPROM |
| `SPMCSR` | Estado de autoprogramación de la Flash |

`EEAR` agrupa los registros de dirección. Para la EEPROM de 1 KiB basta con
representar direcciones de 0 a 1023. `EEDR` transporta exactamente ocho bits.
`EECR` contiene los bits que convierten la preparación en una operación real.

La inclusión:

```c
#include <avr/io.h>
```

selecciona las definiciones del microcontrolador indicado al compilar. El
backend no duplica direcciones numéricas de registros en el proyecto.

---

## 6. `E2END`: última dirección, no cantidad

La capacidad se implementa así:

```c
size_t hal_storage_capacity(void)
{
    return (size_t)E2END + 1U;
}
```

Para el ATmega328P:

```text
primera dirección: 0
última dirección:  1023
número de celdas:   1024
```

`E2END` describe el extremo inclusivo. Es el mismo razonamiento por el que un
array con índices `0..11` contiene 12 elementos.

Derivar la capacidad de la cabecera del dispositivo evita una constante
duplicada, aunque el resto del backend sigue diseñado específicamente para la
familia AVR y para registros con esta semántica.

---

## 7. Validación de rangos sin overflow

El backend conserva la condición de la Lección 12:

```c
if (address > capacity)
{
    return false;
}

if (length > (capacity - address))
{
    return false;
}
```

No utiliza:

```c
address + length <= capacity
```

porque una suma de enteros sin signo puede desbordar y volver módulo $2^N$.
La resta solo se calcula después de probar `address <= capacity`, por lo que
no sufre underflow.

| Dirección | Longitud | Resultado |
| ---: | ---: | --- |
| 0 | 12 | Válido |
| 1012 | 12 | Válido |
| 1013 | 12 | Inválido |
| 1023 | 1 | Válido |
| 1024 | 0 | Válido |
| 1024 | 1 | Inválido |

El rango vacío al final es válido porque no toca ninguna celda.

---

## 8. Punteros nulos y operaciones vacías

La lectura rechaza un destino nulo solamente si debe transferir bytes:

```c
if ((destination == NULL) &&
    (length > 0U))
{
    return false;
}
```

La escritura aplica la misma regla a `source`. Para `length == 0`, el bucle
ejecuta cero iteraciones y no desreferencia el puntero.

Esto no significa que `NULL` sea un buffer válido. Significa que una operación
vacía no necesita buffer.

---

## 9. El bit de ocupado `EEPE`

`EEPE` permanece a uno mientras el controlador programa físicamente una
celda. El backend espera con:

```c
while ((EECR & _BV(EEPE)) != 0U)
{
}
```

`_BV(EEPE)` construye una máscara con un uno en la posición de `EEPE`.
El AND descarta los demás bits de `EECR`.

La espera es ocupada: la función no avanza hasta que el hardware termina. Sin
embargo, esperar no equivale a deshabilitar interrupciones. Mientras el bit
siga activo, Timer1 y otras ISR pueden ejecutarse.

No hay timeout. Si el bit quedase bloqueado por un fallo fuera del modelo del
proyecto, la llamada tampoco terminaría. El contrato se diseñó para una EEPROM
interna funcional y para escrituras infrecuentes.

---

## 10. Secuencia de lectura de un byte

La lectura sigue esta secuencia:

```mermaid
flowchart TD
    A["Esperar EEPE = 0"] --> B["Entrar en región crítica"]
    B --> C["Cargar EEAR"]
    C --> D["Activar EERE y leer EEDR"]
    D --> E["Restaurar interrupciones"]
```

El código central es:

```c
EEAR = (uint16_t)address;
EECR |= _BV(EERE);
const uint8_t value = EEDR;
```

Escribir uno en `EERE` dispara la lectura. El dato seleccionado queda
disponible en `EEDR`. El datasheet indica además que la CPU se detiene cuatro
ciclos durante el acceso de lectura; no es una espera de milisegundos.

---

## 11. Por qué la lectura usa una región crítica

`EEAR`, `EERE` y `EEDR` forman una transacción sobre registros compartidos. Si
una ISR también accediese a EEPROM y cambiase `EEAR` entre la carga de la
dirección y el trigger, la función podría leer otra celda.

El proyecto protege la secuencia con:

```c
const hal_critical_state_t previous_state =
    hal_critical_enter();

/* registros */

hal_critical_exit(previous_state);
```

La espera de `EEPE` ocurre antes de entrar. Así no se deshabilitan
interrupciones durante el posible final de una escritura anterior.

La HAL crítica restaura el estado previo. Si las interrupciones ya estaban
deshabilitadas, salir no las habilita por accidente.

---

## 12. Secuencia completa de escritura

Para escribir una celda modificada se realiza:

1. Esperar a que `EEPE` sea cero.
2. Esperar a que `SPMEN` sea cero.
3. Entrar en la región crítica.
4. Cargar dirección en `EEAR`.
5. Cargar byte en `EEDR`.
6. Seleccionar erase-and-write con `EEPM1:0 = 00`.
7. Activar `EEMPE`.
8. Activar `EEPE` dentro de cuatro ciclos.
9. Restaurar el estado de interrupciones.
10. Esperar a que `EEPE` vuelva a cero.

El controlador realiza el borrado y la programación. La CPU solo prepara,
dispara y observa el proceso.

---

## 13. La relación con la autoprogramación Flash

El datasheet impide comenzar una escritura EEPROM mientras la CPU está
programando Flash. El backend espera:

```c
while ((SPMCSR & _BV(SPMEN)) != 0U)
{
}
```

La aplicación normal no ejecuta `SPM` después del arranque, pero mantener el
control sigue la secuencia completa y evita una suposición oculta si cambia el
bootloader.

La documentación del dispositivo también denomina este estado
`SELFPRGEN` en la descripción general del procedimiento. La cabecera usada por
el ATmega328P expone el nombre de bit `SPMEN` que aparece en el código.

---

## 14. Modos `EEPM1:0`

Los bits de modo seleccionan la operación física:

| `EEPM1` | `EEPM0` | Operación |
| ---: | ---: | --- |
| 0 | 0 | Borrar y escribir en una operación atómica |
| 0 | 1 | Solo borrar |
| 1 | 0 | Solo escribir |
| 1 | 1 | Reservado |

El backend usa el primer modo:

```c
EECR &=
    (uint8_t)~(
        _BV(EEPM1) |
        _BV(EEPM0)
    );
```

El OR combina ambas máscaras; `~` crea ceros en esas posiciones; el AND
conserva los demás bits y limpia los dos de modo.

El datasheet da aproximadamente 3,4 ms para erase-and-write. Ese tiempo es el
motivo por el que no debe permanecer completa la operación dentro de una
región crítica.

---

## 15. La ventana `EEMPE -> EEPE`

`EEMPE` es una autorización temporal. Después de ponerlo a uno, el software
dispone de cuatro ciclos de reloj para activar `EEPE`. Si se agota la ventana,
el hardware limpia `EEMPE` y no comienza la escritura.

Una interrupción entre ambos pasos podría consumir la ventana. Por eso la
pareja se ejecuta con interrupciones deshabilitadas y mediante dos
instrucciones consecutivas:

```asm
sbi EECR, EEMPE
sbi EECR, EEPE
```

`sbi` significa *set bit in I/O register*. Cada instrucción modifica un bit
concreto sin una secuencia read-modify-write escrita en C.

---

## 16. Anatomía del ensamblador inline

La función contiene:

```c
__asm__ __volatile__(
    "sbi %[eecr], %[eempe]" "\n\t"
    "sbi %[eecr], %[eepe]"
    :
    : [eecr] "I" (_SFR_IO_ADDR(EECR)),
      [eempe] "I" (EEMPE),
      [eepe] "I" (EEPE)
    : "memory"
);
```

La sintaxis de GNU extended asm se divide en:

```text
plantilla
: operandos de salida
: operandos de entrada
: clobbers
```

No hay salidas C, por eso el primer campo tras la plantilla está vacío. Hay
tres entradas constantes y un clobber.

`__asm__` y `__volatile__` son las grafías GNU que siguen disponibles aunque
se compile con opciones de lenguaje estrictas.

---

## 17. Operandos nombrados y restricción `"I"`

Cada entrada tiene un nombre entre corchetes:

```c
[eecr]  "I" (...)
[eempe] "I" (...)
[eepe]  "I" (...)
```

La plantilla los referencia como `%[eecr]`, `%[eempe]` y `%[eepe]`. Esto es
más legible que depender de `%0`, `%1` y `%2`.

La restricción `"I"` del backend AVR solicita una constante inmediata dentro
del rango admitido por esa clase. La instrucción `sbi` impone además que el
registro pertenezca a las primeras 32 posiciones del espacio de E/S. `EECR`
está en la dirección de E/S `0x1F`, justo dentro de ese intervalo.

Si se intentase reutilizar la misma técnica con un registro de E/S extendido,
el ensamblador no podría codificar `sbi`; serían necesarias otras
instrucciones.

---

## 18. `_SFR_IO_ADDR(EECR)`

Las cabeceras AVR permiten usar `EECR` como un objeto C que representa un
registro mapeado. El operando de `sbi`, en cambio, necesita su dirección dentro
del espacio de E/S de la instrucción.

```c
_SFR_IO_ADDR(EECR)
```

realiza esa traducción en compilación. No lee el valor de `EECR`; produce la
constante de dirección que se inserta en la instrucción.

Esta distinción evita confundir:

```text
contenido actual del registro
dirección de datos del registro
dirección de E/S que codifica sbi
```

---

## 19. `volatile` y el clobber `"memory"`

El bloque ensamblador produce efectos en hardware que no aparecen como una
variable de salida C. `__volatile__` indica al compilador que no debe eliminar
el bloque como si fuese un cálculo inútil.

El clobber:

```c
: "memory"
```

indica que el ensamblador puede afectar memoria no descrita por operandos. El
compilador no debe mantener valores de memoria cacheados en registros ni mover
accesos de memoria a través del bloque como si nada hubiese ocurrido.

No significa que toda la función sea atómica, no sustituye a
`hal_critical_enter()` y no deshabilita interrupciones. Tampoco convierte al
AVR en una CPU con ejecución paralela: es una barrera para el compilador.

---

## 20. Región crítica corta, operación síncrona larga

La función restaura interrupciones justo después de activar `EEPE`:

```text
región crítica
    preparar y disparar
fin de región crítica
    esperar final físico
```

Por tanto, dos propiedades coexisten:

- La API es síncrona: al volver, la celda ya está programada.
- Las interrupciones pueden ejecutarse durante la espera física.

Síncrono no significa necesariamente “interrupciones bloqueadas”. Significa
que el llamador no recupera el control hasta obtener el resultado completo.

---

## 21. Semántica `update`

El backend anterior utilizaba `EEPROM.update()`. El nuevo reproduce su
comportamiento:

```c
const uint8_t current_value =
    storage_read_byte(address);

if (current_value == value)
{
    return;
}

storage_write_byte(address, value);
```

Si el byte coincide, no se inicia erase-and-write. La función pública informa
éxito porque el estado solicitado ya existe.

Esto reduce tiempo y desgaste cuando magic, versión o parte del `float` no
cambian. No es wear levelling: las escrituras que sí son necesarias continúan
recayendo sobre las mismas direcciones.

---

## 22. Transferencias de varios bytes

La HAL recorre el rango con `size_t`:

```c
for (size_t index = 0U;
     index < length;
     ++index)
{
    storage_update_byte(
        address + index,
        source[index]
    );
}
```

Cada byte cambiado se programa y termina antes de pasar al siguiente. No hay
cola asíncrona ni interrupción EEPROM-ready. La implementación favorece un
contrato sencillo sobre el máximo rendimiento.

La operación completa de 12 bytes no es atómica frente a un corte de
alimentación. El CRC y el magic permiten rechazar muchos registros parciales,
pero `v0.12` no incorpora doble slot, journal ni commit marker independiente.

---

## 23. Selección temporal durante el desarrollo

Después de crear el archivo, todavía estaba incompleto. El commit `9f033ec`
añadió temporalmente:

```ini
-<hal_storage_avr.c>
```

Así el Nano continuaba enlazando `hal_storage_arduino.cpp` mientras el nuevo
backend se podía compilar y revisar de forma aislada.

Tras completar lectura y escritura, `007412f` sustituyó la exclusión por:

```ini
-<hal_storage_arduino.cpp>
```

Con `+<*>`, todo se incluye inicialmente. Excluir uno de los dos backends es
obligatorio porque ambos definen los mismos tres símbolos públicos.

---

## 24. C y C++ cooperan mediante la HAL

El backend nuevo tiene extensión `.c` y se compila como C. Las capas de
calibración tienen extensión `.cpp` y se compilan como C++.

`hal_storage.h` rodea las declaraciones con:

```c
#ifdef __cplusplus
extern "C" {
#endif
```

Cuando C++ incluye la cabecera, se desactiva el *name mangling* para esos
símbolos. El objeto C exporta nombres compatibles y el enlazador puede unir
ambos lenguajes.

No hace falta escribir `extern "C"` en el archivo `.c`: para un compilador C
esa construcción ni siquiera forma parte del lenguaje.

---

## 25. El registro persistente no cambia

La disposición sigue siendo:

| Offset | Tamaño | Contenido |
| ---: | ---: | --- |
| 0 | 4 | Magic `0x4C43414C` |
| 4 | 2 | Versión 1 |
| 6 | 4 | Factor IEEE-754 binary32 |
| 10 | 2 | CRC-16/CCITT |

También permanecen:

```text
dirección inicial: 0
orden:             little-endian
polinomio CRC:     0x1021
valor inicial CRC: 0xFFFF
```

Una calibración escrita por el backend Arduino fue leída por el backend AVR.
Esta prueba física es más fuerte que comparar firmas de funciones: demuestra
compatibilidad byte a byte con estado persistente ya existente.

---

## 26. Los 128 tests nativos permanecen iguales

Las seis suites continúan siendo:

| Suite | Casos |
| --- | ---: |
| Botón | 10 |
| Driver HX711 | 18 |
| Indicador de nivel | 14 |
| Indicadores de operación | 14 |
| `scale` | 32 |
| Registro y almacenamiento | 40 |
| **Total** | **128** |

No se añadió una séptima suite para registros EEPROM. La suite de
almacenamiento enlaza `fake_hal_storage.cpp`, no `hal_storage_avr.c`.

Los tests demuestran que el codec y la política conservan el comportamiento
al cambiar el backend de producción. No demuestran que `EEAR`, `EERE`,
`EEMPE`, `EEPE` o el ensamblador actúen correctamente sobre silicio real.

---

## 27. Tres niveles de validación

| Nivel | Qué comprueba | Qué no comprueba |
| --- | --- | --- |
| Tests nativos | Lógica superior y regresiones | Registros AVR |
| Build AVR | Tipos, cabeceras, asm y enlazado | Efecto eléctrico |
| Nano físico | Persistencia y periféricos reales | Todas las averías posibles |

La separación evita una conclusión demasiado fuerte. “128 tests verdes” no
equivale a “EEPROM AVR probada”; el backend físico necesita evidencia de otro
nivel.

---

## 28. Validación física registrada

El historial documenta en un Nano real:

- arranque normal;
- lectura de una calibración escrita por el backend Arduino;
- tara de arranque y tara manual;
- nueva calibración y guardado;
- persistencia tras reset;
- persistencia tras retirar y restaurar alimentación;
- borrado de la calibración;
- selección del factor predeterminado después del borrado;
- nueva calibración después de borrar;
- HX711 sin timeouts repetidos;
- botones, debounce e indicadores;
- temporización Timer1;
- salida serie.

No se detectó una regresión de aplicación. La deuda histórica de una prueba
física dedicada para `hx711_power_down()` y `hx711_power_up()` continúa siendo
independiente de esta validación EEPROM.

---

## 29. Uso de SRAM y Flash

Los valores finales conocidos son:

| Hito | SRAM | Flash |
| --- | ---: | ---: |
| `v0.11-calibration-storage-hal` | 748 bytes | 12.606 bytes |
| `v0.12-direct-avr-eeprom` | 748 bytes | 12.630 bytes |
| Diferencia | 0 bytes | +24 bytes |

El resultado no fue una reducción de Flash. El backend directo aporta control
y elimina la dependencia activa de la librería, pero su secuencia explícita
puede costar algo más que la ruta anterior enlazada en ese momento.

El documento incluido en el propio tag dejó los marcadores:

```text
<PREVIOUS_RAM_BYTES>
<PREVIOUS_FLASH_BYTES>
```

para el hito anterior. El commit posterior `f6d2afe` completó esos dos valores
con 748 y 12.606. La lección conserva ambos hechos: los números técnicos y el
defecto documental que existía exactamente en `v0.12`.

---

## 30. Protección frente a cortes y baja tensión

El modo erase-and-write es atómico para una celda según el controlador, pero
eso no convierte una transferencia de 12 celdas en una transacción indivisible.

El datasheet recomienda mantener RESET activo cuando la alimentación es
insuficiente, normalmente mediante brown-out detection. Un descenso lento de
VCC puede permitir que la CPU o la EEPROM operen fuera de especificación.

La arquitectura actual añade defensas lógicas:

- magic;
- versión;
- CRC;
- validación del factor;
- lectura posterior al guardado.

No añade recuperación garantizada frente a cualquier punto de corte. Eso
requeriría una política persistente distinta, no solo otro backend.

---

## 31. Errores frecuentes al leer este código

### “EEPROM es otro array”

No. Se direcciona por bytes, pero el controlador necesita strobes, estados y
tiempo de programación.

### “`E2END` vale 1024”

No. Vale 1023; por eso la capacidad suma uno.

### “La región crítica dura 3,4 ms”

No. Termina inmediatamente después de disparar `EEPE`. La espera física viene
después con el estado de interrupciones restaurado.

### “`volatile` del asm vuelve atómica la secuencia”

No. La atomicidad frente a ISR procede de la HAL crítica.

### “`update` reparte el desgaste”

No. Solo omite escrituras redundantes en la misma dirección.

### “Los tests nativos prueban `sbi`”

No. El fake sustituye por completo al backend AVR.

### “Al conservar el archivo Arduino se enlazan los dos”

No. `build_src_filter` excluye el backend inactivo en el entorno Nano.

---

## 32. Diagnóstico guiado

### Definición múltiple de `hal_storage_read`

Revisar que exactamente uno de estos archivos quede activo:

```text
hal_storage_arduino.cpp
hal_storage_avr.c
```

### `sbi` rechaza el operando

Comprobar el microcontrolador seleccionado, la dirección de E/S resultante y
si el registro cabe en el rango codificable por `sbi`.

### La escritura no comienza

Inspeccionar la secuencia `EEMPE -> EEPE`, la región crítica, `EEPM1:0`,
`EEPE` previo y el estado de `SPMEN`.

### Se carga el factor predeterminado tras reiniciar

Separar las hipótesis:

1. ¿La HAL leyó 12 bytes?
2. ¿El magic y la versión son correctos?
3. ¿El CRC coincide?
4. ¿El factor es finito y de magnitud válida?
5. ¿Hubo baja tensión o corte durante el guardado?

### El tiempo deja de avanzar durante el guardado

Revisar que `storage_wait_until_ready()` no esté dentro de la región crítica y
que `hal_critical_exit()` restaure el estado anterior antes de la espera final.

---

## 33. Alternativas de diseño

### Funciones EEPROM de AVR libc

Habrían reducido código específico y ya ofrecen variantes de lectura,
escritura y actualización. Se descartaron en este hito porque el objetivo era
aprender y poseer directamente la secuencia de registros.

### Interrupción EEPROM-ready

Permitiría una escritura no bloqueante mediante cola y máquina de estados.
También complicaría propiedad de buffers, errores, concurrencia y contrato de
la HAL. No era necesaria para guardar 12 bytes de forma ocasional.

### Escritura siempre incondicional

Sería más simple, pero perdería la semántica anterior de `EEPROM.update()` y
gastaría ciclos físicos sin necesidad.

### Doble registro o wear levelling

Mejoraría recuperación ante cortes o distribución del desgaste, pero cambiaría
la política y posiblemente el formato. Queda fuera de una sustitución pura de
backend.

---

## 34. Recorrido completo de una calibración

Cuando la aplicación guarda un factor:

```text
app
 -> calibration_storage_save()
 -> calibration_record_encode()
 -> hal_storage_write()
 -> storage_update_byte()
 -> storage_write_byte() solo si cambia
 -> EEAR / EEDR / EECR
 -> espera de final físico
 -> hal_storage_read() de verificación
 -> calibration_record_decode()
```

Cada capa habla su propio vocabulario:

| Capa | Vocabulario |
| --- | --- |
| Aplicación | calibrar, cargar, borrar |
| Política | guardar, verificar, invalidar |
| Codec | campos, offsets, CRC |
| HAL | dirección y rango de bytes |
| Backend | registros, bits y ciclos |

---

## 35. Historia commit a commit

### `aab2260` — Diseñar antes de tocar registros

Documenta capacidad, rangos, lectura, escritura, modo, concurrencia,
compatibilidad, validación y no objetivos.

### `9f033ec` — Mantener el firmware estable

Excluye el backend AVR aún incompleto. El cambio de build hace explícito que
un archivo presente no tiene por qué estar enlazado.

### `a0c46ca` — Implementar primero la mitad de lectura

Añade `hal_storage_capacity()`, comprobación de rango, espera de `EEPE`,
lectura de un byte y lectura de bloques.

### `c8d432f` — Completar escritura y `update`

Añade espera de Flash, modo erase-and-write, ensamblador inline, escritura
síncrona y comparación previa.

### `007412f` — Cambiar la implementación activa

Excluye el backend Arduino en lugar del AVR. El asunto del commit conserva el
typo `backen`.

### `e4ce7eb` — Registrar evidencia

Documenta 128 tests, build Nano, compatibilidad con bytes anteriores,
reinicios, ciclo de alimentación, borrado y memoria.

---

## 36. Mapa de la fuente anotada

La lectura recomendada para esta lección es:

1. `hal_storage.h`: contrato que no cambió.
2. `hal_storage_arduino.cpp`: implementación anterior excluida.
3. `hal_storage_avr.c`: implementación nueva activa.
4. `hal_critical.h` y `hal_critical_avr.c`: protección temporal.
5. `platformio.ini`: selección por entorno.
6. `calibration_record.cpp`: formato independiente del medio.
7. `calibration_storage.cpp`: política independiente de registros.
8. `fake_hal_storage.cpp`: sustitución usada por los tests.
9. `test_main.cpp` de almacenamiento: 40 casos de las capas superiores.

Los demás archivos se incluyen para conservar el contexto enlazable completo
de `v0.12` y permitir seguir dependencias reales.

---

## 37. Qué sigue dependiendo de Arduino

`v0.12` posee backends AVR directos para:

```text
GPIO
regiones críticas
base de tiempo
EEPROM
```

Todavía conserva Arduino para:

```text
arranque del programa
setup() y loop()
Serial
algunas esperas directas
```

Por tanto, “EEPROM bare-metal” no significa “firmware bare-metal completo”. La
eliminación continúa por responsabilidades pequeñas y verificables.

---

## 38. Relación con la siguiente lección

La siguiente etapa introduce una abstracción de consola antes de reemplazar
`Serial`:

```text
v0.13-console-abstraction
```

Repite el patrón ya aprendido:

```text
dependencia directa
 -> interfaz propia
 -> backend provisional
 -> tests de la lógica superior
 -> backend AVR directo posterior
```

La Lección 13 cierra el almacenamiento físico; la Lección 14 preparará la
frontera de texto y consola.

---

## 39. Comprobación final

Deberíamos poder justificar las siguientes afirmaciones:

- La EEPROM contiene 1024 bytes direccionados de 0 a 1023.
- `EEAR` selecciona, `EEDR` transporta y `EECR` controla.
- Una lectura espera `EEPE`, carga dirección, activa `EERE` y recoge `EEDR`.
- Una escritura respeta `SPMEN`, modo, `EEMPE` y `EEPE`.
- `EEPE` debe activarse dentro de cuatro ciclos tras `EEMPE`.
- El ensamblador inline hace explícitas las dos instrucciones consecutivas.
- La región crítica no cubre los milisegundos de programación física.
- La API sigue siendo síncrona.
- Comparar antes de escribir reduce ciclos, pero no hace wear levelling.
- El registro de 12 bytes permanece compatible.
- Los 128 tests protegen las capas superiores, no los registros.
- La validación física confirma el backend real y la compatibilidad histórica.
- `v0.12` aún usa Arduino para consola y entrada del programa.

## Fuentes primarias

- [Datasheet oficial del ATmega328P](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf)
- [Documentación oficial de GNU extended asm](https://gcc.gnu.org/onlinedocs/gcc/Extended-Asm.html)
- [Registros especiales en AVR libc](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/group__avr__sfr.html)

## Parte práctica

- [Ejercicios](exercises.md)
- [Soluciones](solutions.md)

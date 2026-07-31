# Lección 04 — Calibración persistente

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.2-structured-bogde
```

y:

```text
v0.3-persistent-calibration
```

La referencia final exacta es el commit:

```text
7efcc392636e7167481e037a486102bb8ea67aa3
```

La primera modificación de la etapa es:

```text
6a966f09968ee0766b5fbe39f280d5b54d1500fe
```

`v0.2` ya tenía módulos separados, pero el factor de calibración continuaba
compilado dentro del firmware. Para cambiarlo era necesario editar código,
compilar y volver a programar el Nano. Además, el dispositivo no podía guiar al
usuario por un procedimiento de calibración.

`v0.3` responde a esta pregunta:

```text
¿cómo puede cada dispositivo calcular, validar y conservar su factor
de calibración sin modificar ni recompilar el firmware?
```

La secuencia histórica completa es:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `6a966f0` | Permite cambiar el factor durante la ejecución |
| 2 | `584c0d3` | Añade almacenamiento validado en EEPROM |
| 3 | `69b929b` | Añade el procedimiento de calibración por Serial |
| 4 | `4e4ca00` | Añade el pulsador físico de calibración |
| 5 | `2f34cd2` | Extrae el control físico compartido de los LED |
| 6 | `933f002` | Señaliza tara y pasos de calibración con LED |
| 7 | `2fbe1a4` | Añade resultado visual, cancelación física y `F()` |
| 8 | `51f6f4b` | Corrige la errata del nombre de un archivo |
| 9 | `7efcc39` | Actualiza la memoria técnica del proyecto |

El tag anotado `v0.3-persistent-calibration` apunta al último de esos commits,
`7efcc39`. Su árbol de archivos contiene el resultado completo de la etapa.

## Archivos de la lección

- `README.md`: explicación histórica, técnica y de ejecución.
- `annotated-source/`: copia didáctica del firmware de
  `v0.3-persistent-calibration`.
- `exercises.md`: ejercicios graduados para estudiar activamente.
- `solutions.md`: soluciones razonadas.

La fuente anotada conserva las mismas sentencias ejecutables y la misma
configuración activa que el tag. Las cabeceras de comentario añadidas pertenecen
al repositorio de estudio, no al firmware de producción.

---

## 1. Objetivos de aprendizaje

Al terminar la lección deberíamos poder explicar:

1. Por qué tara y calibración son operaciones diferentes.
2. Qué representan las cuentas brutas, el offset y el factor de calibración.
3. Por qué el factor debe poder cambiar durante la ejecución antes de poder
   guardarse.
4. Qué diferencias existen entre flash, SRAM y EEPROM.
5. Qué significa que una memoria sea no volátil.
6. Qué problema de desgaste presenta la EEPROM.
7. Cómo se diseña un registro persistente con identificador, versión y CRC.
8. Por qué borrar un registro no requiere escribir cero en todos sus bytes.
9. Cómo se valida un `float`, incluidos `NaN`, infinito, cero y signo negativo.
10. Por qué se usa `memcpy()` para observar los bits de un `float`.
11. Qué garantiza y qué no garantiza `static_assert()`.
12. Cómo funcionan `EEPROM.get()`, `EEPROM.put()` y `EEPROM.length()` a nivel
    conceptual.
13. Por qué se lee de nuevo el registro después de escribirlo.
14. Qué es una máquina de estados finitos.
15. Cómo eventos distintos provocan transiciones entre estados.
16. Cómo una misma operación se controla desde Serial y desde pulsadores.
17. Cómo se detecta una pulsación larga sin repetir el evento.
18. Cómo varios módulos pueden compartir los mismos LED sin mezclar su lógica.
19. Cómo se genera un patrón temporal sin bloquear el bucle principal.
20. Qué función cumple la macro `F()` en un AVR con poca SRAM.
21. Cómo se recupera el sistema si la EEPROM está vacía o contiene datos
    inválidos.
22. Cómo se revierte el factor activo si la escritura persistente falla.
23. Qué operaciones de esta versión todavía son bloqueantes.
24. Qué debilidades conserva el formato de un único slot.
25. Qué pruebas físicas permiten validar la función completa.

La idea central es:

```text
medir una referencia conocida
→ calcular un factor
→ validarlo
→ aplicarlo
→ guardarlo
→ recuperarlo en el siguiente arranque
```

---

## 2. El punto de partida: qué faltaba en `v0.2`

### 2.1 El firmware ya convertía cuentas a gramos

En `v0.2`, Bogde/HX711 realizaba conceptualmente esta operación:

```text
masa = (lectura bruta - offset de tara) / factor de calibración
```

El resultado parecía una masa porque el factor había sido obtenido
experimentalmente para una carga conocida.

### 2.2 El factor era una constante compilada

La configuración contenía:

```cpp
static const float CALIBRATION_FACTOR = 45.589332F;
```

Ese valor quedaba incorporado al binario. Modificarlo exigía:

1. Abrir el código fuente.
2. Cambiar el literal.
3. Compilar de nuevo.
4. Conectar el programador o USB.
5. Cargar el firmware.

Eso puede servir durante el prototipo, pero no es una política adecuada para
calibrar unidades físicas en campo.

### 2.3 Cada montaje necesita su propio factor

Aunque dos dispositivos utilicen el mismo modelo de célula y el mismo HX711,
pueden existir diferencias debidas a:

- Sensibilidad real de la célula.
- Ganancia y offset del módulo.
- Orientación de los cables.
- Geometría de montaje.
- Transmisión mecánica de la fuerza.
- Tornillos, soportes y precargas.
- Temperatura y deriva.

El firmware puede ser común, pero los datos de calibración pertenecen a cada
unidad física.

### 2.4 Una constante predeterminada sigue siendo necesaria

`v0.3` no elimina el valor compilado. Lo renombra:

```cpp
DEFAULT_CALIBRATION_FACTOR
```

La palabra `DEFAULT` indica que ya no es necesariamente el factor activo. Es un
respaldo utilizado cuando no existe un registro persistente válido.

La prioridad en el arranque es:

```text
factor EEPROM válido
→ usarlo

si no existe
→ usar DEFAULT_CALIBRATION_FACTOR
```

---

## 3. Tara y calibración no son sinónimos

### 3.1 Lectura bruta

El HX711 produce una cuenta digital de 24 bits relacionada con la tensión
diferencial del puente de Wheatstone. Esa cuenta no contiene una unidad física
como gramos.

Podemos representarla como:

```text
R = lectura bruta del ADC
```

### 3.2 Offset o cero

La báscula puede producir una lectura distinta de cero cuando está vacía. La
tara registra esa lectura como referencia:

```text
O = offset de tara
```

Las cuentas netas son:

```text
N = R - O
```

Tara significa decidir qué condición física debe considerarse cero ahora.

### 3.3 Factor de calibración

Si colocamos una masa conocida `M` y obtenemos `N` cuentas netas, calculamos:

```text
F = N / M
```

En este proyecto las unidades conceptuales son:

```text
F = cuentas por gramo
```

La masa estimada será:

```text
M_estimada = N / F
```

### 3.4 Ejemplo numérico real del proyecto

Durante las pruebas se utilizó una referencia de `1500 g`. Una lectura neta
aproximada de `68384` cuentas produce:

```text
F = 68384 cuentas / 1500 g
F ≈ 45.589333 cuentas/g
```

Ese resultado explica el valor provisional `45.589332F`.

### 3.5 El signo negativo puede ser correcto

Si se intercambia la polaridad de la señal de la célula, aumentar la carga puede
reducir la cuenta. En ese montaje:

```text
N < 0
F < 0
```

Al dividir dos valores con el mismo signo:

```text
M_estimada = N / F > 0
```

Por eso `scale_set_calibration_factor()` no rechaza factores negativos. Rechaza
un valor prácticamente cero, `NaN` e infinito.

### 3.6 Qué persiste en `v0.3`

Esta versión guarda:

```text
factor de calibración
```

No guarda:

```text
offset de tara
```

Después de reiniciar, recupera el factor, espera tres segundos y realiza una
tara nueva. La persistencia segura de la tara aparecerá mucho más adelante, en
`v1.1-safe-startup-tare`.

---

## 4. Primer commit: factor modificable durante la ejecución

### 4.1 Referencia

```text
6a966f0 — Allow runtime scale calibration factor
```

### 4.2 Separar valor predeterminado y estado activo

`scale.cpp` introduce:

```cpp
static float current_calibration_factor = 1.0F;
```

Esta variable es:

- `static` a nivel de archivo: ningún otro módulo puede acceder directamente.
- Mutable: puede recibir un valor nuevo durante la ejecución.
- Inicializada: antes de que la aplicación seleccione el factor definitivo,
  contiene el valor neutro `1.0F`.

`config.h` conserva el respaldo compilado, pero `scale` posee el valor activo.

### 4.3 Setter y getter

La interfaz añade:

```cpp
bool scale_set_calibration_factor(float calibration_factor);
float scale_get_calibration_factor(void);
```

El setter controla cualquier modificación. Otros módulos no pueden escribir la
variable interna sin pasar por su validación.

El getter permite consultar el valor que realmente utiliza Bogde.

### 4.4 Actualización coherente de dos estados

Al aceptar un factor se actualizan:

```cpp
hx711.set_scale(calibration_factor);
current_calibration_factor = calibration_factor;
```

Hay dos representaciones del mismo dato:

1. La copia interna utilizada por el objeto `HX711`.
2. La copia privada que el proyecto puede devolver mediante el getter.

El setter mantiene ambas sincronizadas.

### 4.5 Validación de coma flotante

El código rechaza:

```cpp
isnan(calibration_factor)
isinf(calibration_factor)
fabsf(calibration_factor) < 0.000001F
```

Un `float` IEEE 754 puede representar valores que no son números ordinarios:

- `NaN`: resultado indefinido, por ejemplo ciertas operaciones inválidas.
- `+∞` y `-∞`: infinito positivo o negativo.
- Valores finitos muy próximos a cero.

Dividir por un factor cero o casi cero produciría resultados inválidos o
enormes. `fabsf()` obtiene el valor absoluto de un `float` sin eliminar la
validez de factores negativos significativos.

### 4.6 Por qué este commit va antes que la EEPROM

Guardar un número no sirve si el módulo de medida sigue usando siempre una
constante compilada. La dependencia lógica es:

```text
factor mutable y validado
→ almacenamiento persistente
→ calibración interactiva
```

---

## 5. Tres memorias distintas en el ATmega328P

### 5.1 Flash

La flash conserva el programa sin alimentación. En este proyecto contiene:

- Instrucciones compiladas.
- Constantes que el compilador deja en el espacio de programa.
- Literales enviados a flash mediante `F()`.
- El valor predeterminado incorporado al firmware.

El Nano clásico con ATmega328P tiene `32 KiB` de flash; el entorno con
bootloader reserva una parte, por lo que PlatformIO informa `30720` bytes
disponibles para el programa.

### 5.2 SRAM

La SRAM es la memoria de trabajo volátil. Pierde su contenido al apagar. Aloja,
entre otras cosas:

- Variables globales mutables.
- Pila de llamadas.
- Variables locales activas.
- Buffers.
- Literales copiados a RAM por el modelo habitual de Arduino.

El ATmega328P dispone de `2048` bytes. Por eso varios textos largos pueden ser
un problema serio aunque el programa aún quepa en flash.

### 5.3 EEPROM

La EEPROM es memoria de datos no volátil. Conserva su contenido sin
alimentación y puede modificarse desde el programa en ejecución.

El ATmega328P dispone de `1024` bytes de EEPROM y el datasheet especifica una
resistencia típica garantizada de al menos `100000` ciclos de escritura/borrado
por posición.

### 5.4 Persistente no significa ilimitada

La EEPROM no debe utilizarse como si fuera RAM. Este firmware escribe cuando el
usuario guarda o completa una calibración, no en cada iteración de `loop()`.

Si se guardase cada `500 ms`:

```text
100000 escrituras × 0.5 s = 50000 s ≈ 13.9 horas
```

La frecuencia de escritura importa más que el pequeño tamaño del registro.

### 5.5 Programar firmware y escribir EEPROM son operaciones diferentes

El bootloader programa flash. La aplicación usa el periférico EEPROM durante su
ejecución. Cargar un binario nuevo no implica necesariamente borrar la EEPROM;
la política concreta depende de la herramienta y los fuses.

Por eso un registro debe incluir versión y validación. No podemos asumir que la
memoria siempre comienza en cero ni que contiene datos del firmware actual.

---

## 6. Segundo commit: almacenamiento persistente

### 6.1 Referencia

```text
584c0d3 — Add persistent calibration storage
```

### 6.2 Nueva frontera de módulo

Se crean:

```text
calibration_storage.h
calibration_storage.cpp
```

La interfaz pública es:

```cpp
bool calibration_storage_load(float *calibration_factor);
bool calibration_storage_save(float calibration_factor);
bool calibration_storage_clear(void);
```

`app` conoce operaciones de dominio: cargar, guardar y borrar calibración. No
conoce direcciones, bytes, CRC ni la API de Arduino EEPROM.

### 6.3 Contrato de `load()`

El llamador aporta la dirección de una variable:

```cpp
float calibration_factor = DEFAULT_CALIBRATION_FACTOR;

const bool loaded =
    calibration_storage_load(&calibration_factor);
```

Si la función devuelve `true`, ha escrito un valor validado. Si devuelve
`false`, no modifica deliberadamente el respaldo proporcionado por el llamador.

Ese patrón permite:

```text
inicializar con fallback
→ intentar reemplazarlo
→ conservarlo automáticamente si falla la carga
```

### 6.4 Contrato de `save()`

Guardar no significa únicamente ejecutar una instrucción de escritura. La
función:

1. Comprueba espacio.
2. Valida el factor.
3. Construye el registro.
4. Calcula su checksum.
5. Escribe con `EEPROM.put()`.
6. Lee de nuevo con `EEPROM.get()`.
7. Valida la copia leída.
8. Compara el factor recuperado.

Solo entonces devuelve `true`.

### 6.5 Contrato de `clear()`

`clear()` invalida el registro persistente. No modifica el factor que ya está
activo en `scale`.

La consecuencia comunicada al usuario es:

```text
durante esta ejecución
→ continúa el factor actual

después del siguiente reinicio
→ no habrá registro válido
→ se usará el factor predeterminado
```

---

## 7. Anatomía del registro EEPROM

### 7.1 Estructura lógica

El registro es:

```cpp
typedef struct
{
    uint32_t magic;
    uint16_t version;
    float calibration_factor;
    uint16_t checksum;
} calibration_record_t;
```

Cada campo responde a una pregunta:

| Campo | Pregunta que responde |
| --- | --- |
| `magic` | ¿Estos bytes parecen pertenecer a esta aplicación? |
| `version` | ¿Sabemos interpretar este formato? |
| `calibration_factor` | ¿Cuál es el dato útil? |
| `checksum` | ¿Coinciden los datos con los que se guardaron? |

### 7.2 Magic number

```cpp
static const uint32_t CALIBRATION_MAGIC = 0x4C43414CUL;
```

El valor hexadecimal representa conceptualmente `LCAL`:

```text
4C = L
43 = C
41 = A
4C = L
```

No es una garantía criptográfica. Reduce mucho la probabilidad de interpretar
bytes aleatorios como un registro del proyecto.

El ATmega328P es little-endian. Si observamos directamente los bytes escritos
por la estructura, el orden de memoria de ese entero será el inverso al orden
con el que escribimos sus dígitos hexadecimales. La comparación funciona porque
se escribe y se lee con la misma representación.

### 7.3 Versión de formato

```cpp
static const uint16_t CALIBRATION_FORMAT_VERSION = 1U;
```

Si una versión futura añadiese campos o cambiase su significado, debería
incrementar este valor. Así, el firmware nuevo puede rechazar con seguridad un
registro antiguo que no sabe interpretar.

La versión del registro no es el tag Git. Son conceptos diferentes:

```text
v0.3
→ versión del firmware

CALIBRATION_FORMAT_VERSION = 1
→ versión del esquema de bytes persistentes
```

### 7.4 Tamaño y padding

La suma visible de campos es:

```text
4 + 2 + 4 + 2 = 12 bytes
```

En el ABI AVR utilizado, el registro ocupa esos 12 bytes. Sin embargo, C y C++
permiten padding entre campos en otras plataformas. `EEPROM.put()` escribe
`sizeof(calibration_record_t)`, por lo que este formato binario no debe
considerarse automáticamente portable a cualquier microcontrolador.

### 7.5 Comprobación del espacio

```cpp
const int final_address =
    CALIBRATION_EEPROM_ADDRESS +
    (int)sizeof(calibration_record_t);

return final_address <= (int)EEPROM.length();
```

La dirección final se interpreta como el primer byte posterior al registro. Si
el registro comienza en cero y ocupa 12 bytes, utiliza las posiciones `0` a
`11`; la dirección posterior es `12`.

La comparación con `<=` es correcta porque `EEPROM.length()` devuelve el número
de bytes, no el último índice válido.

---

## 8. CRC-16/CCITT y detección de corrupción

### 8.1 Qué hace un checksum

El checksum resume varios campos en un valor pequeño. Al cargar:

```text
recalcular resumen
→ compararlo con el resumen guardado
```

Si un bit cambia, normalmente el resultado ya no coincide.

### 8.2 Parámetros utilizados

El proyecto usa:

```text
anchura:    16 bits
polinomio:  0x1021
valor inicial: 0xFFFF
```

El nombre general es CRC-16/CCITT, aunque una identificación completa de una
variante CRC también debe especificar reflexión, orden de bytes y XOR final.
Aquí la autoridad es la implementación concreta del proyecto.

### 8.3 Actualización de un byte

```cpp
crc ^= (uint16_t)data << 8U;
```

El byte se sitúa en la parte alta del acumulador. Después se procesan ocho bits:

```cpp
for (uint8_t bit = 0U; bit < 8U; ++bit)
```

Si el bit superior estaba activo, se desplaza y se aplica el polinomio con XOR:

```cpp
(crc << 1U) ^ 0x1021U
```

Si no estaba activo, solo se desplaza.

### 8.4 Orden explícito de bytes

Las funciones `crc16_add_uint16()` y `crc16_add_uint32()` incorporan primero el
byte menos significativo. Por ejemplo:

```text
0x12345678
→ 0x78, 0x56, 0x34, 0x12
```

El orden forma parte del formato. Cambiarlo cambiaría el checksum aunque los
campos numéricos fueran iguales.

### 8.5 Qué campos protege

El cálculo incorpora:

```text
magic
version
bits del calibration_factor
```

No incorpora el propio campo `checksum`, porque eso crearía una definición
circular.

### 8.6 Qué no ofrece un CRC

Un CRC:

- Detecta muchos errores accidentales.
- No demuestra autenticidad.
- No cifra el dato.
- No impide una modificación intencionada.
- No convierte una escritura de varios bytes en atómica.

Para calibración local, el objetivo es detectar corrupción o datos no válidos,
no resistir un atacante.

---

## 9. Representación binaria del `float`

### 9.1 El CRC necesita bytes, no el valor matemático

Para que el checksum proteja exactamente lo almacenado, debe procesar la
representación binaria del factor.

No basta con convertirlo a entero:

```cpp
(uint32_t)calibration_factor
```

Esa conversión cambiaría el valor numérico y descartaría la fracción.

### 9.2 Por qué no se usa un puntero reinterpretado

Una tentación sería:

```cpp
uint32_t bits = *(uint32_t *)&calibration_factor;
```

Ese acceso puede violar las reglas de aliasing del lenguaje: un objeto `float`
no debe leerse arbitrariamente como si fuese un objeto `uint32_t`.

### 9.3 Uso de `memcpy()`

El código hace:

```cpp
uint32_t calibration_factor_bits = 0UL;

memcpy(
    &calibration_factor_bits,
    &record->calibration_factor,
    sizeof(calibration_factor_bits)
);
```

`memcpy()` copia bytes de representación sin afirmar que el objeto original
tiene otro tipo.

### 9.4 Comprobación en compilación

```cpp
static_assert(
    sizeof(float) == sizeof(uint32_t),
    "This storage format requires a 32-bit float."
);
```

`static_assert` se evalúa al compilar. Si la condición es falsa, el firmware no
se construye.

Garantiza:

```text
float y uint32_t ocupan el mismo número de bytes
```

No garantiza por sí sola:

- Que cualquier plataforma use IEEE 754.
- El endianness.
- El padding de la estructura.
- La compatibilidad con otro compilador.
- La atomicidad de EEPROM.

### 9.5 Validación semántica adicional

Un CRC correcto solo dice que los bits coinciden. Esos bits todavía podrían
representar `NaN`, infinito o un factor casi cero guardado deliberadamente.

Por eso `record_is_valid()` combina:

```text
identidad
+ versión
+ validez numérica
+ checksum
```

---

## 10. Cómo trabaja la biblioteca EEPROM

### 10.1 Objeto global

Al incluir:

```cpp
#include <EEPROM.h>
```

se obtiene el objeto `EEPROM`, cuya API permite acceder a la EEPROM interna del
AVR.

### 10.2 `EEPROM.length()`

Devuelve el número de posiciones disponibles. En el ATmega328P son `1024`.

### 10.3 `EEPROM.get()`

```cpp
EEPROM.get(address, record);
```

Es una función plantilla. Deduce el tipo de `record` y lee tantos bytes como
ocupa ese tipo, colocándolos en el objeto existente.

No devuelve mágicamente una estructura desde la EEPROM. Recorre su
representación byte a byte mediante la implementación de la biblioteca.

### 10.4 `EEPROM.put()`

```cpp
EEPROM.put(address, record);
```

También deduce el tipo y recorre sus bytes. En el core AVR, `put()` utiliza una
escritura de actualización: un byte se programa físicamente solo si difiere del
valor ya almacenado.

Esto reduce desgaste cuando parte del registro no cambia, pero no crea wear
levelling entre direcciones.

### 10.5 El historial no fija la versión de plataforma

`platformio.ini` especifica:

```ini
platform = atmelavr
framework = arduino
```

sin una versión exacta. Por tanto, el tag fija nuestro código y la API que usa,
pero no identifica de forma reproducible cada revisión de PlatformIO, Arduino
Core AVR o la biblioteca EEPROM descargada en una instalación histórica.

La explicación anterior sigue la implementación oficial AVR correspondiente a
esa API; al reproducir exactamente un build antiguo convendría fijar versiones.

---

## 11. Cargar, guardar y borrar paso a paso

### 11.1 Carga

```text
comprobar puntero
→ comprobar espacio
→ crear registro local inicializado a cero
→ EEPROM.get()
→ validar magic
→ validar versión
→ validar float
→ recalcular CRC
→ copiar factor al parámetro de salida
→ true
```

La salida se escribe al final. Esto evita entregar un dato parcialmente validado.

### 11.2 Guardado

```text
comprobar espacio
→ validar factor
→ rellenar registro local
→ calcular CRC
→ EEPROM.put()
→ leer registro de verificación
→ validar registro leído
→ comparar float recuperado
→ true
```

La comparación directa del `float` es apropiada aquí porque se espera recuperar
exactamente los mismos bits, no el resultado de otro cálculo aproximado.

### 11.3 Borrado lógico

El código escribe:

```cpp
const uint32_t invalid_magic = 0UL;
EEPROM.put(CALIBRATION_EEPROM_ADDRESS, invalid_magic);
```

Solo invalida `magic`. Los demás bytes pueden seguir conteniendo la calibración
anterior, pero `record_is_valid()` nunca la aceptará.

Esto es borrado lógico:

```text
registro inutilizable para la aplicación
≠
todos los bytes físicamente puestos a cero
```

### 11.4 Verificación del borrado

Se lee de nuevo el entero inicial y se comprueba:

```cpp
return stored_magic != CALIBRATION_MAGIC;
```

La función confirma que el registro ya no conserva la firma válida.

### 11.5 Debilidad frente a un corte de alimentación

El registro ocupa varios bytes y se escribe en un único slot. Si se pierde
alimentación a mitad de `EEPROM.put()`:

- El registro anterior puede quedar parcialmente sustituido.
- El CRC probablemente hará que la carga falle.
- El arranque usará el valor predeterminado.
- Puede perderse la última calibración válida.

El diseño detecta corrupción, pero no garantiza conservar la versión anterior.
Una estrategia más robusta usaría dos slots, contadores de secuencia y un orden
de commit definido.

---

## 12. Tercer commit: calibración por puerto serie

### 12.1 Referencia

```text
69b929b — Add serial calibration workflow
```

### 12.2 La calibración es un proceso, no una sola llamada

El usuario debe realizar acciones físicas en un orden determinado:

1. Retirar la carga medida.
2. Confirmar el cero.
3. Esperar a que termine la tara.
4. Colocar una masa conocida.
5. Esperar estabilidad.
6. Confirmar la masa.
7. Obtener muestras netas.
8. Calcular, aplicar y guardar el factor.

Mientras espera una acción humana, el programa debe recordar dónde se encuentra.

### 12.3 Enumeración de estados

```cpp
typedef enum
{
    CALIBRATION_IDLE,
    CALIBRATION_WAITING_FOR_ZERO,
    CALIBRATION_WAITING_FOR_MASS
} calibration_state_t;
```

La variable:

```cpp
static calibration_state_t calibration_state = CALIBRATION_IDLE;
```

es la memoria del proceso.

### 12.4 Estado, evento, guarda y acción

Una transición puede describirse con cuatro elementos:

- Estado actual: dónde está el proceso.
- Evento: qué ocurrió.
- Guarda: qué condición debe cumplirse.
- Acción: qué hace el programa y a qué estado pasa.

Ejemplo:

```text
estado: WAITING_FOR_MASS
evento: confirmación
guarda: señal neta suficiente y almacenamiento correcto
acción: calcular, aplicar, guardar y pasar a IDLE
```

### 12.5 Diagrama de estados

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> WAIT_ZERO: iniciar
    WAIT_ZERO --> WAIT_MASS: confirmar cero
    WAIT_MASS --> IDLE: calibración correcta
    WAIT_MASS --> WAIT_MASS: lectura o señal inválida
    WAIT_ZERO --> IDLE: cancelar
    WAIT_MASS --> IDLE: cancelar o fallo de guardado
```

Un error recuperable de lectura o señal conserva `WAITING_FOR_MASS`; el usuario
puede estabilizar la carga y confirmar de nuevo.

### 12.6 Un mismo comando cambia de significado según el estado

La orden `c` se envía a:

```cpp
process_calibration_confirmation();
```

La función interpreta:

| Estado actual | Efecto de `c` |
| --- | --- |
| `IDLE` | Inicia calibración |
| `WAITING_FOR_ZERO` | Ejecuta tara y pide la masa |
| `WAITING_FOR_MASS` | Calcula y guarda el factor |

La entrada no necesita tres comandos diferentes porque el estado aporta el
contexto.

---

## 13. Inicio y confirmación del cero

### 13.1 `start_calibration()`

Al iniciar:

```cpp
measurement_available = false;
level_indicator_reset();
calibration_state = CALIBRATION_WAITING_FOR_ZERO;
```

La medida anterior deja de ser representativa durante el procedimiento. El
indicador de nivel libera su estado antes de que los LED comuniquen otra cosa.

### 13.2 Esperar no significa bloquear

El firmware no ejecuta:

```cpp
while (usuario_no_confirme) { }
```

Guarda el estado y retorna a `app_update()`. Las siguientes iteraciones pueden
leer Serial, botones y actualizar patrones.

### 13.3 `confirm_calibration_zero()`

La confirmación del cero ejecuta:

```cpp
scale_tare();
```

Después cambia el estado:

```cpp
calibration_state = CALIBRATION_WAITING_FOR_MASS;
```

y comunica la masa configurada:

```cpp
CALIBRATION_MASS_GRAMS = 1500.0F;
```

### 13.4 La tara sigue siendo bloqueante

La espera del usuario es no bloqueante, pero `scale_tare()` solicita
`TARE_SAMPLES` lecturas a Bogde y espera a reunirlas. Durante ese intervalo no
se procesan botones ni Serial.

Por tanto, describir toda `v0.3` como no bloqueante sería falso. La arquitectura
es cooperativa entre eventos humanos, con algunas operaciones de sensor
intencionadamente bloqueantes.

---

## 14. Completar la calibración

### 14.1 Leer cuentas netas

`scale_read_net_counts()` llama a:

```cpp
hx711.get_value(samples)
```

En Bogde, `get_value()` representa conceptualmente:

```text
media de lecturas brutas - offset
```

No llama a `get_units()`, porque todavía no queremos dividir por el factor
antiguo. Necesitamos las cuentas netas para calcular el factor nuevo.

### 14.2 Validar puntero, muestras y disponibilidad

La función rechaza:

- Puntero nulo.
- Cero muestras.
- HX711 que no esté listo dentro del timeout.

Solo escribe `*net_counts` cuando puede obtener el resultado.

### 14.3 Señal mínima

```cpp
fabsf(net_counts) < MINIMUM_CALIBRATION_SIGNAL_COUNTS
```

rechaza una calibración realizada sin carga significativa. En esta versión el
umbral es provisional:

```cpp
5000.0F
```

No demuestra que la masa colocada sea la correcta. Solo evita dividir una señal
prácticamente nula por la masa configurada.

### 14.4 Cálculo

```cpp
const float new_calibration_factor =
    net_counts / CALIBRATION_MASS_GRAMS;
```

Si `net_counts` es negativo, el factor también lo será. No se usa valor absoluto
porque el signo forma parte de la relación de conversión.

### 14.5 Orden transaccional parcial

Antes de aplicar el factor nuevo, se guarda:

```cpp
const float previous_calibration_factor =
    scale_get_calibration_factor();
```

El flujo es:

```text
recordar factor anterior
→ validar y aplicar factor nuevo
→ intentar persistirlo
```

Si el guardado falla:

```text
restaurar factor anterior
→ cancelar calibración
→ mostrar error
```

### 14.6 Por qué no se guarda antes de aplicar

`scale_set_calibration_factor()` es la autoridad de validación del módulo de
medida. Guardar primero podría persistir un valor que `scale` rechaza.

### 14.7 Por qué hay rollback

Sin restauración, un fallo de EEPROM produciría una contradicción:

```text
ejecución actual → factor nuevo
siguiente arranque → factor anterior o predeterminado
```

El rollback mantiene una política más clara: si no se pudo completar la
persistencia, la operación completa se considera cancelada.

### 14.8 El rollback también puede fallar

El código comprueba la restauración:

```cpp
if (!scale_set_calibration_factor(previous_calibration_factor))
```

En condiciones normales el valor anterior ya había sido validado, pero comprobar
el retorno evita ocultar una inconsistencia extraordinaria.

---

## 15. Comandos serie y exclusión de operaciones

### 15.1 Tabla de comandos

| Comando | Función normal | Durante calibración |
| --- | --- | --- |
| `t` | Tara | Rechazado |
| `c` | Iniciar o confirmar paso | Confirmar paso |
| `q` | Informa que no hay calibración | Cancelar |
| `s` | Guardar factor activo | Rechazado |
| `x` | Invalidar registro EEPROM | Rechazado |

Se aceptan mayúsculas y minúsculas.

### 15.2 `clear_serial_input()`

Después de leer el primer carácter, se descarta todo lo que permanezca en el
buffer RX:

```cpp
while (Serial.available() > 0)
{
    Serial.read();
}
```

Esto elimina, por ejemplo, `\r` y `\n` enviados por el monitor serie y evita que
se interpreten como comandos desconocidos en iteraciones posteriores.

También descarta comandos adicionales recibidos en el mismo lote. Es una
política deliberadamente simple, no un parser general.

### 15.3 Operaciones incompatibles

Durante calibración se bloquean tara, guardado manual y borrado porque podrían
cambiar las condiciones en mitad del flujo.

La exclusión no usa hilos ni mutex. La aplicación tiene un solo flujo de
ejecución cooperativo y consulta:

```cpp
calibration_is_active()
```

antes de decidir.

---

## 16. Cuarto commit: pulsador físico de calibración

### 16.1 Referencia

```text
4e4ca00 — Add physical calibration button
```

### 16.2 Segundo objeto `button_t`

```cpp
static button_t tare_button;
static button_t calibration_button;
```

La modularización de `v0.2` permite reutilizar el mismo algoritmo con dos
estados independientes.

### 16.3 Nuevo pin

```cpp
static const uint8_t CALIBRATION_BUTTON_PIN = 8U;
```

El pulsador utiliza `INPUT_PULLUP`, igual que el de tara:

```text
abierto → HIGH
pulsado → LOW
```

### 16.4 Pulsación larga para iniciar

Fuera de calibración:

```cpp
button_was_held(
    &calibration_button,
    CALIBRATION_START_HOLD_MS
)
```

con un tiempo de `3000 ms` reduce inicios accidentales.

Durante calibración, una pulsación breve confirma cada paso. La misma entrada
física cambia de interpretación según el estado de aplicación.

### 16.5 Estado añadido al pulsador

`button_t` incorpora:

```cpp
uint32_t pressed_since_ms;
bool hold_event_reported;
```

`pressed_since_ms` recuerda cuándo comenzó la pulsación estable. El booleano
impide emitir el evento largo en todas las iteraciones posteriores.

### 16.6 Evento de una sola vez

Cuando se alcanza la duración:

```cpp
button->hold_event_reported = true;
return true;
```

Mientras el usuario siga pulsando, devuelve `false`. Al soltar y volver a
pulsar, el estado se rearma.

### 16.7 Overflow de `millis()`

El tiempo se comprueba con resta sin signo:

```cpp
now - button->pressed_since_ms
```

El cálculo modular funciona a través del desbordamiento de `millis()` siempre
que el intervalo comparado sea mucho menor que el rango completo de 32 bits.

---

## 17. Compartir los LED: separar lógica y salida física

### 17.1 El conflicto

En `v0.2`, `level_indicator` escribía directamente los pines. Ahora los mismos
tres LED deben indicar:

- Nivel normal.
- Tara en curso.
- Espera del cero.
- Espera de la masa.
- Éxito.
- Error.

Dos módulos que escriben independientemente los mismos pines pueden sobrescribir
sus salidas.

### 17.2 Quinto commit

```text
2f34cd2 — Extract shared indicator LED module
```

Se crea:

```text
indicator_leds.h
indicator_leds.cpp
```

Su interfaz solo conoce salidas físicas:

```cpp
void indicator_leds_set(
    bool low_led_on,
    bool medium_led_on,
    bool high_led_on
);
```

### 17.3 Dos capas de significado

```text
level_indicator
→ decide LOW/MEDIUM/HIGH con histéresis

operation_indicator
→ decide patrón de operación

indicator_leds
→ escribe los tres pines
```

`indicator_leds` no sabe qué significa cada combinación.

### 17.4 Propiedad coordinada por `app`

No existe todavía un árbitro formal de recursos. `app` evita la competencia
mediante orden y estados:

- Reinicia el nivel antes de iniciar una operación.
- Durante calibración no actualiza el nivel.
- Durante patrones temporales retorna temprano.
- Al terminar libera el indicador de operación.
- La siguiente medida válida vuelve a representar el nivel.

Es propiedad temporal por protocolo de aplicación.

---

## 18. Sexto y séptimo commit: señalización de operaciones

### 18.1 Referencias

```text
933f002 — Add tare and calibration LED indication
2fbe1a4 — Add calibration result feedback and physical cancel
```

### 18.2 Modos visuales

```cpp
typedef enum
{
    OPERATION_INDICATOR_NONE,
    OPERATION_INDICATOR_TARE,
    OPERATION_INDICATOR_CALIBRATION_ZERO,
    OPERATION_INDICATOR_CALIBRATION_MASS,
    OPERATION_INDICATOR_SUCCESS,
    OPERATION_INDICATOR_ERROR
} operation_indicator_mode_t;
```

### 18.3 Significado físico

| Modo | Patrón |
| --- | --- |
| `NONE` | LED apagados/liberados |
| `TARE` | Los tres encendidos |
| `CALIBRATION_ZERO` | LOW parpadea lentamente |
| `CALIBRATION_MASS` | MEDIUM parpadea lentamente |
| `SUCCESS` | Los tres parpadean dos veces rápido |
| `ERROR` | HIGH parpadea tres veces rápido |

### 18.4 Modos persistentes y temporales

Un modo persistente continúa hasta una orden explícita:

```text
TARE, CALIBRATION_ZERO, CALIBRATION_MASS
```

Un modo temporal termina después de un número de destellos:

```text
SUCCESS, ERROR
```

`return_mode` permite que un error temporal regrese al estado visual desde el
que se puede reintentar.

Ejemplo:

```text
espera de masa
→ error de señal
→ tres destellos HIGH
→ vuelve a parpadear MEDIUM
```

### 18.5 Patrón no bloqueante

El módulo no usa `delay()` para parpadear. Conserva:

```cpp
last_blink_change_ms
blink_led_on
completed_flashes
target_flashes
```

Cada llamada a `operation_indicator_update()` comprueba si ha transcurrido el
periodo. Si no, retorna inmediatamente.

### 18.6 Contar un destello completo

El contador aumenta al pasar de encendido a apagado:

```cpp
if (mode_is_temporary(current_mode) && !blink_led_on)
{
    ++completed_flashes;
}
```

Así, una fase visible encendida seguida de su apagado cuenta como un destello.

### 18.7 Pausa lógica durante feedback temporal

`app_update()` actualiza primero el patrón y después pregunta:

```cpp
operation_indicator_is_temporary_active()
```

Mientras sea `true`, retorna. No se bloquea la CPU con un bucle, pero la
aplicación decide no medir ni procesar otras órdenes durante esos pocos
destellos.

No bloqueante significa aquí:

```text
no monopoliza el flujo esperando tiempo
```

No significa:

```text
todas las funciones de la aplicación continúan ejecutándose
```

### 18.8 Cancelación física

Durante calibración, el botón D4 deja de significar tara:

```text
operación normal → tara
calibración → cancelar
```

Esto evita necesitar un tercer pulsador y ofrece una salida física aunque no
haya monitor serie.

---

## 19. La macro `F()` y la SRAM

### 19.1 El problema detectado

Al crecer los mensajes de diagnóstico, una compilación llegó a informar:

```text
SRAM estática: 2643 / 2048 bytes (129.1 %)
```

Ese firmware no podía ejecutarse correctamente: las variables globales ya
superaban la SRAM disponible antes de reservar pila.

### 19.2 Literales ordinarios en Arduino AVR

Una llamada como:

```cpp
Serial.println("Calibration completed successfully.");
```

necesita que la cadena sea accesible desde el espacio de datos esperado por la
sobrecarga ordinaria. El toolchain reserva flash para el literal y, según el
modelo generado, una copia ocupa SRAM durante la ejecución.

### 19.3 `F()`

```cpp
Serial.println(F("Calibration completed successfully."));
```

la macro `F()` produce un tipo especial que selecciona la sobrecarga de
`Print` capaz de leer la cadena desde flash byte a byte.

La cadena no necesita una copia permanente en SRAM.

### 19.4 Resultado histórico

Tras mover los literales largos a flash, la compilación validada informó:

```text
SRAM estática: 723 / 2048 bytes (35.3 %)
Flash:        11208 / 30720 bytes (36.5 %)
```

Se intercambia algo de código/flash por una reducción enorme de SRAM, que era
el recurso crítico.

### 19.5 No todos los textos quedaron envueltos

El tag todavía contiene algunos literales ordinarios. La conversión resolvió el
problema funcional, pero no fue una normalización absoluta. La fuente anotada
conserva esa realidad histórica.

### 19.6 Arquitectura Harvard

En AVR, flash y SRAM pertenecen a espacios de direcciones diferentes. No basta
con tratar siempre un puntero a flash como un puntero ordinario a RAM. Las
abstracciones `F()`, `__FlashStringHelper` y las rutinas de lectura de programa
ocultan parte de esa diferencia.

---

## 20. Octavo commit: una errata también forma parte del historial

### 20.1 Referencia

```text
51f6f4b — Fix operation indicator filename
```

El archivo nació como:

```text
operaton_indicator.cpp
```

faltando la segunda `i` de `operation`.

### 20.2 El programa podía compilar

PlatformIO compila todos los `.cpp` de `src/`. El nombre incorrecto no impedía
que las definiciones se enlazasen con `operation_indicator.h`.

### 20.3 Por qué corregirlo igualmente

La errata perjudicaba:

- Búsquedas.
- Navegación entre cabecera e implementación.
- Consistencia mental.
- Scripts futuros que esperasen el nombre lógico.
- Presentación profesional del repositorio.

El commit es un cambio de nombre, no una reimplementación de 287 líneas. En Git
puede verse como alta y baja según el comando, pero el contenido permanece.

---

## 21. Noveno commit y cierre del hito

### 21.1 Referencia

```text
7efcc39 — Update project seed after persistent calibration
```

No cambia el firmware ejecutable. Actualiza la memoria técnica para que una
sesión futura pueda reconstruir:

- Arquitectura.
- Funciones disponibles.
- Controles físicos y serie.
- Señalización.
- Estado de validación.
- Próximo paso.

### 21.2 Documentación como parte del hito

Un producto no queda reproducible solo porque exista un binario. También hay
que conservar qué se construyó, cómo se usa, qué se validó y qué limitaciones
persisten.

### 21.3 Tag final

```text
v0.3-persistent-calibration
```

resume dos propiedades:

- `calibration`: el dispositivo calcula el factor mediante un flujo guiado.
- `persistent`: el factor validado sobrevive a un reinicio mediante EEPROM.

No significa todavía:

- Tara persistente.
- Escritura atómica frente a cortes.
- Wear levelling.
- Driver HX711 propio.
- Eliminación de Arduino.
- Pruebas unitarias nativas.

---

## 22. Arranque completo de `v0.3`

### 22.1 Orden de inicialización

`app_init()` realiza:

```text
iniciar Serial
→ inicializar botón de tara
→ inicializar botón de calibración
→ inicializar pines LED
→ reiniciar indicador de nivel
→ inicializar indicador de operación
→ inicializar HX711
→ intentar cargar factor EEPROM
→ aplicar factor cargado o predeterminado
→ esperar tres segundos
→ realizar tara automática
→ mostrar controles
```

### 22.2 Por qué se carga antes de tarar

Bogde conserva por separado factor y offset. La tara utiliza cuentas brutas para
definir el offset; el factor puede aplicarse antes sin alterar el cero obtenido.

### 22.3 Fallo del HX711

Si `scale_init()` falla, se imprime error y se entra en:

```cpp
while (true)
{
    delay(1000);
}
```

Es un estado de fallo bloqueante. En esta etapa no existe una máquina de estados
general de errores ni watchdog de recuperación.

### 22.4 EEPROM inválida

No se considera un fallo fatal. Se imprime diagnóstico y se utiliza:

```cpp
DEFAULT_CALIBRATION_FACTOR
```

### 22.5 Factor final inválido

Si incluso el factor seleccionado es rechazado por `scale`, el programa se
detiene. El valor predeterminado forma parte del firmware y debería haber sido
validado durante desarrollo; fallar aquí indica una configuración incoherente.

### 22.6 Tara automática y limitación de seguridad

El arranque espera tres segundos y tara automáticamente. Si el recipiente tiene
una carga real durante el encendido, esa carga se convierte en cero.

Esta limitación no pertenece a la calibración del factor, pero será importante
en la evolución hasta `v1.1-safe-startup-tare`.

---

## 23. Una iteración de `app_update()`

El orden exacto es una política de prioridad:

```text
1. actualizar patrón visual
2. pausar si el patrón temporal sigue activo
3. procesar un comando serie
4. volver a comprobar patrón temporal
5. si calibra: permitir cancelación y confirmación
6. si no calibra: detectar inicio por pulsación larga
7. procesar tara normal
8. actualizar medida
9. imprimir periódicamente
```

### 23.1 Por qué se comprueba dos veces el patrón temporal

Un comando serie puede completar una calibración o producir un error y comenzar
un patrón. Sin la segunda comprobación, la misma iteración continuaría con
botones o medida normal antes de respetar ese nuevo estado visual.

### 23.2 Retornos tempranos

Los `return` expresan prioridades y exclusiones. No son errores ni salidas del
programa completo: terminan únicamente la iteración actual de `app_update()`.

Arduino volverá a llamar `loop()` inmediatamente.

### 23.3 Lectura normal suspendida durante calibración

Mientras `calibration_state != IDLE`, no se ejecuta:

```cpp
update_weight_measurement();
```

Esto evita que el indicador de nivel compita con los LED de calibración y evita
presentar medidas durante un proceso que modifica cero y escala.

---

## 24. Mapa de arquitectura en `v0.3`

```mermaid
flowchart TD
    Main["main.cpp"] --> App["app.cpp"]
    App --> Button["button"]
    App --> Scale["scale"]
    App --> Storage["calibration_storage"]
    App --> Level["level_indicator"]
    App --> Operation["operation_indicator"]
    Level --> LEDs["indicator_leds"]
    Operation --> LEDs
    Scale --> Bogde["Bogde / HX711"]
    Storage --> EEPROM["Arduino EEPROM"]
```

### 24.1 Propiedad del estado

| Estado | Propietario |
| --- | --- |
| Última masa y disponibilidad | `app.cpp` |
| Estado del flujo de calibración | `app.cpp` |
| Estado de cada botón | Cada `button_t` creado por `app` |
| Factor activo y objeto HX711 | `scale.cpp` |
| Registro persistente temporal | `calibration_storage.cpp` |
| Nivel actual | `level_indicator.cpp` |
| Modo y fase de patrón | `operation_indicator.cpp` |
| Pines físicos de LED | `indicator_leds.cpp` |

### 24.2 Dependencias concretas que permanecen

- `scale.cpp` depende de Bogde y Arduino.
- `calibration_storage.cpp` depende de `EEPROM.h` y Arduino.
- Los módulos de entrada y salida dependen de Arduino GPIO y tiempo.
- `app.cpp` depende directamente de `Serial`, `millis()` y `delay()`.

La modularización permite ver esas dependencias, pero todavía no las abstrae.

---

## 25. Recorrido completo de una calibración correcta

### 25.1 Inicio por Serial

```text
Serial recibe 'c'
→ process_serial_commands()
→ process_calibration_confirmation()
→ start_calibration()
→ estado WAITING_FOR_ZERO
→ LOW parpadea
```

### 25.2 Confirmación del cero

```text
Serial recibe 'c'
→ confirm_calibration_zero()
→ los tres LED encendidos
→ scale_tare()
→ estado WAITING_FOR_MASS
→ MEDIUM parpadea
```

### 25.3 Confirmación de la masa

```text
Serial recibe 'c'
→ complete_calibration()
→ scale_read_net_counts(..., 20)
→ validar |cuentas| >= 5000
→ factor = cuentas / 1500 g
→ scale_set_calibration_factor()
→ calibration_storage_save()
→ estado IDLE
→ dos destellos de éxito
```

### 25.4 Reanudación

Cuando termina el patrón temporal:

```text
operation_indicator → NONE
→ app vuelve a medir
→ primera masa válida
→ level_indicator selecciona un nivel
→ LED vuelve a representar LOW/MEDIUM/HIGH
```

### 25.5 Siguiente reinicio

```text
calibration_storage_load()
→ magic, versión, factor y CRC válidos
→ scale_set_calibration_factor(factor_guardado)
→ tara automática nueva
→ medida normal con el factor recuperado
```

---

## 26. Flujos de error y recuperación

### 26.1 HX711 sin datos durante la muestra

```text
scale_read_net_counts() → false
→ no cambia estado
→ tres destellos HIGH
→ vuelve a WAITING_FOR_MASS
```

El usuario puede mantener la masa y confirmar otra vez.

### 26.2 Señal demasiado pequeña

```text
|net_counts| < 5000
→ factor no calculado/aplicado
→ error temporal
→ vuelve a esperar masa
```

### 26.3 Factor calculado inválido

`scale_set_calibration_factor()` devuelve `false`. La calibración permanece en
espera de masa y se puede reintentar.

### 26.4 Fallo de almacenamiento

```text
factor nuevo aplicado
→ save() falla
→ restaurar factor anterior
→ estado IDLE
→ cancelar flujo
→ error temporal sin retorno a calibración
```

### 26.5 Cancelación voluntaria

`q` o el botón TARE durante calibración:

```text
estado IDLE
→ medida inválida
→ liberar indicador de operación
→ reiniciar indicador de nivel
→ conservar factor activo anterior
```

La tara realizada al confirmar el cero sí permanece en el objeto HX711 durante
esa ejecución. El mensaje afirma que no cambia el factor, no que restaure el
offset anterior.

### 26.6 Estado de calibración inesperado

El `default` del `switch` recupera `IDLE`, invalida la medida, libera LED y
notifica el error. Es una defensa ante corrupción lógica, aunque una corrupción
grave de memoria no puede resolverse completamente con esa rama.

---

## 27. Qué ocurre realmente en memoria

### 27.1 Objetos estáticos

Entre los objetos persistentes en SRAM durante toda la ejecución aparecen:

- Dos `button_t`.
- `latest_weight_grams`.
- `measurement_available`.
- `last_print_ms`.
- `calibration_state`.
- El objeto `HX711` y el factor activo.
- Estado de nivel.
- Estado y contadores del indicador de operación.
- Buffers internos de Serial y dependencias.

### 27.2 Objetos locales

`calibration_record_t record = {};` vive normalmente en la pila durante la
llamada. La inicialización `{}` pone sus miembros a cero. El formato no debería
depender del contenido de posibles bytes de padding.

En `save()` existen en distintos momentos un registro a escribir y otro de
verificación. El compilador puede reutilizar espacio si demuestra que sus vidas
no se solapan, pero no debemos suponerlo sin inspeccionar el binario.

### 27.3 EEPROM no se mapea como SRAM ordinaria

Una dirección EEPROM `0` no es el puntero SRAM `0`. La biblioteca invoca las
rutinas/periférico específicos del AVR para leer y programar memoria no volátil.

### 27.4 El registro no es una variable viva en EEPROM

La estructura local se serializa como bytes. Después de `put()`, no existe un
objeto C++ ejecutándose dentro de la EEPROM. Al cargar, `get()` reconstruye
bytes en otro objeto de SRAM.

### 27.5 Pila disponible

El porcentaje de SRAM estática no incluye el máximo de pila en ejecución. Que
el build use `723` bytes estáticos no significa que queden exactamente `1325`
bytes seguros en cualquier instante: también importan pila, buffers y posibles
allocaciones internas.

---

## 28. Fuente anotada: guía de lectura

### 28.1 Orden recomendado

1. `config.h`.
2. `scale.h` y `scale.cpp`.
3. `calibration_storage.h` y `calibration_storage.cpp`.
4. `button.h` y `button.cpp`.
5. `indicator_leds.h` y `indicator_leds.cpp`.
6. `operation_indicator.h` y `operation_indicator.cpp`.
7. `level_indicator.h` y `level_indicator.cpp`.
8. `app.h` y `app.cpp`.
9. `main.cpp`.
10. `platformio.ini`.

### 28.2 `config.h`

Busca qué constantes son:

- Propiedades físicas del montaje.
- Política de interfaz.
- Parámetros de validación.
- Valores temporales.
- Respaldo de calibración.

No todas las constantes tienen el mismo motivo para cambiar.

### 28.3 `scale`

Sigue tres rutas diferentes:

```text
set factor → set_scale()
masa → get_units()
cuentas de calibración → get_value()
```

La diferencia entre `get_units()` y `get_value()` es esencial.

### 28.4 `calibration_storage`

Lee primero `record_is_valid()`, después `load()`, `save()` y `clear()`. Luego
vuelve hacia atrás hasta `calculate_record_checksum()` y las funciones de bytes.

### 28.5 `button`

Distingue dos capas:

```text
button_update_state()
→ actualiza transición estable y detecta pulsación

button_was_held()
→ reutiliza el estado y añade criterio temporal
```

### 28.6 Indicadores

Compara:

- Estado lógico de nivel.
- Modo de operación.
- Salida física de los tres pines.

### 28.7 `app.cpp`

No intentes memorizar sus 837 líneas. Divide la lectura en recorridos:

1. Arranque.
2. Tara.
3. Calibración correcta.
4. Error recuperable.
5. Fallo de guardado.
6. Cancelación.
7. Operación normal.

---

## 29. Decisiones buenas y deudas técnicas

### 29.1 Decisiones sólidas para esta etapa

- Factor activo encapsulado y validado.
- Respaldo predeterminado explícito.
- Módulo de almacenamiento separado.
- Magic y versión.
- CRC sobre representación exacta.
- Lectura posterior a escritura.
- Máquina de estados explícita.
- Un mismo flujo para Serial y botón.
- Pulsación larga de inicio.
- Feedback visual sin `delay()`.
- Rollback ante fallo de persistencia.
- Textos en flash para respetar SRAM.

### 29.2 Un único slot EEPROM

No conserva necesariamente el registro anterior si se corta la alimentación a
mitad de escritura.

### 29.3 Sin wear levelling

Siempre se usan las mismas direcciones. Es razonable si se calibra pocas veces,
pero no para datos actualizados continuamente.

### 29.4 Formato dependiente de representación

Guardar una `struct` cruda liga el formato a tamaño, endianness y padding del
ABI. Una serialización explícita byte a byte sería más portable.

### 29.5 Masa patrón compilada

`CALIBRATION_MASS_GRAMS` está fijada a `1500.0F`. Cambiar la referencia exige
recompilar. El objetivo de esta etapa era evitar recompilar por el factor de
cada unidad, no implementar una HMI para introducir cualquier masa.

### 29.6 Señal mínima provisional

`5000` cuentas evita una calibración vacía, pero no comprueba linealidad,
estabilidad, ruido, masa correcta ni saturación.

### 29.7 Bloqueos restantes

- `scale_tare()`.
- Promediado de calibración.
- Espera inicial de tres segundos.
- Bucle de fallo fatal.

### 29.8 `app.cpp` vuelve a crecer

La arquitectura modular permitió añadir funciones, pero la coordinación alcanza
837 líneas. En hitos posteriores se abstraerán hardware, consola y
almacenamiento; `v0.3` todavía concentra mucha política y presentación textual.

---

## 30. Ideas incorrectas que debemos evitar

### 30.1 «EEPROM es una parte reservada de SRAM»

No. Son memorias físicas y espacios de acceso diferentes.

### 30.2 «Persistente significa que nunca se corrompe»

No. Significa que conserva datos sin alimentación. Desgaste, cortes y errores
siguen siendo posibles.

### 30.3 «El CRC corrige los datos»

En este firmware solo detecta inconsistencia. No reconstruye el factor original.

### 30.4 «La magic demuestra que el registro es válido»

Solo identifica probabilísticamente el tipo. También se validan versión, factor
y CRC.

### 30.5 «`clear()` borra toda la EEPROM»

Solo invalida cuatro bytes de `magic` y verifica el resultado.

### 30.6 «Tara y calibración producen el mismo dato»

La tara produce un offset de cero; la calibración produce una pendiente o factor
de conversión.

### 30.7 «Un factor negativo siempre está mal»

Puede reflejar la polaridad del cableado.

### 30.8 «`F()` ejecuta la impresión más rápido»

Su objetivo aquí es conservar SRAM leyendo el literal desde flash. El coste de
acceso puede ser diferente; rapidez no es la razón principal.

### 30.9 «No bloqueante significa que todo ocurre simultáneamente»

Existe un único flujo. Las tareas avanzan en pequeñas actualizaciones
cooperativas y algunas se pausan por política.

### 30.10 «La EEPROM conserva también la tara»

No en `v0.3`. Solo se almacena el factor.

### 30.11 «Un `static_assert` valida la EEPROM al arrancar»

No. Se evalúa al compilar; las comprobaciones de registro ocurren en ejecución.

### 30.12 «`EEPROM.put()` es atómico para una estructura»

No. Recorre varios bytes. Un corte puede interrumpir la operación.

### 30.13 «El archivo renombrado representa 287 líneas nuevas»

No. Es el mismo contenido bajo el nombre corregido.

### 30.14 «Guardar en cada loop mejora la seguridad»

Aumentaría el desgaste drásticamente sin aportar una calibración más válida.

---

## 31. Diagnóstico de fallos frecuentes

### 31.1 Siempre usa el factor predeterminado

Comprobar:

- Magic correcto.
- Versión `1`.
- CRC.
- Factor finito y no nulo.
- Que `calibration_storage_save()` devolvió `true`.
- Que la programación no está borrando EEPROM.

### 31.2 La masa aparece con signo contrario

Puede corregirse intercambiando las entradas de señal de la célula o aceptando
un factor negativo coherente. No se debe convertir ciegamente todo con
`fabsf()`, porque ocultaría la relación física.

### 31.3 La calibración dice señal demasiado pequeña

Comprobar:

- Masa realmente colocada.
- Cableado A+/A-.
- Puente excitado.
- Montaje transmite fuerza.
- Valor neto después de tara.
- Saturación o canal incorrecto.

### 31.4 Una pulsación larga se dispara varias veces

Revisar que `hold_event_reported` se ponga a `true` al generar el evento y se
rearme al soltar/nueva pulsación.

### 31.5 Los LED vuelven al nivel durante calibración

Revisar retornos tempranos de `app_update()` y que no se llame
`level_indicator_update()` mientras la calibración está activa.

### 31.6 El error no vuelve a la espera de masa

Comprobar `return_mode` entregado a:

```cpp
operation_indicator_show_error(
    OPERATION_INDICATOR_CALIBRATION_MASS
);
```

### 31.7 La compilación supera SRAM

Buscar literales ordinarios largos, buffers globales y nuevas variables
estáticas. El porcentaje de flash no revela por sí solo el uso de SRAM.

### 31.8 `undefined reference` a operation indicator

Comprobar que existe `operation_indicator.cpp`, no solo la cabecera, y que el
nombre corregido está dentro de `src/`.

---

## 32. Validación histórica y técnica

### 32.1 Historia

Comprobar:

```bash
git log --reverse --oneline \
  v0.2-structured-bogde..v0.3-persistent-calibration
```

Debe mostrar los nueve commits enumerados al inicio.

### 32.2 Árbol final

```bash
git ls-tree -r --name-only v0.3-persistent-calibration
```

Debe incluir los módulos nuevos:

```text
calibration_storage
indicator_leds
operation_indicator
```

### 32.3 Compilación

En el repositorio de producción:

```bash
git switch --detach v0.3-persistent-calibration
pio run
```

No edites trabajo importante sobre detached HEAD sin crear antes una rama.

### 32.4 Prueba de arranque sin registro

1. Ejecutar `x` para invalidar el registro.
2. Reiniciar.
3. Confirmar mensaje de ausencia de calibración válida.
4. Confirmar uso del factor predeterminado.

### 32.5 Prueba de persistencia

1. Completar calibración.
2. Anotar el factor.
3. Cortar alimentación.
4. Encender.
5. Confirmar carga desde EEPROM y mismo factor.

### 32.6 Prueba de errores

- Confirmar masa sin colocar carga suficiente.
- Desconectar DOUT y confirmar timeout/error.
- Cancelar desde Serial.
- Cancelar con TARE.
- Intentar `t`, `s` y `x` durante calibración.

### 32.7 Prueba visual

- Tres LED fijos durante tara.
- LOW lento esperando cero.
- MEDIUM lento esperando masa.
- Dos flashes conjuntos tras éxito.
- Tres flashes HIGH tras error.
- Recuperación posterior del nivel normal.

### 32.8 Memoria

Comprobar que la salida del build no supera `2048` bytes de SRAM estática. El
valor histórico validado fue `723` bytes tras usar `F()`.

### 32.9 Fuente anotada

Al retirar únicamente comentarios y espacio no significativo, el código de
`annotated-source/` debe conservar los tokens ejecutables del tag. La
configuración activa de `platformio.ini` debe ser la misma.

---

## 33. Práctica guiada con Git

### 33.1 Inspeccionar el primer cambio

```bash
git show 6a966f0
```

Localiza la transición de constante compilada a estado activo.

### 33.2 Comparar antes y después del almacenamiento

```bash
git diff 6a966f0 584c0d3 -- src/
```

Identifica qué responsabilidades pasan a `calibration_storage` y cuáles quedan
en `app`.

### 33.3 Observar el crecimiento de la máquina de estados

```bash
git diff 584c0d3 69b929b -- src/app.cpp
```

Busca enumeración, variable de estado, transiciones y comandos.

### 33.4 Seguir el renombrado

```bash
git show --summary 51f6f4b
git show --find-renames 51f6f4b
```

Compara cómo distintas opciones de Git presentan el mismo cambio.

### 33.5 Comparar tags completos

```bash
git diff --stat \
  v0.2-structured-bogde \
  v0.3-persistent-calibration
```

La etapa añade casi dos mil líneas netas. El número cuantifica tamaño, no
calidad; hay que relacionarlo con responsabilidades nuevas.

---

## 34. Criterio para terminar la lección

Podemos considerar terminada la Lección 04 cuando seamos capaces de:

### 34.1 Explicar la medida

Derivar:

```text
cuentas netas = bruto - offset
factor = cuentas netas / masa conocida
masa = cuentas netas / factor
```

### 34.2 Separar conceptos de memoria

Explicar qué se guarda en flash, SRAM y EEPROM, qué persiste y qué recurso es
limitado por escrituras.

### 34.3 Dibujar el registro

Nombrar `magic`, versión, factor y CRC, y justificar cada campo.

### 34.4 Seguir el CRC

Explicar por qué se copian los bits del `float`, qué orden de bytes se usa y qué
errores puede detectar.

### 34.5 Seguir la máquina de estados

Partir de `c` o del botón D8 y recorrer inicio, cero, masa, éxito, error y
cancelación.

### 34.6 Justificar el orden de guardado

Explicar por qué se recuerda el factor anterior, se aplica el nuevo, se intenta
guardar y se revierte si falla.

### 34.7 Explicar el indicador

Distinguir nivel, operación y salida física; describir el parpadeo no bloqueante
y `return_mode`.

### 34.8 Interpretar `F()`

Explicar por qué redujo SRAM de un estado inválido a `723` bytes y qué coste se
traslada a flash/código.

### 34.9 Reconocer limitaciones

Nombrar al menos:

- Un slot.
- Sin atomicidad ante pérdida de energía.
- Sin wear levelling.
- Formato dependiente del ABI.
- Tara no persistente.
- Masa patrón compilada.
- Operaciones HX711 bloqueantes.

### 34.10 Validarlo físicamente

Completar una calibración, reiniciar, comprobar recuperación, cancelar y forzar
al menos un error recuperable.

---

## 35. Fuentes primarias y referencias

### Historial del proyecto

- [Commit `6a966f0`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/6a966f09968ee0766b5fbe39f280d5b54d1500fe)
- [Commit `584c0d3`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/584c0d316fc44ce0790330b9e87869a21f34ff4c)
- [Commit `69b929b`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/69b929b3c333d4b39165209a6cf2003f4854d7de)
- [Commit `4e4ca00`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/4e4ca00c861b29e89fc9653066cfe850fb793c04)
- [Commit `2f34cd2`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/2f34cd2f038fb936999160b8e0077e108d9c4682)
- [Commit `933f002`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/933f0023b38fdd576dfb05523167b82ea542055f)
- [Commit `2fbe1a4`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/2fbe1a417b30d7cd7e87168f799fff9045563120)
- [Commit `51f6f4b`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/51f6f4b271709a6493ee4ebf5dbecea8c8d68c1e)
- [Commit `7efcc39`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/7efcc392636e7167481e037a486102bb8ea67aa3)
- [Tag `v0.3-persistent-calibration`](https://github.com/CycloniteRDX/load-cell-level-indicator/tree/v0.3-persistent-calibration)

### Hardware y bibliotecas

- [Datasheet del ATmega328P](https://ww1.microchip.com/downloads/en/DeviceDoc/ATmega48A-PA-88A-PA-168A-PA-328-P-DS-DS40002061B.pdf)
- [Guía oficial Arduino sobre EEPROM](https://docs.arduino.cc/learn/programming/eeprom-guide/)
- [Fuente oficial `EEPROM.h` de ArduinoCore-avr](https://github.com/arduino/ArduinoCore-avr/blob/master/libraries/EEPROM/src/EEPROM.h)
- [Documentación Arduino de `PROGMEM` y `F()`](https://docs.arduino.cc/language-reference/en/variables/utilities/PROGMEM/)
- [Biblioteca Bogde/HX711](https://github.com/bogde/HX711)

Las fuentes externas actuales ayudan a comprender la API. Para una afirmación
histórica sobre el firmware, la autoridad sigue siendo el commit o tag exacto.

---

## 36. Resumen

La evolución completa fue:

```text
factor fijo
→ factor activo modificable y validado
→ registro EEPROM con magic, versión y CRC
→ carga con fallback
→ máquina de estados por Serial
→ inicio y confirmación por pulsador
→ salida LED compartida
→ patrones de operación no bloqueantes
→ feedback de resultado y cancelación física
→ literales en flash para recuperar SRAM
→ corrección de nombre y documentación del hito
```

Los conceptos fundamentales son:

```text
tara
→ define el cero mediante un offset

calibración
→ define la pendiente cuentas/unidad

persistencia
→ conserva configuración sin alimentación

registro validado
→ identidad + versión + dato + checksum

máquina de estados
→ conserva contexto entre eventos separados en el tiempo

parpadeo cooperativo
→ guarda fase y tiempo; update() avanza el patrón

F()
→ mantiene literales en flash y reduce SRAM estática
```

`v0.3` convierte una báscula configurada desde el código en un dispositivo que
puede calibrarse sobre el montaje real y recordar el resultado.

La Lección 05 estudiará:

```text
v0.4-very-low-warning
```

y responderá:

```text
¿cómo añadir un estado crítico con histéresis y un parpadeo continuo
sin bloquear la medición, los botones ni la calibración?
```

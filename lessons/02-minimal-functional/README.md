# Lección 02 — Camino hasta el primer producto funcional

## Referencia histórica

Esta lección reconstruye el recorrido comprendido entre:

```text
24c0544 — Add bogde HX711 dependency
```

y:

```text
ea5ddd6 — Add three-level LED indicator with hysteresis
```

El último commit está señalado en el repositorio de producción mediante el tag:

```text
v0.1-minimal-functional
```

La lección anterior estudió el commit inicial:

```text
e509f93 — Create initial PlatformIO project for Arduino Nano
```

En aquel estado solo habíamos demostrado que:

- PlatformIO podía compilar y cargar el proyecto.
- El core Arduino se ejecutaba.
- La comunicación serie funcionaba.
- El LED integrado podía controlarse.

Ahora convertiremos esa prueba de entorno en el primer producto completo:

```text
célula de carga
→ HX711
→ lectura bruta
→ tara
→ calibración
→ masa en gramos
→ clasificación de nivel
→ LED
```

## Archivos de la lección

- Este `README.md` contiene la explicación principal y las siete fichas de
  commit.
- [`annotated-source/main.cpp`](annotated-source/main.cpp) contiene el
  `src/main.cpp` final de `v0.1` con comentarios didácticos adicionales.
- [`annotated-source/platformio.ini`](annotated-source/platformio.ini) explica
  la dependencia utilizada.
- [`exercises.md`](exercises.md) contiene ejercicios teóricos, de código y de
  hardware.
- [`solutions.md`](solutions.md) contiene soluciones razonadas.

Conviene intentar los ejercicios antes de abrir las soluciones.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos ser capaces de:

- Explicar por qué una célula de carga y un HX711 no entregan directamente
  gramos.
- Distinguir lectura bruta, offset de tara, cuentas netas y masa calibrada.
- Reconstruir la fórmula utilizada por la biblioteca de Bogde.
- Comprender qué es una dependencia de software y cómo la declara PlatformIO.
- Diferenciar una clase, un objeto y un método en C++.
- Seguir las llamadas principales desde nuestro código hasta la biblioteca
  `HX711`.
- Explicar qué representan `DOUT` y `PD_SCK`.
- Comprender cuándo el HX711 indica que existe una conversión disponible.
- Diferenciar una operación bloqueante de una comprobación no bloqueante.
- Entender por qué se promedian varias conversiones.
- Calcular un factor de calibración en cuentas por gramo.
- Explicar cómo la tara modifica el origen de la medida sin modificar la
  sensibilidad.
- Comprender `static`, `const`, `uint8_t`, `long`, `float`, `bool` y
  `unsigned long` en el contexto real del proyecto.
- Leer comandos de un carácter mediante la interfaz serie.
- Configurar un pulsador como entrada activa en bajo con `INPUT_PULLUP`.
- Explicar por qué un pulsador mecánico rebota.
- Seguir un algoritmo de antirrebote basado en tiempo.
- Detectar una pulsación una sola vez, en vez de repetir la acción mientras el
  botón permanece presionado.
- Utilizar `millis()` sin bloquear el bucle principal.
- Comprender por qué la resta de tiempos sin signo tolera el desbordamiento de
  `millis()`.
- Explicar qué es una enumeración y por qué representa mejor un conjunto de
  estados que varios booleanos.
- Clasificar una masa mediante umbrales.
- Explicar la histéresis y calcular las bandas de cambio reales.
- Seguir una máquina de estados pequeña.
- Reconocer las ventajas y las limitaciones del primer firmware monolítico.
- Justificar por qué el siguiente hito separará responsabilidades sin cambiar
  el comportamiento del producto.

No es necesario memorizar las 259 líneas finales. El objetivo es poder seguir
el recorrido de los datos y explicar qué problema resolvió cada commit.

---

## 2. Cómo estudiar una lección con varios commits

Esta lección no estudia una fotografía aislada. Estudia una secuencia.

Cada ficha seguirá la misma estructura:

1. Estado anterior.
2. Problema que queremos resolver.
3. Cambio realizado.
4. Código esencial.
5. Conceptos de lenguaje.
6. Recorrido por la biblioteca o el hardware.
7. Comportamiento esperado.
8. Limitaciones que permanecen.
9. Criterio de comprensión.

La pregunta más útil no es:

```text
¿qué hace toda la versión final?
```

Es:

```text
¿qué nueva capacidad aparece en este commit
y por qué todavía no añadimos la siguiente?
```

### 2.1 Secuencia completa

| Orden | Commit | Capacidad nueva | Pregunta principal |
| ---: | --- | --- | --- |
| 1 | `24c0544` | Dependencia Bogde | ¿Cómo obtiene el proyecto código externo? |
| 2 | `9a88a45` | Lectura bruta | ¿Responden el HX711 y la célula? |
| 3 | `32e2abd` | Tara | ¿Cómo eliminamos el cero mecánico? |
| 4 | `09df97f` | Calibración | ¿Cómo convertimos cuentas en gramos? |
| 5 | `3a9749a` | Medición normal | ¿Cómo usamos el factor obtenido? |
| 6 | `25855fb` | Pulsador físico | ¿Cómo hacemos tara con una entrada real? |
| 7 | `ea5ddd6` | Nivel e histéresis | ¿Cómo estabilizamos la decisión? |

### 2.2 Qué permanece constante

Durante toda la lección se mantiene:

- Arduino Nano con ATmega328P.
- Framework Arduino.
- PlatformIO.
- Biblioteca `bogde/HX711`.
- Canal A del HX711 con ganancia 128 por defecto.
- `DOUT` conectado a D2.
- `PD_SCK` conectado a D3.
- Monitor serie a 115200 bit/s.

Cambiar una sola responsabilidad cada vez permite localizar mejor los errores.

---

## 3. Hardware utilizado

### 3.1 Componentes

Para reproducir todo el recorrido se necesita:

- Arduino Nano compatible con ATmega328P.
- Módulo HX711.
- Célula de carga compatible con el módulo.
- Pulsador normalmente abierto.
- Tres LED externos.
- Tres resistencias limitadoras para los LED.
- Protoboard y cables.
- Una masa conocida para calibrar.
- Una estructura mecánica que transmita correctamente la carga.

### 3.2 Conexiones digitales del firmware

| Función | Pin Arduino | Dirección desde el ATmega |
| --- | ---: | --- |
| HX711 `DOUT` | D2 | Entrada |
| HX711 `PD_SCK` o `SCK` | D3 | Salida |
| Pulsador de tara | D4 | Entrada con pull-up |
| LED de nivel bajo | D5 | Salida |
| LED de nivel medio | D6 | Salida |
| LED de nivel alto | D7 | Salida |

El código solo fija estas señales digitales. También debemos conectar:

- Alimentación del módulo.
- Masa común entre Nano y HX711.
- Los cuatro conductores del puente de la célula al módulo.
- El pulsador entre D4 y GND.
- Cada LED con su resistencia limitadora.

### 3.3 Por qué hace falta una masa común

Un nivel lógico no es un voltaje absoluto aislado. Se interpreta respecto a una
referencia.

Si el Nano produce aproximadamente 5 V en D3, el HX711 interpreta ese nivel
respecto a su propia masa. Por eso las masas deben compartir referencia:

```text
GND Nano ───────── GND HX711
```

Sin esa unión, `HIGH` y `LOW` pueden no tener un significado eléctrico fiable.

### 3.4 El nombre `SCK` puede resultar confuso

El pin del HX711 se llama:

```text
PD_SCK
```

Cumple dos funciones:

- Generar los pulsos con los que se extraen los bits.
- Solicitar apagado si permanece alto durante más de 60 µs.

No es el bus SPI hardware del ATmega328P. En este proyecto D3 se conmuta como
GPIO mediante la biblioteca.

### 3.5 Conexión del pulsador

El firmware utiliza:

```cpp
pinMode(TARE_BUTTON_PIN, INPUT_PULLUP);
```

Por tanto:

```text
D4 ─── pulsador ─── GND
```

El estado lógico queda invertido respecto a la intuición cotidiana:

| Estado físico | Lectura |
| --- | --- |
| Liberado | `HIGH` |
| Presionado | `LOW` |

No debemos conectar el pulsador entre D4 y 5 V con esta lógica.

### 3.6 Conexión de los LED

Una conexión sencilla es:

```text
pin D5, D6 o D7
→ resistencia
→ ánodo del LED
→ cátodo
→ GND
```

Con esta orientación:

- `HIGH` enciende el LED.
- `LOW` lo apaga.

La resistencia limita la corriente. No debe eliminarse aunque el programa
encienda los LED de uno en uno.

### 3.7 La mecánica forma parte del sistema de medida

El firmware puede ser correcto y la medida resultar mala si:

- La carga no se transmite en la dirección adecuada.
- Una parte móvil roza con una estructura fija.
- El cable tira de la plataforma.
- La célula está mal fijada.
- La masa no se aplica donde se esperaba.
- El recipiente cambia de posición.
- El montaje se deforma con el tiempo.

La calibración es válida para el conjunto:

```text
célula
+ fijación
+ geometría
+ alimentación
+ electrónica
+ software
```

No es una propiedad universal del chip HX711.

---

## 4. Modelo matemático de la medida

Antes de leer código necesitamos separar cuatro cantidades.

### 4.1 Lectura bruta

La lectura bruta es el código digital producido por el HX711:

```text
R
```

El código es firmado y depende de:

- Señal diferencial del puente.
- Ganancia seleccionada.
- Alimentación y referencia.
- Ruido.
- Offset eléctrico.
- Carga mecánica.

No está expresado en gramos.

### 4.2 Offset de tara

La tara mide el valor considerado como cero:

```text
O
```

En este proyecto se obtiene promediando varias lecturas con la plataforma vacía
o con el recipiente vacío colocado.

### 4.3 Cuentas netas

La lectura neta elimina el origen:

$$N = R - O$$

donde:

- $R$ es la lectura bruta media.
- $O$ es el offset de tara.
- $N$ son las cuentas netas.

### 4.4 Factor de calibración

Con una masa conocida $M_\text{known}$:

$$K = \frac{N_\text{known}}{M_\text{known}}$$

En esta versión:

```text
masa conocida = 1500 g
cuentas netas = 68384
```

Por tanto:

$$K = \frac{68384}{1500}
   = 45.589333\ldots\ \text{cuentas/g}$$

El firmware guardó:

```cpp
45.589332F
```

La pequeña diferencia corresponde al redondeo de un `float`.

### 4.5 Conversión a gramos

La masa estimada es:

$$M = \frac{R - O}{K}$$

La biblioteca implementa conceptualmente:

```cpp
get_units(times)
    = get_value(times) / SCALE

get_value(times)
    = read_average(times) - OFFSET
```

En nuestro convenio:

```text
OFFSET = offset de tara
SCALE  = cuentas por gramo
```

### 4.6 El signo del factor

Si al añadir carga las cuentas disminuyen, $N$ será negativo y el factor
también puede ser negativo.

Eso no significa necesariamente que la célula esté averiada. Puede deberse a la
orientación de los conductores de señal o al sentido de deformación.

Dos soluciones coherentes son:

- Mantener el cableado y utilizar un factor negativo.
- Intercambiar las dos señales diferenciales y recalibrar.

No debemos forzar el valor absoluto sin entender el signo, porque ocultaríamos
la relación física.

### 4.7 Tara y calibración no son lo mismo

La tara cambia el origen:

```text
qué lectura llamamos cero
```

La calibración cambia la pendiente:

```text
cuántas cuentas representan un gramo
```

Una tara frecuente no reemplaza la calibración. Una calibración correcta no
elimina la necesidad de tara.

---

## 5. Capa externa: la biblioteca de Bogde

Hasta `v0.4`, el proyecto no genera directamente los 24 pulsos del protocolo.
Utiliza una biblioteca.

### 5.1 Qué es una dependencia

Una dependencia es código mantenido fuera de nuestro proyecto que necesitamos
para construirlo.

Aquí la relación es:

```text
nuestro main.cpp
→ API pública HX711
→ implementación de Bogde
→ funciones Arduino
→ GPIO del ATmega328P
→ pines DOUT y PD_SCK
```

### 5.2 Qué nos proporciona

Las llamadas utilizadas durante esta lección son:

| Método | Propósito |
| --- | --- |
| `begin()` | Guardar pines, configurarlos y seleccionar ganancia |
| `is_ready()` | Consultar si `DOUT` está bajo |
| `wait_ready_timeout()` | Esperar disponibilidad con límite temporal |
| `read()` | Leer una conversión firmada de 24 bits |
| `read_average()` | Promediar varias conversiones |
| `tare()` | Guardar un promedio como offset |
| `get_offset()` | Consultar el offset |
| `set_scale()` | Guardar el factor de conversión |
| `get_value()` | Obtener cuentas netas |
| `get_units()` | Obtener unidades calibradas |

### 5.3 El repositorio no fija una versión exacta

El commit declara:

```ini
lib_deps =
    bogde/HX711
```

No añade `@` seguido de una versión.

Por tanto, el historial permite saber:

- Qué paquete se solicitó.
- Qué API esperaba nuestro código.

Pero no permite demostrar por sí solo:

- Qué versión exacta descargó PlatformIO aquel día.
- Que otra instalación futura descargará exactamente los mismos bytes.

Esta lección sigue la API utilizada por los commits y el recorrido público de
la biblioteca compatible con ella. Cuando afirmemos algo sobre el interior de
la biblioteca, distinguiremos:

```text
comportamiento exigido por nuestro código
```

de:

```text
detalle observado en una implementación concreta
```

Para reproducibilidad estricta habría sido mejor fijar una versión compatible.

### 5.4 Clase, objeto y método

La cabecera declara una clase llamada `HX711`.

Podemos pensar en una clase como una definición que agrupa:

- Estado privado.
- Operaciones públicas.
- Reglas sobre cómo se usa ese estado.

Nuestro código crea un objeto:

```cpp
HX711 scale;
```

`scale` contiene, conceptualmente:

- Pin `DOUT`.
- Pin `PD_SCK`.
- Ganancia.
- Offset.
- Factor de escala.

Después llamamos a métodos mediante el operador punto:

```cpp
scale.begin(...);
scale.tare(...);
scale.get_units(...);
```

El punto significa:

```text
ejecuta esta operación sobre este objeto
```

### 5.5 La abstracción que ganamos

En `v0.1` podemos pedir:

```cpp
scale.get_units(1);
```

sin escribir todavía:

- El bucle de 24 pulsos.
- La extensión de signo de 24 a 32 bits.
- La protección frente a interrupciones durante la lectura.
- La selección de canal y ganancia.
- El promedio.
- El almacenamiento de offset y escala.

Eso acelera el primer prototipo.

### 5.6 El coste de la abstracción

Nuestro firmware queda acoplado a:

- La clase `HX711`.
- Sus tipos.
- Sus métodos.
- Su comportamiento bloqueante.
- Arduino GPIO y tiempo utilizados internamente.

Más adelante sustituiremos esta dependencia por un driver propio y después por
una HAL. En esta etapa ese coste es aceptable porque la prioridad es validar el
producto.

---

## 6. Ficha 1 — Declarar la dependencia

### 6.1 Commit

```text
24c0544467f8cb7506a895eb77417287a1170d1a
Add bogde HX711 dependency
```

### 6.2 Estado anterior

`platformio.ini` describía:

- Plataforma AVR.
- Arduino Nano con bootloader nuevo.
- Framework Arduino.
- Monitor serie a 115200 bit/s.

No existía ninguna biblioteca externa del proyecto.

### 6.3 Cambio exacto

Se añadió:

```ini
lib_deps =
    bogde/HX711
```

El `main.cpp` todavía no cambió. El LED continúa parpadeando.

### 6.4 Sintaxis

`lib_deps` es una opción de PlatformIO.

El signo `=` asigna un valor a la opción:

```ini
lib_deps =
```

La línea indentada pertenece a la lista:

```ini
    bogde/HX711
```

El identificador se interpreta como:

```text
propietario/paquete
```

### 6.5 Qué ocurre al construir

De forma simplificada:

```text
PlatformIO lee platformio.ini
→ resuelve bogde/HX711
→ descarga o reutiliza el paquete
→ lo instala en el almacenamiento de dependencias
→ analiza los #include del proyecto
→ compila la biblioteca necesaria
→ enlaza su código con el firmware
```

La dependencia no se copia dentro del historial Git del proyecto.

Normalmente aparece bajo:

```text
.pio/libdeps/<entorno>/
```

`.pio/` es un directorio generado y está ignorado por Git.

### 6.6 Declarar no significa utilizar

En este commit no existe `#include <HX711.h>`.

Por tanto, añadir `lib_deps` hace disponible el paquete, pero no obliga a
nuestro programa a crear un objeto ni a ejecutar la biblioteca.

### 6.7 Dependencia declarada frente a cabecera incluida

Son responsabilidades diferentes:

```text
platformio.ini:
de dónde obtener el paquete

main.cpp:
qué interfaz necesita esta unidad de traducción
```

### 6.8 Riesgo de no fijar versión

La especificación solicita una versión que PlatformIO considere apropiada en el
momento de resolverla.

Esto facilita empezar, pero reduce reproducibilidad.

Una especificación versionada tendría una forma semejante a:

```ini
lib_deps =
    bogde/HX711 @ <restricción>
```

No debemos inventar una versión y atribuírsela al commit histórico. El commit
real no la fijó.

### 6.9 Qué debemos poder explicar

- Qué problema resuelve `lib_deps`.
- Por qué aún no cambia el comportamiento del LED.
- Diferencia entre instalar una dependencia e incluir una cabecera.
- Por qué el commit no prueba qué versión exacta se utilizó.

---

## 7. Ficha 2 — Obtener lecturas brutas

### 7.1 Commit

```text
9a88a45a1de267464cf3dd55d5c50af0bc745c49
Read raw values from HX711 using Bogde Library
```

### 7.2 Problema

Antes de calibrar necesitamos responder una pregunta más básica:

```text
¿podemos comunicarnos con el HX711
y cambia su salida cuando aplicamos carga?
```

### 7.3 Cambios esenciales

Se incluye la cabecera `#include "HX711.h"`.

Se definen los pines:

```cpp
const int LOADCELL_DOUT_PIN = 2;
const int LOADCELL_SCK_PIN = 3;
```

Se crea un objeto:

```cpp
HX711 scale;
```

Se inicializa:

```cpp
scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
```

Y se consulta:

```cpp
if (scale.is_ready()) {
  long reading = scale.read();
  Serial.println(reading);
}
```

### 7.4 `#include "HX711.h"`

El preprocesador necesita conocer la declaración de la clase antes de aceptar:

```cpp
HX711 scale;
```

La cabecera declara la interfaz pública. La implementación está en otro archivo
de la biblioteca y se enlaza después.

En C++ suelen utilizarse comillas para cabeceras del proyecto y ángulos para
cabeceras externas, pero la diferencia práctica depende de las rutas de
búsqueda. En el siguiente commit se cambia a `#include <HX711.h>`.

Ambas formas fueron capaces de localizar la dependencia en este entorno.

### 7.5 Variables de pin

```cpp
const int LOADCELL_DOUT_PIN = 2;
```

Se lee como:

- `int`: tipo entero.
- `const`: el programa no puede reasignar el valor después de inicializarlo.
- `LOADCELL_DOUT_PIN`: nombre.
- `= 2`: inicializador.

El número 2 es el número de pin Arduino, no el número de pata física del
encapsulado ATmega328P.

### 7.6 Construcción del objeto global

```cpp
HX711 scale;
```

Es una definición de objeto con duración estática:

- Existe durante toda la ejecución.
- Su almacenamiento se reserva antes de `setup()`.
- Su constructor se ejecuta antes de entrar en la lógica Arduino.

El constructor de esta biblioteca no conoce todavía los pines. Por eso
`begin()` los recibe más tarde.

### 7.7 `begin()`

La llamada:

```cpp
scale.begin(2, 3);
```

provoca conceptualmente:

```text
guardar DOUT = 2
guardar PD_SCK = 3
configurar PD_SCK como salida
configurar DOUT como entrada
seleccionar canal A y ganancia 128 por defecto
```

El tercer parámetro tiene un valor predeterminado. Aunque no lo escribimos, la
declaración permite:

```cpp
begin(dout, pd_sck, 128)
```

### 7.8 `is_ready()`

El datasheet establece:

- `DOUT = HIGH`: la conversión aún no está disponible.
- `DOUT = LOW`: los datos están listos.

La biblioteca consulta ese pin y devuelve un `bool`.

```cpp
if (scale.is_ready())
```

equivale conceptualmente a:

```text
si la condición es verdadera, entra en el bloque
```

### 7.9 `read()`

`read()` devuelve un `long`.

En AVR:

```text
long = entero firmado de 32 bits
```

El HX711 entrega 24 bits firmados. La biblioteca:

1. Espera que el dato esté disponible.
2. Genera 24 pulsos.
3. Recoge tres grupos de ocho bits.
4. Genera pulsos adicionales para seleccionar la siguiente ganancia.
5. Extiende el signo a 32 bits.
6. Devuelve el resultado.

### 7.10 Una sutileza bloqueante

El programa comprueba primero:

```cpp
scale.is_ready()
```

Después llama:

```cpp
scale.read()
```

`read()` contiene su propia espera bloqueante. Normalmente el dato continúa
listo y la espera termina inmediatamente. Aun así, la API de `read()` sigue
siendo bloqueante por diseño.

### 7.11 Qué se observa

Cada segundo aparece:

```text
HX711 reading: <número>
```

o:

```text
HX711 not found.
```

La primera validación no busca precisión. Busca:

- Respuesta.
- Signo coherente.
- Cambio al cargar.
- Repetibilidad aproximada.

### 7.12 Por qué no son gramos

Todavía no existe:

- Tara.
- Masa conocida.
- Factor de calibración.

La misma carga podría producir números diferentes en otro montaje.

### 7.13 Limitaciones

- Solo se toma una lectura.
- No existe timeout dentro de `read()`.
- No existe promedio.
- No existe tara.
- No existe diagnóstico eléctrico detallado.
- El texto “not found” significa realmente que `DOUT` no estaba bajo en ese
  instante; no identifica por sí solo la causa.

### 7.14 Qué debemos poder explicar

- Qué estado guarda `scale`.
- Por qué `begin()` y el constructor son operaciones distintas.
- Qué significa el operador `.`.
- Por qué `DOUT` bajo indica disponibilidad.
- Por qué una lectura bruta no es una masa.

---

## 8. Ficha 3 — Tara y cuentas netas

### 8.1 Commit

```text
32e2abda697b4e2b32ffdf95f84703e668ff58d9
Add HX711 tare experiment and net readings
```

### 8.2 Problema

Una plataforma vacía no produce necesariamente cero.

El valor bruto incluye:

- Peso propio.
- Recipiente vacío.
- Precarga mecánica.
- Offset de la célula.
- Offset del HX711.

Necesitamos decidir qué estado representa el cero operativo.

### 8.3 Constantes mejor tipadas

Los pines pasan a:

```cpp
static const uint8_t LOADCELL_DOUT_PIN = 2;
```

#### `uint8_t`

Es un entero sin signo de exactamente ocho bits cuando el tipo está disponible.

Puede representar:

```text
0 a 255
```

Es suficiente para un número de pin Arduino.

#### `static` en ámbito de archivo

Aquí `static` da linkage interno:

```text
el nombre solo es visible dentro de esta unidad de traducción
```

No significa que la constante cambie con el tiempo.

#### `const`

Impide modificarla mediante ese nombre después de inicializarla.

Las tres palabras responden preguntas diferentes:

| Elemento | Pregunta |
| --- | --- |
| `uint8_t` | ¿Qué representación tiene el valor? |
| `const` | ¿Puede reasignarse? |
| `static` | ¿Qué alcance de enlace tiene el nombre? |

### 8.4 Número de muestras

```cpp
static const uint8_t TARE_SAMPLES = 20;
static const uint8_t READING_SAMPLES = 10;
```

Promediar reduce parte del ruido aleatorio:

$$\bar{R} = \frac{R_1 + R_2 + \cdots + R_n}{n}$$

No corrige:

- Error sistemático.
- Roce.
- Mala calibración.
- Deriva lenta.
- Saturación.

Además aumenta el tiempo necesario para producir el resultado.

### 8.5 Función `perform_tare()`

```cpp
static void perform_tare(void)
```

Se descompone así:

- `static`: la función solo se enlaza dentro de este archivo.
- `void` antes del nombre: no devuelve valor.
- `perform_tare`: nombre.
- `(void)`: no recibe argumentos.

Dentro se llama:

```cpp
scale.tare(TARE_SAMPLES);
```

La biblioteca realiza conceptualmente:

```text
OFFSET = read_average(TARE_SAMPLES)
```

### 8.6 Factor igual a uno

```cpp
scale.set_scale(1.0F);
```

Todavía no queremos gramos.

Como:

$$\frac{N}{1} = N$$

las funciones calibradas pueden utilizarse sin cambiar numéricamente las cuentas
netas.

El sufijo `F` indica un literal `float`.

En el ATmega328P con AVR-GCC:

```text
float  = 32 bits
double = 32 bits
```

Esto difiere de muchas plataformas de escritorio, donde `double` suele ocupar
64 bits.

### 8.7 Espera inicial

```cpp
delay(3000);
```

La espera da tiempo a retirar carga antes de la tara automática.

Es una solución simple, pero insegura como política de producto:

- El programa no sabe si la báscula está realmente descargada.
- El usuario puede no leer el mensaje.
- Una pérdida de alimentación puede ocurrir con contenido presente.

Esta limitación sobrevivirá hasta una etapa mucho más tardía.

### 8.8 Timeout de arranque

```cpp
if (!scale.wait_ready_timeout(2000))
```

El operador `!` niega el resultado:

```text
si NO se vuelve disponible en dos segundos
```

El fallo entra en:

```cpp
while (true)
{
    delay(1000);
}
```

Es un bucle infinito deliberado. El firmware deja de continuar porque cualquier
medida posterior sería inválida.

No existe recuperación automática si el HX711 se conecta después.

### 8.9 Comando serie

```cpp
if (Serial.available() > 0)
{
    const char command = Serial.read();
}
```

`Serial.available()` indica cuántos bytes recibidos esperan en el buffer.

`Serial.read()` extrae uno.

`char` almacena el código del carácter:

```text
't'
```

Las comillas simples representan un carácter. Las dobles representan una cadena:

```cpp
't'
"t"
```

No son el mismo tipo de objeto.

### 8.10 Condición con OR lógico

```cpp
if ((command == 't') || (command == 'T'))
```

- `==` compara.
- `||` significa OR lógico.
- Los paréntesis agrupan las comparaciones.

Se aceptan minúscula y mayúscula.

### 8.11 Cálculo explícito

El commit muestra las etapas:

```cpp
const long raw_average =
    scale.read_average(READING_SAMPLES);

const long tare_offset =
    scale.get_offset();

const long net_counts =
    raw_average - tare_offset;
```

Es didácticamente valioso porque permite observar:

```text
Raw | Offset | Net
```

### 8.12 `return` dentro de `loop()`

Si el HX711 no está listo:

```cpp
return;
```

Esto no termina el firmware.

La función `loop()` devuelve el control al `main()` del core Arduino, que vuelve
a llamarla.

### 8.13 Resultado esperado

Sin carga después de una tara estable:

```text
Net ≈ 0
```

Con carga:

```text
Net ≠ 0
```

La lectura no será exactamente cero por:

- Ruido.
- Resolución efectiva.
- Vibración.
- Deriva.
- Promedio finito.

### 8.14 Limitaciones

- La tara bloquea mientras obtiene 20 muestras.
- La impresión y el `delay(500)` bloquean el ritmo.
- Los finales de línea del monitor pueden dejar `\r` y `\n` pendientes.
- No hay calibración.
- No hay pulsador físico.

### 8.15 Qué debemos poder explicar

- Fórmula de cuentas netas.
- Diferencia entre promedio y calibración.
- Significado conjunto de `static const uint8_t`.
- Por qué `return` no detiene para siempre el programa.
- Por qué la tara automática de arranque puede ser peligrosa.

---

## 9. Ficha 4 — Calibración interactiva

### 9.1 Commit

```text
09df97fb858582f3bc42f28cc428fa2496c79b5e
Add interactive HX711 calibration experiment
```

### 9.2 Problema

Ya podemos producir cuentas netas, pero no sabemos cuántas corresponden a un
gramo.

Necesitamos medir una referencia conocida.

### 9.3 Masa conocida

```cpp
static const float KNOWN_MASS_GRAMS = 1500.0F;
```

La unidad forma parte del nombre.

Esto evita confundir:

- Gramos.
- Kilogramos.
- Cuentas.

### 9.4 Sincronización con el usuario

La calibración requiere dos situaciones físicas:

1. Plataforma o recipiente vacío para la tara.
2. Masa conocida colocada para calcular la pendiente.

El programa no puede detectar por sí solo cuándo el usuario ha terminado cada
acción. Utiliza la recepción de cualquier carácter como evento.

### 9.5 Vaciar el buffer

```cpp
static void clear_serial_input(void)
{
    while (Serial.available() > 0)
    {
        Serial.read();
    }
}
```

El valor leído se descarta porque no se asigna a ninguna variable.

La función elimina:

- El carácter principal.
- Retorno de carro.
- Salto de línea.
- Cualquier otro byte pendiente.

### 9.6 Esperar un carácter

```cpp
while (Serial.available() == 0)
{
    delay(10);
}
```

Es una espera bloqueante.

Durante ella:

- No se mide peso.
- No se actualizan LED.
- No se procesa otra tarea de aplicación.

En este experimento aislado es aceptable: el propósito completo del programa es
guiar la calibración.

### 9.7 Por qué se limpia antes y después

Antes:

```text
evita que un byte antiguo confirme accidentalmente el siguiente paso
```

Después:

```text
evita que \r o \n confirmen accidentalmente el paso posterior
```

### 9.8 Cuentas netas mediante la biblioteca

```cpp
const float net_counts =
    scale.get_value(CALIBRATION_SAMPLES);
```

La cadena de llamadas conceptual es:

```text
get_value(20)
→ read_average(20)
→ veinte llamadas a read()
→ promedio - OFFSET
```

Aunque la biblioteca declara `get_value()` con retorno `double`, el programa lo
guarda en `float`. En AVR ambos tienen la misma precisión en esta toolchain.

### 9.9 División

```cpp
const float calibration_factor =
    net_counts / KNOWN_MASS_GRAMS;
```

Las unidades ayudan a comprobar la fórmula:

$$
\frac{\text{cuentas}}{\text{g}}
= \text{cuentas/g}
$$

Si hubiésemos invertido la división:

$$
\frac{\text{g}}{\text{cuentas}}
$$

el valor requeriría una multiplicación posterior. Ambos convenios pueden ser
válidos, pero deben coincidir con la implementación.

Bogde utiliza:

```text
unidades = cuentas netas / SCALE
```

Por eso guardamos cuentas por unidad.

### 9.10 Aplicar el factor

```cpp
scale.set_scale(calibration_factor);
```

A partir de ese momento:

```cpp
scale.get_units(WEIGHT_SAMPLES);
```

devuelve gramos porque el factor se expresó en cuentas por gramo.

La biblioteca no conoce la palabra “gramos”. Solo divide por el número recibido.
La unidad nace de nuestra elección.

### 9.11 Salida con precisión

```cpp
Serial.print(calibration_factor, 6);
```

El segundo argumento solicita seis decimales al convertir el número a texto.

No aumenta la precisión almacenada. Solo modifica la presentación.

### 9.12 La calibración no persiste

El factor vive en la SRAM del objeto.

Al reiniciar:

- Se pierde.
- Debe repetirse la calibración.
- No se escribe EEPROM.

El siguiente commit copiará manualmente el resultado al código fuente.

### 9.13 Validación física

Después de calibrar:

1. Mantener la masa conocida y comprobar aproximadamente 1500 g.
2. Retirarla y comprobar aproximadamente 0 g.
3. Aplicar otra masa conocida.
4. Observar repetibilidad.
5. Repetir desde cero si cambia el montaje.

Calibrar con un solo punto no demuestra linealidad en todo el rango.

### 9.14 Qué debemos poder explicar

- Por qué hacen falta dos estados físicos.
- Por qué `wait_for_serial_input()` bloquea deliberadamente.
- Cómo se calcula el factor.
- Por qué la biblioteca no sabe qué unidad elegimos.
- Diferencia entre decimales impresos y precisión real.

---

## 10. Ficha 5 — Modo normal de medida

### 10.1 Commit

```text
3a9749af52b55e6178730c7cee78f9ae3dc49d53
Add normal weight measurement mode
```

### 10.2 Problema

El experimento anterior estaba diseñado para descubrir el factor. El producto
necesita utilizarlo repetidamente sin recalibrarse en cada arranque.

### 10.3 Factor provisional

```cpp
static const float CALIBRATION_FACTOR = 45.589332F;
```

El comentario conserva:

```text
masa conocida: 1500 g
cuentas netas: 68384
```

Esto hace trazable el origen del número.

### 10.4 Constante de compilación, no configuración persistente

El factor se incorpora al firmware.

Para cambiarlo necesitamos:

1. Editar el código.
2. Recompilar.
3. Volver a cargar.

Todavía no es posible calibrar el dispositivo instalado y guardar el resultado
en EEPROM.

### 10.5 Separar pequeñas responsabilidades

Aunque todo continúa en `main.cpp`, aparecen funciones:

```cpp
clear_serial_input()
perform_tare()
process_serial_commands()
```

Esto mejora la lectura local, pero no crea todavía módulos independientes.

### 10.6 Retorno temprano

```cpp
if (Serial.available() == 0)
{
    return;
}
```

El retorno temprano evita envolver el resto de la función en otro nivel de
`if`.

Se lee:

```text
si no hay nada que hacer, termina esta tarea
```

### 10.7 `switch`

```cpp
switch (command)
{
    case 't':
    case 'T':
        perform_tare();
        break;

    default:
        ...
        break;
}
```

Dos etiquetas conducen al mismo bloque:

```cpp
case 't':
case 'T':
```

`break` evita continuar dentro del siguiente caso.

`default` atiende cualquier carácter no reconocido.

### 10.8 Medición normal

```cpp
const float weight_grams =
    scale.get_units(WEIGHT_SAMPLES);
```

El recorrido es:

```text
obtener diez conversiones
→ promediarlas
→ restar offset
→ dividir por 45.589332 cuentas/g
→ imprimir gramos
```

### 10.9 Tara automática

El programa todavía espera tres segundos y hace tara al arrancar.

El recipiente vacío puede permanecer colocado. Lo importante es que no esté
presente la carga que deseamos medir.

### 10.10 Por qué seguimos conservando el comando serie

Permite:

- Corregir el cero sin reiniciar.
- Diagnosticar.
- Comparar la tara física futura con una ruta ya conocida.

### 10.11 Limitaciones

- Diez conversiones consecutivas retrasan otras tareas.
- `delay(500)` bloquea.
- No existe pulsador.
- No existen LED de nivel.
- Factor y umbrales no son configurables.
- La tara de arranque sigue siendo una suposición.

### 10.12 Qué debemos poder explicar

- Diferencia entre programa de calibración y programa de uso normal.
- Por qué el factor es provisional.
- Qué hace un `switch`.
- Qué significa copiar el factor al código fuente.
- Por qué esta solución todavía no permite servicio en campo.

---

## 11. Ficha 6 — Pulsador físico y ejecución cooperativa

### 11.1 Commit

```text
25855fb75f4ccc7bd4c222458b4ff0a40e5ebf2d
Add debounced physical tare button
```

### 11.2 Problema

El producto no debería depender de un ordenador y un monitor serie para hacer
tara.

Añadimos un pulsador en D4.

### 11.3 Nueva configuración

```cpp
static const uint8_t TARE_BUTTON_PIN = 4;
static const unsigned long BUTTON_DEBOUNCE_MS = 40;
static const unsigned long PRINT_PERIOD_MS = 500;
```

Los sufijos `_PIN` y `_MS` documentan significado y unidad.

### 11.4 Por qué `unsigned long`

`millis()` devuelve `unsigned long`.

En AVR es un entero sin signo de 32 bits:

```text
0 a 4 294 967 295
```

A un milisegundo por cuenta, vuelve a cero aproximadamente cada 49,7 días.

### 11.5 Pull-up interno

```cpp
pinMode(TARE_BUTTON_PIN, INPUT_PULLUP);
```

Activa una resistencia interna hacia VCC.

Cuando el pulsador está abierto:

```text
entrada ≈ VCC → HIGH
```

Cuando se cierra hacia GND:

```text
entrada ≈ 0 V → LOW
```

La resistencia evita una entrada flotante.

### 11.6 Qué es el rebote

Los contactos mecánicos no cambian idealmente una sola vez.

Una pulsación real puede producir:

```text
HIGH LOW HIGH LOW LOW HIGH LOW
```

durante unos milisegundos antes de estabilizarse.

Sin antirrebote, una pulsación podría generar varias taras.

### 11.7 Tres estados de software

El algoritmo conserva:

```cpp
last_raw_button_state
stable_button_state
last_button_change_ms
```

#### Lectura bruta

```text
lo que el pin indica ahora
```

#### Última lectura bruta

```text
lo que indicó en la iteración anterior relevante
```

#### Estado estable

```text
el último estado aceptado después de permanecer quieto 40 ms
```

### 11.8 Inicio del periodo de estabilización

```cpp
if (raw_button_state != last_raw_button_state)
{
    last_raw_button_state = raw_button_state;
    last_button_change_ms = now;
}
```

Cada nuevo rebote reinicia el cronómetro.

### 11.9 Aceptación

```cpp
if ((now - last_button_change_ms) >= BUTTON_DEBOUNCE_MS)
```

Solo se considera real el cambio que permanece estable durante al menos 40 ms.

### 11.10 Aritmética segura frente al rollover

La forma correcta es:

```cpp
now - start
```

No:

```cpp
now >= start + interval
```

La resta de enteros sin signo se calcula módulo $2^{32}$. Si `millis()` pasa de
su máximo a cero, la diferencia sigue representando correctamente un intervalo
corto.

Esto funciona mientras el intervalo que queremos distinguir sea mucho menor que
la mitad del rango.

### 11.11 Detectar transición, no nivel mantenido

La función devuelve `true` solo cuando:

```text
el estado estable cambia de HIGH a LOW
```

Después, aunque el botón siga bajo:

```text
raw == stable
```

y no vuelve a emitir el evento.

Esta es la diferencia entre:

```text
el botón está pulsado
```

y:

```text
acaba de producirse una pulsación válida
```

### 11.12 Reducir el bloqueo de la medida

```cpp
static const uint8_t WEIGHT_SAMPLES = 1;
```

Se utiliza una sola conversión para volver rápido a:

- Revisar el pulsador.
- Procesar serie.
- Imprimir cuando corresponda.

La medida puede tener más ruido, pero mejora la capacidad de respuesta.

### 11.13 Comprobación no bloqueante

```cpp
if (!scale.is_ready())
{
    return;
}
```

Si no hay dato:

```text
la tarea termina inmediatamente
```

No espera hasta 1000 ms como en el commit anterior.

### 11.14 Última medida y validez

```cpp
static float latest_weight_grams = 0.0F;
static bool measurement_available = false;
```

El número `0.0F` por sí solo es ambiguo:

- Puede ser una medida válida de cero.
- Puede ser el valor inicial antes de medir.

El booleano separado expresa validez.

Después de una tara:

```cpp
measurement_available = false;
```

La lectura anterior se calculó con otro offset y deja de ser válida.

### 11.15 Impresión periódica

```cpp
if ((now - last_print_ms) < PRINT_PERIOD_MS)
{
    return;
}
```

El firmware puede medir cuando el HX711 tenga datos, pero solo imprime cada
500 ms.

Se separan dos frecuencias:

```text
frecuencia de adquisición
frecuencia de presentación
```

### 11.16 El bucle como planificador cooperativo

```cpp
void loop(void)
{
    process_serial_commands();

    if (tare_button_pressed())
    {
        perform_tare();
    }

    update_weight_measurement();
    print_weight_periodically();
}
```

Cada tarea:

- Hace una pequeña cantidad de trabajo.
- Devuelve el control.
- Se repite en la siguiente iteración.

Esto es una forma sencilla de planificación cooperativa.

### 11.17 No todo es todavía no bloqueante

`perform_tare()` llama:

```cpp
scale.tare(20);
```

Durante esas 20 conversiones:

- No se revisa el pulsador.
- No se procesa serie.
- No se actualiza la medida.

El firmware es más cooperativo durante el funcionamiento normal, pero la tara
sigue siendo bloqueante.

### 11.18 Qué debemos poder explicar

- Por qué el botón se conecta a GND.
- Diferencia entre estado bruto y estable.
- Por qué una pulsación solo genera un evento.
- Cómo funciona la resta temporal con rollover.
- Por qué se separan adquisición e impresión.
- Qué partes continúan bloqueando.

---

## 12. Ficha 7 — Tres niveles e histéresis

### 12.1 Commit y tag

```text
ea5ddd67cf47033c487058e48832664c69e38762
Add three-level LED indicator with hysteresis
```

Tag:

```text
v0.1-minimal-functional
```

### 12.2 Problema

Mostrar gramos por serie no cumple todavía el objetivo del producto.

Necesitamos transformar la medida en un estado visible sin ordenador.

### 12.3 Pines de salida

```cpp
static const uint8_t LOW_LEVEL_LED_PIN = 5;
static const uint8_t MEDIUM_LEVEL_LED_PIN = 6;
static const uint8_t HIGH_LEVEL_LED_PIN = 7;
```

Los nombres describen función, no color físico.

### 12.4 Umbrales

```cpp
static const float LOW_MEDIUM_THRESHOLD_GRAMS = 500.0F;
static const float MEDIUM_HIGH_THRESHOLD_GRAMS = 1000.0F;
```

Sin histéresis, una clasificación instantánea sería:

| Masa | Nivel |
| ---: | --- |
| Menos de 500 g | Bajo |
| Desde 500 g hasta menos de 1000 g | Medio |
| Desde 1000 g | Alto |

### 12.5 Problema cerca de un umbral

Supongamos una masa real estable alrededor de 500 g:

```text
499.7
500.4
499.9
500.2
```

Sin memoria:

```text
LOW
MEDIUM
LOW
MEDIUM
```

Los LED parpadearían debido al ruido.

### 12.6 Histéresis

```cpp
static const float LEVEL_HYSTERESIS_GRAMS = 20.0F;
```

Para subir desde LOW a MEDIUM se exige:

$$500 + 20 = 520\ \text{g}$$

Para bajar desde MEDIUM a LOW se exige:

$$500 - 20 = 480\ \text{g}$$

Entre 480 g y 520 g se conserva el estado anterior.

La salida depende de:

```text
medida actual + estado anterior
```

### 12.7 Enumeración

```cpp
typedef enum
{
    LEVEL_UNKNOWN,
    LEVEL_LOW,
    LEVEL_MEDIUM,
    LEVEL_HIGH
} level_state_t;
```

Una enumeración crea un conjunto de valores nombrados.

Sin ella podríamos usar números:

```text
0, 1, 2, 3
```

pero perderíamos significado.

`typedef` crea el alias de tipo:

```cpp
level_state_t
```

Después:

```cpp
static level_state_t current_level = LEVEL_UNKNOWN;
```

expresa que la variable debe representar un estado de nivel.

### 12.8 Por qué existe `LEVEL_UNKNOWN`

Antes de la primera conversión no debemos afirmar:

- Bajo.
- Medio.
- Alto.

Tampoco debemos confundir:

```text
masa válida de 0 g
```

con:

```text
todavía no existe medida
```

`LEVEL_UNKNOWN` representa explícitamente esa incertidumbre.

### 12.9 Actualización segura de LED

```cpp
digitalWrite(LOW_LEVEL_LED_PIN, LOW);
digitalWrite(MEDIUM_LEVEL_LED_PIN, LOW);
digitalWrite(HIGH_LEVEL_LED_PIN, LOW);
```

Primero se apagan todos.

Después el `switch` enciende uno.

Ventajas:

- No quedan dos estados antiguos encendidos.
- `UNKNOWN` se representa con todos apagados.
- El resultado no depende de qué LED estaba activo antes.

Durante unos microsegundos puede existir una transición con todos apagados.
Para este indicador es irrelevante.

### 12.10 Clasificación inicial

Cuando el estado es desconocido:

```cpp
if (weight_grams < 500)
{
    LOW;
}
else if (weight_grams < 1000)
{
    MEDIUM;
}
else
{
    HIGH;
}
```

No se aplica histéresis porque no existe dirección anterior.

### 12.11 Transiciones desde LOW

| Condición | Nuevo estado |
| --- | --- |
| $M \ge 1020$ g | HIGH |
| Si no, $M \ge 520$ g | MEDIUM |
| En otro caso | LOW |

La comprobación de HIGH aparece primero para permitir un salto directo.

### 12.12 Transiciones desde MEDIUM

| Condición | Nuevo estado |
| --- | --- |
| $M \le 480$ g | LOW |
| Si no, $M \ge 1020$ g | HIGH |
| En otro caso | MEDIUM |

### 12.13 Transiciones desde HIGH

| Condición | Nuevo estado |
| --- | --- |
| $M \le 480$ g | LOW |
| Si no, $M \le 980$ g | MEDIUM |
| En otro caso | HIGH |

También se permite un salto directo a LOW.

### 12.14 Tabla global de bandas

| Estado anterior | Masa | Estado siguiente |
| --- | ---: | --- |
| UNKNOWN | $M < 500$ | LOW |
| UNKNOWN | $500 \le M < 1000$ | MEDIUM |
| UNKNOWN | $M \ge 1000$ | HIGH |
| LOW | $M < 520$ | LOW |
| LOW | $520 \le M < 1020$ | MEDIUM |
| LOW | $M \ge 1020$ | HIGH |
| MEDIUM | $M \le 480$ | LOW |
| MEDIUM | $480 < M < 1020$ | MEDIUM |
| MEDIUM | $M \ge 1020$ | HIGH |
| HIGH | $M \le 480$ | LOW |
| HIGH | $480 < M \le 980$ | MEDIUM |
| HIGH | $M > 980$ | HIGH |

Las igualdades importan. Debemos leer `<=`, `<` y `>=` literalmente.

### 12.15 Máquina de estados

El algoritmo es una máquina de estados finita:

```text
estado actual
+ medida
→ estado siguiente
```

El estado se conserva entre llamadas en:

```cpp
current_level
```

No es una máquina de estados porque use `switch`; lo es porque:

- Existe un conjunto finito de estados.
- Existe memoria del estado actual.
- Existen reglas de transición.

### 12.16 Integración con la medida

```cpp
latest_weight_grams =
    scale.get_units(WEIGHT_SAMPLES);

measurement_available = true;

update_level_indicator(latest_weight_grams);
```

Solo se actualiza el nivel después de obtener una conversión nueva.

### 12.17 Tara e invalidación

Después de cambiar el offset:

```cpp
measurement_available = false;
current_level = LEVEL_UNKNOWN;
set_level_leds(LEVEL_UNKNOWN);
```

Esto impide mostrar un nivel calculado con el cero anterior.

### 12.18 Cadena devuelta por `level_to_string()`

```cpp
static const char *level_to_string(level_state_t level)
```

El retorno:

```cpp
return "LOW";
```

es un puntero al primer carácter de una cadena literal.

`const char *` significa:

```text
puntero a caracteres que no debemos modificar
```

No significa:

```text
puntero inmutable
```

La dirección puede copiarse; los caracteres apuntados se tratan como constantes.

Las cadenas literales tienen duración estática: continúan existiendo después de
que la función retorne.

### 12.19 Estado inicial seguro

En `setup()`:

```cpp
pinMode(..., OUTPUT);
set_level_leds(LEVEL_UNKNOWN);
```

La intención es que todos los indicadores estén apagados hasta disponer de una
medida.

### 12.20 Resultado funcional

El producto ya puede:

- Inicializar el HX711.
- Detectar un fallo de disponibilidad al arrancar.
- Aplicar un factor de calibración.
- Hacer tara automática.
- Repetir tara por serie.
- Repetir tara con pulsador.
- Leer peso.
- Clasificarlo.
- Mantener el nivel estable cerca de los umbrales.
- Encender un LED.
- Imprimir diagnóstico.

Por eso merece el tag mínimo funcional.

### 12.21 Qué debemos poder explicar

- Por qué una clasificación instantánea parpadearía.
- Por qué la histéresis necesita estado.
- Tabla exacta de transiciones.
- Función de `LEVEL_UNKNOWN`.
- Qué devuelve `level_to_string()`.
- Por qué la tara invalida medida y nivel anteriores.

---

## 13. Recorrido interno de las llamadas de Bogde

Esta sección sigue solo las operaciones utilizadas por `v0.1`.

### 13.1 `begin()`

Nuestro código:

```cpp
scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
```

Recorrido conceptual:

```text
guardar números de pin
→ configurar PD_SCK como salida
→ configurar DOUT como entrada
→ guardar la ganancia solicitada
```

La ganancia predeterminada es 128, que selecciona canal A.

### 13.2 `is_ready()`

```text
leer DOUT
→ comparar con LOW
→ devolver true o false
```

No lee todavía los 24 bits.

### 13.3 `read()`

Recorrido:

```text
esperar DOUT bajo
→ proteger la secuencia temporal
→ leer 24 bits MSB primero
→ generar pulsos de selección para la siguiente conversión
→ restaurar protección
→ extender signo
→ devolver long
```

La extensión de signo es necesaria porque el dato del HX711 es un entero firmado
de 24 bits y C++ no dispone normalmente de un tipo entero estándar de 24 bits.

### 13.4 Protección temporal

Si `PD_SCK` permanece alto más de 60 µs, el HX711 puede entrar en power-down.

Una interrupción del microcontrolador podría alargar accidentalmente un pulso.
La implementación AVR de la biblioteca protege la parte crítica para reducir
ese riesgo.

No estudiaremos aún las macros atómicas en profundidad. Volverán en las
lecciones del driver propio y AVR directo.

### 13.5 `read_average()`

```cpp
long sum = 0;

for (...)
{
    sum += read();
}

return sum / times;
```

Conceptos:

- Acumulador.
- Bucle `for`.
- División entera.
- Varias lecturas bloqueantes.

Un acumulador `long` puede desbordarse si la suma excede su rango. Con los
valores observados y 20 muestras no ocurrió, pero el tipo no demuestra seguridad
para cualquier combinación posible.

### 13.6 `tare()`

```text
promediar lecturas
→ guardar promedio en OFFSET
```

No modifica físicamente el HX711 ni la célula.

### 13.7 `get_value()`

```text
promedio - OFFSET
```

El resultado son cuentas netas.

### 13.8 `set_scale()`

Guarda un número en el objeto:

```text
SCALE = valor recibido
```

No recalibra automáticamente. La validez del número depende de nuestro
procedimiento.

### 13.9 `get_units()`

```text
(promedio - OFFSET) / SCALE
```

Si `SCALE` vale:

- Cuentas por gramo: devuelve gramos.
- Cuentas por kilogramo: devuelve kilogramos.
- `1`: devuelve cuentas netas.

### 13.10 API y protocolo no son lo mismo

API:

```cpp
scale.get_units(1);
```

Protocolo:

```text
vigilar DOUT
→ pulsar PD_SCK
→ recoger bits
→ elegir ganancia
```

La API es la forma en que nuestro código solicita una operación. El protocolo
es la conversación eléctrica necesaria para realizarla.

---

## 14. Tipos y memoria en `v0.1`

### 14.1 Tabla de tipos

| Tipo | Uso en esta versión | Tamaño típico en AVR |
| --- | --- | ---: |
| `bool` | Validez y estado de botón | 1 byte |
| `char` | Comando serie | 1 byte |
| `uint8_t` | Pines y número de muestras | 1 byte |
| `long` | Cuentas ADC y offset | 4 bytes |
| `unsigned long` | Tiempos de `millis()` | 4 bytes |
| `float` | Gramos, factor y umbrales | 4 bytes |
| `level_state_t` | Estado de nivel | Dependiente de ABI/opciones |
| `const char *` | Referencia a texto de estado | Puntero de 2 bytes en AVR |

La tabla describe el entorno AVR de este proyecto. No debemos universalizar
estos tamaños a todas las plataformas C++.

### 14.2 Variables globales con estado

Ejemplos:

```cpp
latest_weight_grams
measurement_available
last_raw_button_state
stable_button_state
last_button_change_ms
last_print_ms
current_level
```

Necesitan persistir entre llamadas a `loop()`.

Tienen duración estática y ocupan SRAM.

### 14.3 Constantes y SRAM

Escribir `const` no garantiza por sí solo que todo el dato desaparezca de SRAM
en AVR.

Además, los literales utilizados por:

```cpp
Serial.println("...");
```

pueden copiarse a SRAM al arrancar si no se utiliza la macro `F()`.

Esta versión prioriza claridad y validación funcional. La optimización de
literales llegará cuando la SRAM se convierta en una restricción real.

### 14.4 Pila

Variables locales como:

```cpp
const unsigned long now
const bool raw_button_state
```

pueden almacenarse en registros o pila según la optimización.

El código fuente expresa duración y ámbito; el compilador decide muchos detalles
de ubicación física.

### 14.5 Inicialización antes de `setup()`

Los objetos y variables globales se inicializan antes de que Arduino llame a
`setup()`.

Por ejemplo:

```cpp
static bool stable_button_state = HIGH;
```

ya tiene valor cuando comienza `setup()`.

---

## 15. Flujo temporal completo de `v0.1`

### 15.1 Arranque

```text
reset
→ bootloader
→ inicialización del core Arduino
→ inicialización global C++
→ setup()
```

### 15.2 `setup()`

Orden:

1. Iniciar USART.
2. Configurar pulsador.
3. Configurar tres LED.
4. Apagar indicadores.
5. Inicializar el objeto HX711.
6. Esperar disponibilidad hasta dos segundos.
7. Guardar el factor.
8. Esperar tres segundos.
9. Hacer tara.
10. Mostrar controles y umbrales.

### 15.3 Funcionamiento normal

Cada iteración de `loop()`:

1. Procesa como máximo un comando significativo y limpia el resto.
2. Actualiza el antirrebote.
3. Ejecuta tara si aparece un evento.
4. Comprueba si el HX711 tiene una conversión.
5. Si la tiene, calcula gramos y nivel.
6. Comprueba si toca imprimir.
7. Devuelve el control al core.

### 15.4 Frecuencias diferentes

El HX711 puede estar configurado físicamente a 10 u 80 muestras por segundo,
según su pin `RATE` y el módulo.

El firmware:

- Intenta consumir una conversión siempre que esté lista.
- Imprime como máximo aproximadamente cada 500 ms.
- Revisa el botón muchas veces entre impresiones.

### 15.5 Qué ocurre durante tara

La cooperación se interrumpe temporalmente:

```text
scale.tare(20)
→ esperar y leer 20 conversiones
→ calcular promedio
→ cambiar offset
```

Si el HX711 trabaja a 10 muestras/s, veinte conversiones pueden requerir del
orden de dos segundos, además de pequeñas sobrecargas.

### 15.6 Qué ocurre si se pulsa durante tara

No se revisa el botón hasta terminar.

La pulsación puede:

- Seguir mantenida y detectarse después.
- Haber terminado y perderse.

Esto es una limitación de la operación bloqueante.

---

## 16. Histéresis con ejemplos

### 16.1 Ascenso lento desde LOW

```text
490 g → LOW
505 g → LOW
519 g → LOW
520 g → MEDIUM
700 g → MEDIUM
1019 g → MEDIUM
1020 g → HIGH
```

### 16.2 Descenso lento desde HIGH

```text
1010 g → HIGH
990 g  → HIGH
981 g  → HIGH
980 g  → MEDIUM
700 g  → MEDIUM
481 g  → MEDIUM
480 g  → LOW
```

### 16.3 Misma masa, estado diferente

A 500 g:

- Si veníamos de LOW, permanecemos LOW porque aún no alcanzamos 520 g.
- Si veníamos de MEDIUM, permanecemos MEDIUM porque aún no bajamos a 480 g.

No existe una única función:

```text
nivel = f(masa)
```

Existe:

```text
nivel_siguiente = f(masa, nivel_actual)
```

### 16.4 Salto directo

Desde LOW con 1200 g:

```text
LOW → HIGH
```

No necesita pasar una iteración por MEDIUM.

Desde HIGH con 100 g:

```text
HIGH → LOW
```

Esto evita mostrar un estado intermedio artificial cuando la carga cambia
bruscamente.

---

## 17. Qué convierte a esta versión en producto mínimo

Una prueba técnica responde:

```text
¿puedo leer un número?
```

`v0.1` responde una pregunta más completa:

```text
¿puede una persona utilizar el dispositivo
para conocer un nivel y volver a ponerlo a cero?
```

Existe un recorrido funcional de extremo a extremo:

| Etapa | Implementación |
| --- | --- |
| Sensor | Célula de carga |
| Conversión | HX711 |
| Acceso | Biblioteca Bogde |
| Cero | Tara |
| Escala | Factor en cuentas/g |
| Entrada de usuario | Pulsador y serie |
| Decisión | Umbrales con histéresis |
| Salida | Tres LED y monitor serie |

Es “mínimo” porque omite todavía:

- Calibración persistente en campo.
- EEPROM.
- Señalización de calibración.
- Aviso de nivel muy bajo.
- Driver propio.
- HAL.
- Pruebas nativas.
- AVR directo.
- Política segura de arranque.

Es “funcional” porque el recorrido principal ya existe.

---

## 18. Limitaciones de ingeniería

### 18.1 Archivo monolítico

`main.cpp` mezcla:

- Configuración.
- Driver externo.
- Medida.
- Tara.
- Comandos.
- Pulsador.
- Antirrebote.
- Temporización.
- Clasificación.
- Histéresis.
- LED.
- Texto.
- Coordinación.

Una modificación obliga a navegar un archivo grande y compartir muchas
variables globales.

### 18.2 Acoplamiento a Bogde

La aplicación llama directamente a:

```cpp
scale.get_units()
scale.tare()
scale.is_ready()
```

Cambiar de biblioteca afecta a la lógica de aplicación.

### 18.3 Bloqueos

Persisten:

- Tara de varias conversiones.
- Esperas de error.
- Espera inicial de tres segundos.
- Lectura interna bloqueante después de disponibilidad.

### 18.4 Configuración compilada

Están fijados en código:

- Pines.
- Factor.
- Umbrales.
- Histéresis.
- Periodos.
- Número de muestras.

### 18.5 Sin persistencia

La tara y cualquier factor calculado en ejecución se pierden al apagar.

### 18.6 Arranque inseguro

La tara automática supone que la carga medida no está presente.

Si el dispositivo reinicia con contenido:

```text
contenido presente
→ se adopta como cero
→ nivel posterior incorrecto
```

### 18.7 Sin pruebas automáticas

La histéresis puede probarse manualmente, pero no existe una prueba nativa que
recorra todas las fronteras.

### 18.8 Textos en SRAM

Los numerosos literales serie consumen memoria en el ATmega328P si no se
almacenan adecuadamente en Flash.

### 18.9 El siguiente problema real

La funcionalidad ya está demostrada. El problema ahora es mantenerla.

Por eso la siguiente lección no añadirá primero una capacidad visible. Separará:

```text
configuración
medida
pulsador
indicador
coordinación
```

El objetivo será conservar el comportamiento con una estructura más
comprensible.

---

## 19. Práctica física guiada

### 19.1 Preparación

Antes de alimentar:

- Comprobar continuidad de GND.
- Verificar DOUT y SCK.
- Verificar polaridad y resistencia de LED.
- Comprobar que D4 solo se cierra a GND.
- Revisar conexiones del puente.
- Asegurar mecánicamente la célula.

### 19.2 Ficha 1

1. Recuperar `24c0544`.
2. Ejecutar una compilación limpia.
3. Observar que PlatformIO resuelve la dependencia.
4. Confirmar que el comportamiento visible sigue siendo el blink.

### 19.3 Ficha 2

1. Recuperar `9a88a45`.
2. Cargar.
3. Abrir monitor a 115200.
4. Anotar diez lecturas sin carga.
5. Aplicar carga.
6. Anotar signo y variación.
7. Desconectar DOUT y observar diagnóstico.

No mantener `read()` bloqueado indefinidamente como prueba final; volver a una
conexión válida.

### 19.4 Ficha 3

1. Recuperar `32e2abd`.
2. Dejar la plataforma vacía.
3. Esperar tara automática.
4. Observar `Raw`, `Offset` y `Net`.
5. Aplicar carga.
6. Enviar `t` con distintos finales de línea.
7. Verificar que el nuevo cero cambia.

### 19.5 Ficha 4

1. Recuperar `09df97f`.
2. Escribir en el código la masa conocida real.
3. Hacer tara.
4. Colocar la referencia.
5. Esperar estabilidad.
6. Confirmar.
7. Guardar factor, offset observado y condiciones mecánicas.

### 19.6 Ficha 5

1. Recuperar `3a9749a`.
2. Sustituir el factor solo si has recalibrado tu montaje.
3. Comprobar cero.
4. Probar al menos dos masas.
5. Repetir tara por serie.

### 19.7 Ficha 6

1. Recuperar `25855fb`.
2. Conectar pulsador.
3. Pulsar una vez.
4. Confirmar una única tara.
5. Mantener pulsado.
6. Confirmar que no se repite continuamente.
7. Probar pulsaciones muy breves.

### 19.8 Ficha 7

1. Recuperar `ea5ddd6`.
2. Conectar tres LED con resistencias.
3. Comprobar estado apagado antes de la primera medida.
4. Recorrer 480, 500, 520, 980, 1000 y 1020 g aproximadamente.
5. Comparar ascenso y descenso.
6. Hacer un salto grande de LOW a HIGH.
7. Hacer tara y verificar apagado temporal.

### 19.9 Registrar resultados

Para cada práctica conviene anotar:

| Campo | Ejemplo |
| --- | --- |
| Commit | `ea5ddd6` |
| Hardware | Nano + módulo HX711 concreto |
| Alimentación | USB 5 V |
| Tasa HX711 | 10 SPS si se conoce |
| Masa de referencia | 1500 g |
| Offset | Valor observado |
| Factor | Cuentas/g |
| Resultado | Correcto o fallo |
| Observaciones | Ruido, deriva, rebote, montaje |

---

## 20. Diagnóstico

### 20.1 No encuentra `HX711.h`

Comprobar:

- `lib_deps`.
- Nombre del entorno.
- Conexión para descargar el paquete.
- Índice C/C++ de PlatformIO.
- Que se construye desde la raíz correcta.

### 20.2 `HX711 not found`

Posibles causas:

- DOUT o SCK intercambiados.
- Sin GND común.
- Módulo sin alimentación.
- Conversión todavía no lista.
- Pin incorrecto.
- HX711 en power-down.
- Cable roto.
- Módulo defectuoso.

El mensaje no identifica cuál.

### 20.3 Lectura constante

Comprobar:

- Que la carga deforma realmente la célula.
- Señales del puente.
- Fijación.
- Saturación.
- Que DOUT cambia.
- Que se usa el canal correcto.

### 20.4 Lectura cambia de signo

Puede deberse a:

- Ruido cerca de cero.
- Inversión de señales.
- Carga aplicada en sentido contrario.

Si la respuesta completa a la carga tiene signo opuesto, el factor puede ser
negativo o puede corregirse el cableado y recalibrar.

### 20.5 Peso cero incorrecto

- Repetir tara.
- No tocar la estructura durante tara.
- Esperar estabilidad.
- Revisar roces.
- Comprobar que el recipiente vacío esté en la condición prevista.

### 20.6 Peso proporcional pero incorrecto

El offset puede estar bien y el factor mal.

Recalibrar con una masa conocida y unidad correcta.

### 20.7 Peso correcto en 1500 g pero malo en otros puntos

Posibles causas:

- No linealidad mecánica.
- Carga excéntrica.
- Roce.
- Deformación.
- Saturación.
- Referencia inexacta.
- Un único punto no basta para caracterizar el sistema.

### 20.8 Varias taras por pulsación

Comprobar:

- Que se utiliza el commit con debounce.
- Cableado a GND.
- Estado inicial.
- Calidad del pulsador.
- Que no se llama a la tara por serie simultáneamente.

### 20.9 Pulsación no detectada

Una pulsación más corta que el periodo de estabilización puede ignorarse
deliberadamente.

También puede perderse durante una tara bloqueante.

### 20.10 LED equivocado

Comprobar:

- Asignación D5/D6/D7.
- Orientación.
- Resistencia.
- Masa.
- Estado impreso por serie.
- Histéresis y dirección desde la que llegamos.

### 20.11 LED parece “atascado” cerca de 500 o 1000 g

Puede ser el comportamiento correcto de histéresis.

Preguntar:

```text
¿cuál era el estado anterior?
```

antes de concluir que existe un fallo.

---

## 21. Ideas incorrectas que debemos evitar

### 21.1 “El HX711 mide gramos”

Entrega un código digital relacionado con una tensión diferencial.

### 21.2 “Tara y calibración son sinónimos”

La tara fija cero; la calibración fija escala.

### 21.3 “24 bits significan 24 bits útiles de precisión”

La resolución nominal del código no garantiza 24 bits libres de ruido ni
exactitud mecánica equivalente.

### 21.4 “Promediar corrige cualquier error”

Reduce parte del ruido aleatorio; no corrige errores sistemáticos.

### 21.5 “`const` significa almacenado en Flash”

`const` expresa restricción de modificación en el lenguaje. La ubicación física
requiere analizar toolchain, uso y optimización.

### 21.6 “`static` siempre conserva una variable local”

En estas declaraciones de archivo también controla el linkage del nombre.

### 21.7 “`is_ready()` lee el peso”

Solo comprueba disponibilidad.

### 21.8 “`read()` nunca bloquea porque antes llamamos a `is_ready()`”

La implementación de `read()` sigue incluyendo una espera.

### 21.9 “`delay(10)` hace no bloqueante la espera serie”

El bucle sigue impidiendo avanzar a otras tareas de aplicación.

### 21.10 “Más decimales impresos significan más exactitud”

Solo cambia el formato.

### 21.11 “Un botón pulsado es siempre una transición limpia”

Los contactos rebotan.

### 21.12 “`millis()` deja de servir después de 49,7 días”

La resta sin signo permite medir intervalos cortos a través del rollover.

### 21.13 “Histéresis es lo mismo que promedio”

El promedio actúa sobre medidas. La histéresis actúa sobre decisiones y conserva
estado.

### 21.14 “A 500 g el nivel siempre debe ser MEDIUM”

Después de inicialización sí se clasifica como MEDIUM, pero durante operación la
histéresis puede conservar LOW o MEDIUM según la historia.

### 21.15 “Como funciona, la arquitectura ya es buena”

Funcionalidad y mantenibilidad son dimensiones distintas.

---

## 22. Validación histórica y técnica

### 22.1 Historia

La secuencia utilizada por esta lección es:

```text
24c0544
9a88a45
32e2abd
09df97f
3a9749a
25855fb
ea5ddd6
```

No se ha convertido el tag en un único ejemplo inventado. Se conserva el motivo
de cada paso.

### 22.2 Fuente anotada

La copia anotada debe conservar:

- Sentencias.
- Identificadores.
- Valores.
- Orden.
- Flujo.

Los comentarios adicionales no deben cambiar el comportamiento.

### 22.3 Compilación

Cada commit histórico debe compilarse en el repositorio de producción con el
entorno correspondiente.

La lección de estudio no fija retrospectivamente una versión de Bogde que el
commit original no fijó.

### 22.4 Validación física

El tag demuestra un hito histórico del proyecto, pero cada montaje nuevo debe
volver a validar:

- Cableado.
- Signo.
- Offset.
- Factor.
- Umbrales.
- Histéresis.
- Respuesta del pulsador.
- Salidas LED.

---

## 23. Criterio para terminar la lección

Podemos pasar a la Lección 03 cuando seamos capaces de realizar estas tareas sin
copiar literalmente el texto.

### 23.1 Explicación oral

Explicar:

```text
fuerza
→ puente
→ tensión diferencial
→ HX711
→ cuentas
→ tara
→ calibración
→ gramos
→ estado
→ LED
```

### 23.2 Fórmulas

Reconstruir:

$$N = R - O$$

$$K = \frac{N_\text{known}}{M_\text{known}}$$

$$M = \frac{R - O}{K}$$

### 23.3 Biblioteca

Seguir:

```text
get_units
→ get_value
→ read_average
→ read
```

### 23.4 Botón

Explicar:

- Pull-up.
- Entrada activa en bajo.
- Rebote.
- Estado bruto.
- Estado estable.
- Evento de flanco.
- Tiempo sin signo.

### 23.5 Histéresis

Predecir el estado en:

- 480 g.
- 500 g.
- 520 g.
- 980 g.
- 1000 g.
- 1020 g.

considerando el estado anterior.

### 23.6 Diagnóstico

Distinguir si un síntoma apunta principalmente a:

- Comunicación.
- Tara.
- Calibración.
- Mecánica.
- Pulsador.
- Histéresis.
- LED.

### 23.7 Lectura crítica

Identificar al menos cinco limitaciones de `v0.1` y relacionarlas con versiones
posteriores.

---

## 24. Fuentes primarias y referencias

### Historial del proyecto

- [Commit `24c0544`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/24c0544467f8cb7506a895eb77417287a1170d1a)
- [Commit `9a88a45`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/9a88a45a1de267464cf3dd55d5c50af0bc745c49)
- [Commit `32e2abd`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/32e2abda697b4e2b32ffdf95f84703e668ff58d9)
- [Commit `09df97f`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/09df97fb858582f3bc42f28cc428fa2496c79b5e)
- [Commit `3a9749a`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/3a9749af52b55e6178730c7cee78f9ae3dc49d53)
- [Commit `25855fb`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/25855fb75f4ccc7bd4c222458b4ff0a40e5ebf2d)
- [Commit `ea5ddd6`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/ea5ddd67cf47033c487058e48832664c69e38762)
- [Tag `v0.1-minimal-functional`](https://github.com/CycloniteRDX/load-cell-level-indicator/tree/v0.1-minimal-functional)

### PlatformIO

- [`lib_deps`](https://docs.platformio.org/en/latest/projectconf/sections/env/options/library/lib_deps.html)
- [Gestión de dependencias](https://docs.platformio.org/en/latest/librarymanager/dependencies.html)
- [Library Dependency Finder](https://docs.platformio.org/en/latest/librarymanager/ldf.html)
- [Registro de `bogde/HX711`](https://registry.platformio.org/libraries/bogde/HX711)

### HX711 y biblioteca

- [Repositorio oficial de Bogde](https://github.com/bogde/HX711)
- [Cabecera pública `HX711.h`](https://github.com/bogde/HX711/blob/master/src/HX711.h)
- [Implementación `HX711.cpp`](https://github.com/bogde/HX711/blob/master/src/HX711.cpp)
- [Datasheet del HX711](https://cdn.sparkfun.com/datasheets/Sensors/ForceFlex/hx711_english.pdf)

### ATmega328P

- [Datasheet del ATmega328P](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf)

Las ramas `master` y la documentación `latest` pueden cambiar después de esta
lección. Para afirmaciones históricas, la autoridad continúa siendo el código
del commit de producción y los artefactos exactos que se hubiesen conservado.

---

## 25. Resumen

La evolución completa fue:

```text
declarar biblioteca
→ comprobar comunicación
→ separar bruto, offset y neto
→ calcular factor
→ utilizar gramos
→ añadir tara física
→ clasificar con histéresis
```

Conceptualmente:

```text
R = lectura bruta
O = offset
N = R - O
K = cuentas por gramo
M = N / K
```

El botón introdujo:

```text
entrada activa en bajo
+ pull-up
+ debounce
+ detección de flanco
+ temporización no bloqueante
```

El indicador introdujo:

```text
enum
+ estado persistente
+ umbrales
+ histéresis
+ transiciones directas
```

`v0.1` valida que el producto puede funcionar. También muestra el siguiente
problema:

```text
demasiadas responsabilidades
comparten main.cpp y estado global
```

La Lección 03 estudiará el camino hasta:

```text
v0.2-structured-bogde
```

Su objetivo principal será:

```text
separar responsabilidades
sin cambiar el comportamiento observable
```

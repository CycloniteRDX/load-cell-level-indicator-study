# Lección 03 — Arquitectura modular

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.1-minimal-functional
```

y:

```text
v0.2-structured-bogde
```

La versión inicial ya medía, hacía tara, leía un pulsador y controlaba tres LED
con histéresis. El objetivo de esta etapa no fue añadir una función visible,
sino distribuir esas responsabilidades entre módulos comprensibles.

La secuencia histórica completa es:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `d237143` | Documenta el estado alcanzado en `v0.1` |
| 2 | `61d3315` | Extrae las constantes a `config.h` |
| 3 | `e1f23d0` | Extrae el indicador de nivel |
| 4 | `e1dd6d2` | Extrae un módulo reutilizable de pulsador |
| 5 | `0f2f5a6` | Fusiona la rama intermedia del pulsador |
| 6 | `18ba555` | Extrae la báscula y encapsula Bogde/HX711 |
| 7 | `037e714` | Extrae la coordinación de la aplicación |
| 8 | `e2941cd` | Actualiza la documentación y recibe el tag `v0.2` |

El resultado final conserva el framework Arduino y la biblioteca de Bogde. La
palabra `structured` no significa todavía bare-metal, HAL ni pruebas unitarias.
Significa que el firmware tiene fronteras internas explícitas.

## Archivos de la lección

- `README.md`: explicación histórica, técnica y arquitectónica.
- `annotated-source/`: copia didáctica de todos los archivos de código de
  `v0.2-structured-bogde`.
- `exercises.md`: preguntas y prácticas graduadas.
- `solutions.md`: soluciones razonadas.

La fuente anotada conserva las mismas sentencias ejecutables que el tag de
producción. Los comentarios educativos no pertenecen al firmware original.

---

## 1. Objetivos de aprendizaje

Al terminar la lección deberíamos poder explicar:

1. Por qué un programa puede funcionar y, aun así, necesitar una
   refactorización.
2. Qué diferencia existe entre comportamiento y estructura.
3. Qué responsabilidad posee cada módulo de `v0.2`.
4. Qué suele colocarse en un archivo `.h` y qué suele colocarse en un `.cpp`.
5. Qué son una declaración, una definición y una unidad de traducción.
6. Qué hace realmente una directiva `#include`.
7. Para qué sirven las guardas de inclusión.
8. Cómo el compilador y el enlazador construyen un programa con varios
   archivos.
9. Qué significa `static` a nivel de archivo.
10. Cómo se oculta el objeto `HX711` detrás de la interfaz de `scale`.
11. Qué representa una `struct` y por qué `button_t` permite varios botones.
12. Qué significan `&`, `*` y `->` en las llamadas del pulsador y la báscula.
13. Cómo se comunican los módulos sin compartir todo su estado.
14. Qué dependencias siguen existiendo después de la refactorización.
15. Qué evidencias permiten confiar en que el comportamiento no cambió.
16. Qué limitaciones permanecen y motivan `v0.3`.

La pregunta central es:

```text
¿cómo dividimos un firmware sin dividir su comportamiento?
```

---

## 2. El problema de `v0.1`: un archivo con demasiados motivos para cambiar

### 2.1 El firmware monolítico no era incorrecto

En `v0.1`, `src/main.cpp` contenía aproximadamente cuatrocientas líneas. En un
solo archivo aparecían:

- Los pines.
- Los periodos de tiempo.
- El factor de calibración.
- Los umbrales.
- El objeto `HX711`.
- El estado del pulsador.
- El estado del nivel.
- La tara.
- La consola serie.
- La lectura de peso.
- La histéresis.
- El control de LED.
- `setup()`.
- `loop()`.

Ese programa era válido y constituía un buen primer hito. Para demostrar una
idea, reunir el recorrido completo en un único archivo puede ser útil.

El problema aparece al evolucionarlo. Un cambio en la política de LED obliga a
recorrer el mismo archivo que contiene el antirrebote, la báscula y la consola.
Un cambio de ADC obliga a tocar código situado junto a la coordinación general.

### 2.2 Número de líneas no es la causa fundamental

Un archivo largo no es automáticamente malo y uno corto no es automáticamente
bueno. La señal importante es el número de responsabilidades y de motivos
independientes para cambiar.

Podemos formular algunos motivos reales:

| Cambio futuro | Zona afectada conceptualmente |
| --- | --- |
| Cambiar un pin | Configuración |
| Añadir otro botón | Entrada y antirrebote |
| Sustituir Bogde por un driver propio | Medición |
| Añadir `VERY_LOW` | Indicador de nivel |
| Guardar calibración | Báscula, almacenamiento y aplicación |
| Cambiar mensajes o comandos | Aplicación/consola |

En `v0.1`, todas esas zonas estaban físicamente mezcladas.

### 2.3 Cohesión y acoplamiento

Dos ideas ayudan a evaluar la división.

**Cohesión** expresa cuánto pertenecen entre sí los elementos internos de un
módulo. El estado de rebote y el algoritmo de antirrebote tienen alta cohesión:
describen la misma responsabilidad.

**Acoplamiento** expresa cuánto conoce o necesita un módulo de otros. Si la
aplicación accede directamente al objeto `HX711`, conoce una dependencia más
concreta de la necesaria.

Una dirección razonable es:

```text
alta cohesión dentro de cada módulo
+
dependencias explícitas y pequeñas entre módulos
```

No buscamos eliminar todas las dependencias. Un programa sin dependencias entre
sus partes tampoco podría cooperar. Buscamos que cada una sea necesaria y
comprensible.

### 2.4 Responsabilidad no equivale a función

Crear una función no crea necesariamente un módulo. `v0.1` ya tenía funciones
como `perform_tare()` o `update_weight_measurement()`, pero todas compartían el
mismo archivo y podían acceder al mismo estado global.

Un módulo añade una frontera:

```text
interfaz pública
+
implementación y estado internos
```

La interfaz indica qué pueden pedir los demás. La implementación decide cómo se
realiza.

---

## 3. Refactorizar sin añadir funcionalidad

### 3.1 Qué es una refactorización

Una refactorización modifica la estructura interna intentando conservar el
comportamiento observable.

En esta etapa se espera que sigan siendo iguales:

- Los pines utilizados.
- El factor de calibración.
- Los periodos.
- Los comandos serie.
- La tara automática.
- La tara mediante botón.
- La lectura de masa.
- Los umbrales e histéresis.
- Los LED resultantes.
- Los mensajes esenciales.

En cambio, sí cambia:

- Qué archivo posee cada dato.
- Qué nombres son públicos.
- Qué nombres permanecen privados.
- Qué archivo incluye cada cabecera.
- Qué llamadas cruzan una frontera de módulo.

### 3.2 Mover texto no basta

Si simplemente repartiésemos funciones entre archivos pero todos los módulos
accediesen a las mismas variables globales mediante `extern`, el programa se
vería dividido sin estar realmente desacoplado.

En `v0.2` se toman decisiones más importantes:

- `current_level` pasa a ser privado de `level_indicator.cpp`.
- El objeto de Bogde pasa a ser privado de `scale.cpp`.
- El estado de cada pulsador se agrupa en un `button_t`.
- La coordinación general queda privada en `app.cpp`.
- `main.cpp` solo adapta el ciclo de vida de Arduino a la aplicación.

### 3.3 El riesgo de una refactorización

Aunque la intención sea no cambiar el comportamiento, pueden introducirse
errores:

- Olvidar una inicialización.
- Cambiar el orden de llamadas.
- Copiar mal un umbral.
- Perder un estado al moverlo.
- Exponer una declaración con un tipo diferente a la definición.
- Crear símbolos duplicados.
- No incluir una dependencia necesaria.
- Cambiar accidentalmente una condición.

Por eso «solo he movido código» no es una prueba. Necesitamos comparar,
compilar y validar.

---

## 4. Arquitectura final de `v0.2`

### 4.1 Vista general

La estructura final es:

```text
src/
├── app.cpp
├── app.h
├── button.cpp
├── button.h
├── config.h
├── level_indicator.cpp
├── level_indicator.h
├── main.cpp
├── scale.cpp
└── scale.h
```

`platformio.ini` continúa declarando Arduino, el Nano y Bogde/HX711.

### 4.2 Dependencias principales

```mermaid
flowchart TD
    M["main"] --> A["app"]
    A --> B["button"]
    A --> S["scale"]
    A --> L["level indicator"]
    S --> H["Bogde / HX711"]
```

`config.h` es consumido por varios módulos y Arduino continúa debajo de las
implementaciones:

- `main.cpp` incluye `app.h` y depende de Arduino.
- `app.cpp` incluye las interfaces de los cuatro módulos y `config.h`; además,
  depende de Arduino.
- `button.cpp` incluye `button.h` y depende de Arduino.
- `level_indicator.cpp` incluye su interfaz y `config.h`; depende de Arduino.
- `scale.cpp` incluye su interfaz y `config.h`; depende de Arduino y Bogde.

### 4.3 Responsabilidades

| Módulo | Conoce | Ignora |
| --- | --- | --- |
| `main` | Entrada de `app` | Medida y LED |
| `app` | Orden y política | Protocolo HX711 |
| `button` | Pin, rebote y tiempo | Acción asignada |
| `scale` | Bogde y metrología | Niveles y LED |
| `level_indicator` | Estado y salidas | Origen de la masa |
| `config` | Valores compilados | Comportamiento |

Esta tabla importa más que el número de archivos. Describe el conocimiento que
atraviesa cada frontera.

### 4.4 Flujo de datos

La masa recorre:

```text
HX711/Bogde
→ scale_read_weight()
→ variable local weight_grams
→ latest_weight_grams de app
→ level_indicator_update()
→ current_level privado
→ salidas LED
```

El evento del pulsador recorre:

```text
pin D4
→ button_was_pressed()
→ bool
→ app_update()
→ perform_tare()
→ scale_tare()
```

El módulo `button` no sabe que su evento hará una tara. Esa decisión pertenece a
la aplicación.

---

## 5. Cómo se construye un programa con varios archivos

### 5.1 Archivo fuente y cabecera

En este proyecto:

- Los `.cpp` contienen implementaciones y se compilan.
- Los `.h` describen interfaces y se incluyen donde hacen falta.

No es una ley física que impida escribir implementaciones en una cabecera, pero
esta convención evita duplicaciones y facilita separar interfaz de detalle.

Ejemplo de declaración en `scale.h`:

```cpp
bool scale_read_weight(float *weight_grams);
```

Ejemplo de definición en `scale.cpp`:

```cpp
bool scale_read_weight(float *weight_grams)
{
    // Cuerpo de la función.
}
```

La declaración permite compilar una llamada. La definición aporta el cuerpo que
el enlazador necesitará encontrar.

### 5.2 Declaración

Una declaración introduce un nombre y su tipo para que el compilador pueda
comprobar su uso.

Al leer:

```cpp
void level_indicator_update(float weight_grams);
```

el compilador aprende que:

- Existe un nombre `level_indicator_update`.
- Es una función.
- Recibe un `float`.
- No devuelve valor (`void`).

Todavía no conoce el cuerpo.

### 5.3 Definición

Una definición crea la entidad o proporciona su implementación.

```cpp
static level_state_t current_level = LEVEL_UNKNOWN;
```

define una variable.

```cpp
void level_indicator_reset(void)
{
    current_level = LEVEL_UNKNOWN;
    set_level_leds(current_level);
}
```

define una función.

Una definición también actúa normalmente como declaración, pero una declaración
no siempre es una definición.

### 5.4 `#include` no enlaza archivos

La directiva:

```cpp
#include "scale.h"
```

es procesada antes de la compilación. De forma simplificada, el preprocesador
inserta el contenido de `scale.h` en el punto de la directiva.

No significa:

```text
ejecuta scale.cpp
```

ni:

```text
fusiona scale.cpp aquí
```

`scale.cpp` se compila por separado. Más tarde el enlazador conecta las llamadas
con sus definiciones.

### 5.5 Unidad de traducción

Una unidad de traducción es, simplificando para esta lección:

```text
un .cpp
+
todo el texto incorporado por sus #include
+
el resultado del preprocesado
```

Por tanto existen, entre otras:

```text
main.cpp preprocesado
app.cpp preprocesado
button.cpp preprocesado
scale.cpp preprocesado
level_indicator.cpp preprocesado
```

El compilador procesa cada una independientemente.

### 5.6 Compilación y enlazado

El recorrido conceptual es:

```text
preprocesar cada .cpp
→ compilar cada unidad
→ generar archivos objeto
→ enlazar objetos y bibliotecas
→ crear el firmware final
```

Si `app.cpp` llama a `scale_tare()`, puede compilar porque `scale.h` declara la
función. Durante el enlazado se busca la definición compilada desde `scale.cpp`.

### 5.7 Dos familias de error

Un error de compilación puede aparecer si la llamada no es conocida o no
respeta el tipo:

```text
'scale_tare' was not declared in this scope
```

Un error de enlazado puede aparecer si sí existe declaración, pero no se aporta
ninguna definición compatible:

```text
undefined reference to `scale_tare()'
```

Esta diferencia es una herramienta de diagnóstico.

### 5.8 Por qué no se incluye normalmente un `.cpp`

No hacemos:

```cpp
#include "scale.cpp"
```

PlatformIO ya compila el archivo. Incluirlo además podría introducir la misma
definición en más de una unidad y provocar símbolos duplicados.

La regla utilizada en este proyecto es:

```text
incluir la interfaz .h
+
compilar la implementación .cpp por separado
```

---

## 6. Guardas de inclusión

### 6.1 El problema

Una misma cabecera puede llegar varias veces por rutas distintas:

```text
app.cpp incluye button.h
otra cabecera también incluye button.h
```

Sin protección, su contenido podría procesarse repetidamente en la misma unidad
de traducción y causar redefiniciones.

### 6.2 El patrón utilizado

`button.h` comienza y termina así:

```cpp
#ifndef BUTTON_H
#define BUTTON_H

// Contenido público.

#endif
```

Su lectura conceptual es:

1. Si `BUTTON_H` todavía no está definido, entra.
2. Define `BUTTON_H`.
3. Procesa el contenido.
4. En una inclusión posterior, la condición ya no se cumple.

### 6.3 La macro no es una variable de ejecución

`BUTTON_H` existe durante el preprocesado. No ocupa una variable normal en SRAM
ni puede consultarse mientras se ejecuta el firmware.

### 6.4 Nombres únicos

Si dos cabeceras distintas usasen accidentalmente la misma guarda, la segunda
podría quedar omitida. Por eso se eligen nombres vinculados al archivo.

### 6.5 Alternativa

Muchos compiladores admiten:

```cpp
#pragma once
```

El proyecto usa guardas clásicas, explícitas y portables. No es necesario
mezclar ambos mecanismos.

---

## 7. `#include <...>` frente a `#include "..."`

En `scale.cpp` aparecen:

```cpp
#include <Arduino.h>
#include <HX711.h>

#include "config.h"
#include "scale.h"
```

La convención expresa intención:

- `<...>` para cabeceras del framework, sistema o dependencias.
- `"..."` para cabeceras del proyecto.

También influye en el orden de búsqueda, aunque el detalle exacto depende del
sistema de construcción y del compilador.

Una buena práctica es que cada `.cpp` incluya su propia cabecera pública. Así el
compilador comprueba que declaración y definición siguen siendo compatibles.

---

## 8. `static` a nivel de archivo

### 8.1 El mismo término tiene varios contextos

`static` no significa siempre exactamente lo mismo. En lecciones posteriores
veremos variables locales estáticas y miembros estáticos de C++.

Aquí nos interesa su uso a nivel de archivo:

```cpp
static HX711 hx711;
```

```cpp
static void set_level_leds(level_state_t level);
```

### 8.2 Linkage interno

En este contexto, `static` da al nombre linkage interno. Otras unidades de
traducción no pueden referirse directamente a ese nombre.

Por ejemplo, `app.cpp` no puede hacer:

```cpp
hx711.tare();
```

porque el objeto `hx711` pertenece internamente a `scale.cpp`. Debe usar:

```cpp
scale_tare();
```

Esto refuerza la frontera del módulo.

### 8.3 Privado de archivo no es privacidad criptográfica

`static` no protege datos frente a un atacante ni crea una zona de memoria
especial. Es una regla de visibilidad y enlazado del programa.

### 8.4 Estado persistente

Las variables globales estáticas existen durante toda la ejecución. Por eso
`current_level` recuerda el nivel entre llamadas a
`level_indicator_update()`.

Hay que distinguir dos ideas simultáneas:

```text
duración de almacenamiento estática
→ vive toda la ejecución

linkage interno
→ el nombre solo se usa en esta unidad
```

### 8.5 Funciones auxiliares privadas

En `app.cpp` son privadas:

- `clear_serial_input()`.
- `perform_tare()`.
- `process_serial_commands()`.
- `update_weight_measurement()`.
- `print_weight_periodically()`.

La interfaz pública solo expone:

- `app_init()`.
- `app_update()`.

Reducir la superficie pública evita que otros módulos dependan de detalles que
podrían cambiar.

### 8.6 `static const` en `config.h`

Las constantes se definen así:

```cpp
static const uint8_t TARE_BUTTON_PIN = 4U;
```

Como la cabecera se inserta en varias unidades, el `static` evita una única
definición externa duplicada: cada unidad obtiene su propia entidad con linkage
interno.

En estas constantes pequeñas, el compilador puede sustituir directamente el
valor y no materializar copias en memoria. Sin embargo, conceptualmente el
diseño de la cabecera permite una definición por unidad que la incluya.

Más adelante podríamos estudiar alternativas como:

- `extern` más una definición en un `.cpp`.
- `constexpr`.
- Constantes `inline` en C++ moderno.

No necesitamos cambiarlas para comprender el estado histórico de `v0.2`.

---

## 9. Ficha 1 — Documentar el hito `v0.1`

### 9.1 Commit

```text
d237143 — Update project seed after v0.1 milestone
```

### 9.2 Qué cambia

Solo cambia `docs/project-seed.md`. El firmware ejecutable sigue siendo el del
tag `v0.1-minimal-functional`.

### 9.3 Por qué forma parte de la lección

Un commit documental puede fijar:

- Qué se validó.
- Qué decisiones estaban vigentes.
- Qué limitaciones se conocían.
- Qué etapa se planeaba después.

No todos los commits de una evolución modifican el binario. Separar documentación
y código ayuda a leer el historial con precisión.

### 9.4 Punto de partida arquitectónico

El documento confirma la transición desde:

```text
producto mínimo validado
```

hacia:

```text
separación de responsabilidades
```

---

## 10. Ficha 2 — Extraer la configuración

### 10.1 Commit

```text
61d3315 — Extract project configuration constants
```

### 10.2 Cambio esencial

Las constantes salen de `main.cpp` y pasan a:

```text
src/config.h
```

`main.cpp` incorpora:

```cpp
#include "config.h"
```

### 10.3 Qué agrupa `config.h`

La cabecera organiza valores por categorías:

- Conexiones del HX711.
- Pin del pulsador.
- Pines de LED.
- Número de muestras.
- Periodos.
- Factor de calibración.
- Umbrales.
- Histéresis.

### 10.4 Configuración de compilación

Cambiar uno de esos valores exige volver a compilar y cargar el firmware. Por
tanto, todavía no es configuración persistente ni editable por el usuario.

El nombre `config` describe su papel arquitectónico, no implica EEPROM.

### 10.5 Sufijos de literales

El commit utiliza ejemplos como:

```cpp
2U
40UL
45.589332F
```

- `U` indica literal entero sin signo.
- `UL` indica `unsigned long`.
- `F` indica `float` en vez de `double`.

Los valores no cambian; se hace más explícita su categoría de tipo.

### 10.6 Ventaja y coste

Ventaja:

```text
los valores compartidos tienen una ubicación reconocible
```

Coste:

```text
config.h pasa a ser una dependencia de varios módulos
```

Una cabecera de configuración demasiado grande puede convertirse en un punto de
acoplamiento. En esta etapa sigue siendo pequeña y coherente.

---

## 11. Ficha 3 — Extraer `level_indicator`

### 11.1 Commit

```text
e1f23d0 — Extract level indicator module
```

### 11.2 Archivos nuevos

```text
src/level_indicator.h
src/level_indicator.cpp
```

### 11.3 Interfaz pública

La cabecera expone cuatro operaciones:

```cpp
void level_indicator_init(void);
void level_indicator_reset(void);
void level_indicator_update(float weight_grams);
const char *level_indicator_get_state_name(void);
```

Estas operaciones describen qué puede pedir la aplicación sin revelar cómo se
implementa la histéresis.

### 11.4 Elementos que quedan ocultos

No aparecen en la cabecera:

- `level_state_t`.
- `current_level`.
- `set_level_leds()`.

Por tanto, el resto del programa no puede depender directamente de esos nombres.

### 11.5 Ocultar el tipo del estado

La aplicación necesita imprimir el nombre del nivel, pero no necesita manipular
la enumeración. Por eso solicita:

```cpp
level_indicator_get_state_name()
```

Este diseño reduce información pública, aunque devolver texto no será la única
alternativa posible. Se podría exponer una enumeración pública si otros módulos
necesitasen tomar decisiones con ella.

### 11.6 Inicialización explícita

`level_indicator_init()`:

1. Configura los tres pines como salidas.
2. Llama a `level_indicator_reset()`.
3. Deja el estado como desconocido y los LED apagados.

El módulo posee su propia secuencia de inicialización. La aplicación no necesita
conocer qué pines deben configurarse.

### 11.7 Misma máquina de estados

La lógica de umbrales, histéresis y saltos directos se conserva. Cambian los
nombres de las llamadas externas:

| Antes en `main.cpp` | Después |
| --- | --- |
| `update_level_indicator(weight)` | `level_indicator_update(weight)` |
| `set_level_leds(LEVEL_UNKNOWN)` | `level_indicator_reset()` |
| `level_to_string(current_level)` | `level_indicator_get_state_name()` |

### 11.8 Propiedad del estado

La frase correcta es:

```text
level_indicator posee current_level
```

No significa propiedad dinámica ni liberación de memoria. Significa que el
módulo es el único responsable de leerlo y modificarlo directamente.

---

## 12. Ficha 4 — Extraer `button`

### 12.1 Commit

```text
e1dd6d2 — Extract reusable button module
```

### 12.2 De variables sueltas a una estructura

Antes existían variables independientes para un único pulsador:

```text
last_raw_button_state
stable_button_state
last_button_change_ms
```

Ahora se agrupan con su configuración:

```cpp
typedef struct
{
    uint8_t pin;
    bool last_raw_state;
    bool stable_state;
    uint32_t last_change_ms;
    uint32_t debounce_ms;
} button_t;
```

Una instancia contiene todo el estado necesario para un pulsador.

### 12.3 `struct`

Una estructura define un tipo compuesto. Sus campos pueden tener tipos
diferentes, pero describen una misma entidad lógica.

```cpp
static button_t tare_button;
```

define una instancia concreta llamada `tare_button`.

El sufijo `_t` es una convención frecuente para nombres de tipo; el lenguaje no
le asigna un comportamiento especial.

### 12.4 Reutilización real

El módulo no contiene el nombre `tare`. Solo conoce botones.

La aplicación decide:

```cpp
button_init(&tare_button, TARE_BUTTON_PIN, BUTTON_DEBOUNCE_MS);
```

Otra aplicación podría crear:

```cpp
button_t start_button;
button_t stop_button;
```

y usar el mismo algoritmo con estados independientes.

### 12.5 La dirección con `&`

En:

```cpp
&tare_button
```

el operador `&` obtiene la dirección de la instancia. La función recibe un
puntero:

```cpp
button_t *button
```

Esto permite modificar la instancia original. Si recibiese una copia por valor,
los cambios del antirrebote desaparecerían al volver.

### 12.6 `*` en la declaración del parámetro

En:

```cpp
button_t *button
```

el asterisco indica que `button` es un puntero a `button_t`.

No significa aquí multiplicación ni desreferencia. El significado depende del
contexto sintáctico.

### 12.7 Acceso con `->`

Dentro de la función aparece:

```cpp
button->pin
```

Es una forma abreviada de:

```cpp
(*button).pin
```

Primero se accede al objeto apuntado y después a su campo.

### 12.8 Comprobación de puntero nulo

El módulo comprueba:

```cpp
if (button == nullptr)
{
    return;
}
```

`nullptr` representa un puntero nulo en C++. Evita desreferenciar una dirección
que no designa una instancia válida.

La comprobación no puede verificar cualquier dirección arbitraria incorrecta;
solo cubre el caso nulo.

### 12.9 Inicialización desde el hardware

Después de `pinMode`, se lee el nivel real:

```cpp
const bool initial_state = digitalRead(pin);
```

Así los campos bruto y estable comienzan coherentes con el pin. No se supone
forzosamente que el botón esté liberado.

### 12.10 Tipo de tiempo

El módulo usa `uint32_t` para tiempos. En el ATmega328P, el `unsigned long` usado
por `millis()` también tiene 32 bits, por lo que la aritmética modular esperada
se conserva.

La conversión entre ambos tipos es válida en esta plataforma histórica. Al
portar el código habría que revisar tamaños y API.

---

## 13. Ficha 5 — El merge intermedio

### 13.1 Commit

```text
0f2f5a6 — Merge pull request #1 from .../separation-of-responsabilities
```

### 13.2 Dos padres

Un commit normal suele tener un padre. Este merge tiene dos:

```text
e1f23d0
e1dd6d2
```

Conceptualmente registra la incorporación del trabajo del pulsador a la línea
principal de la refactorización.

### 13.3 El merge no añade otra copia del módulo

El historial contiene un nodo de integración, no una ejecución especial en el
firmware. Una vez construido el árbol resultante, Git compila igual que en
cualquier otro commit.

### 13.4 Historia frente a contenido

Dos commits pueden tener árboles de archivos iguales y, aun así, identificadores
e historia distintos. El merge conserva información sobre cómo se integró el
trabajo.

### 13.5 El nombre histórico contiene una errata

La rama registrada usa `responsabilities`; la forma inglesa correcta sería
`responsibilities`. No debemos cambiar un identificador histórico para ocultar
la errata. Podemos explicarla y usar nombres correctos en trabajo nuevo.

---

## 14. Ficha 6 — Extraer `scale` y encapsular Bogde

### 14.1 Commit

```text
18ba555 — Extract scale module and encapsulate Bogde HX711
```

### 14.2 Frontera de dependencia

Antes, `main.cpp` incluía:

```cpp
#include <HX711.h>
```

y poseía:

```cpp
HX711 scale;
```

Después, solo `scale.cpp` conoce esos detalles:

```cpp
#include <HX711.h>
static HX711 hx711;
```

`app.cpp` utiliza una interfaz propia:

```cpp
scale_init();
scale_tare();
scale_read_weight(...);
scale_get_offset();
scale_get_calibration_factor();
```

### 14.3 Encapsular no elimina la dependencia

El proyecto sigue dependiendo de Bogde. La diferencia es que la dependencia
queda localizada.

```text
antes:
coordinación de aplicación → API concreta de Bogde

después:
coordinación de aplicación → API propia de scale
scale → API concreta de Bogde
```

Esto prepara el futuro driver propio, pero todavía no lo implementa.

### 14.4 Interfaz procedural sobre una clase

Bogde presenta una clase C++ con métodos. `scale` ofrece funciones de estilo
procedural.

La aplicación ya no necesita comprender:

- Qué clase concreta representa el convertidor.
- Cómo se llama `get_units()`.
- Qué orden usa `begin()`.
- Qué método obtiene el offset.

### 14.5 Inicialización

`scale_init()` agrupa:

1. Asignar los pines al objeto.
2. Esperar hasta dos segundos.
3. Devolver `false` si no está listo.
4. Aplicar el factor de calibración.
5. Devolver `true` si se inicializó.

El valor booleano comunica éxito o fallo sin imprimir mensajes. La aplicación
decide qué mostrar y qué política aplicar.

### 14.6 Parámetro de salida

La interfaz de lectura es:

```cpp
bool scale_read_weight(float *weight_grams);
```

Necesita comunicar dos resultados:

- Si había una medida nueva.
- Cuál era la masa.

El `bool` comunica disponibilidad. El valor se escribe a través del puntero solo
cuando la operación tiene éxito.

Llamada:

```cpp
float weight_grams = 0.0F;

if (!scale_read_weight(&weight_grams))
{
    return;
}
```

### 14.7 Desreferencia para escribir

Dentro de `scale.cpp`:

```cpp
*weight_grams = hx711.get_units(WEIGHT_SAMPLES);
```

Aquí `*` sí es el operador de desreferencia. Accede al objeto situado en la
dirección recibida y escribe el resultado en la variable de `app.cpp`.

### 14.8 Contrato de la función

Podemos expresarlo así:

| Situación | Retorno | Contenido de salida |
| --- | --- | --- |
| Puntero nulo | `false` | No se escribe |
| HX711 no listo | `false` | No se escribe |
| Medida disponible | `true` | Nueva masa en gramos |

Esta tabla es parte conceptual de la interfaz aunque C++ no la imponga por sí
solo.

### 14.9 No bloqueo parcial

La función consulta `is_ready()` antes de `get_units()`. Así no espera
deliberadamente a una conversión que todavía no está lista.

Sin embargo:

- `scale_init()` puede esperar hasta dos segundos.
- `scale_tare()` toma varias muestras y puede bloquear.
- La biblioteca sigue realizando la lectura síncrona cuando hay dato.

No debemos describir todo el módulo como completamente no bloqueante.

### 14.10 Punto de sustitución

En una versión futura podremos mantener la API de `scale` y cambiar su
implementación:

```text
Bogde/HX711
→ driver HX711 propio
```

Si el contrato se conserva, `app.cpp` necesita pocos o ningún cambio. Esta es
una consecuencia práctica de la frontera.

---

## 15. Ficha 7 — Extraer la aplicación

### 15.1 Commit

```text
037e714 — Extract application coordination module
```

### 15.2 `main.cpp` mínimo

El archivo final contiene esencialmente:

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

Su responsabilidad es adaptar los puntos de entrada de Arduino a nuestra
aplicación.

### 15.3 `app.h`

La interfaz pública contiene solo:

```cpp
void app_init(void);
void app_update(void);
```

La aplicación completa puede arrancarse y actualizarse sin exponer sus tareas
internas.

### 15.4 `app.cpp` como coordinador

`app.cpp` decide el orden y la política:

- Inicia la consola.
- Inicializa pulsador, indicador y báscula.
- Decide qué hacer si el HX711 falla.
- Ejecuta la tara automática.
- Interpreta el botón y los comandos.
- Pide medidas.
- Envía la masa al indicador.
- Imprime periódicamente.

No implementa directamente el antirrebote, la histéresis ni la API de Bogde.

### 15.5 Orquestación frente a trabajo especializado

Podemos distinguir:

```text
app:
qué debe ocurrir y en qué orden

módulos especializados:
cómo se realiza cada responsabilidad
```

La frontera nunca es absolutamente perfecta. `app.cpp` todavía contiene acceso
directo a `Serial` y `delay()`. Versiones posteriores extraerán más dependencias.

### 15.6 Estado privado de aplicación

`app.cpp` posee:

```cpp
static float latest_weight_grams = 0.0F;
static bool measurement_available = false;
static button_t tare_button;
static unsigned long last_print_ms = 0;
```

Ese estado pertenece a la coordinación:

- Última medida válida.
- Validez de la medida.
- Instancia del pulsador de tara.
- Temporización de impresión.

Otros módulos no lo modifican directamente.

### 15.7 El orden de `app_update()`

Cada iteración ejecuta:

```text
1. procesar comando serie
2. comprobar pulsación de tara
3. intentar una medida
4. imprimir si toca
```

El orden forma parte del comportamiento. Mover funciones entre archivos no debe
cambiarlo accidentalmente.

### 15.8 Funciones internas

Las tareas auxiliares conservan nombres privados mediante `static`. Esto permite
leer `app_update()` como un resumen sin permitir que otros archivos llamen a
pasos internos fuera de contexto.

---

## 16. Ficha 8 — Cerrar el hito `v0.2`

### 16.1 Commit y tag

```text
e2941cd — Update project seed after structured refactor
v0.2-structured-bogde
```

### 16.2 Cambio ejecutable

El commit final solo modifica documentación. El árbol de código ya había quedado
estable en `037e714`.

### 16.3 Significado del tag

El tag permite recuperar exactamente el hito:

```bash
git switch --detach v0.2-structured-bogde
```

El modo detached es apropiado para inspeccionar o compilar. Para experimentar y
guardar cambios se crea una rama desde el tag.

### 16.4 Qué afirma el nombre

```text
structured
→ responsabilidades repartidas mediante interfaces

bogde
→ la capa de medida aún usa la biblioteca externa
```

El nombre evita confundir esta etapa con el driver propio que llegará después.

---

## 17. Recorrido completo de ejecución

### 17.1 Arranque del microcontrolador

El core Arduino termina llamando a `setup()` una vez. `main.cpp` delega en:

```cpp
app_init();
```

### 17.2 Inicialización de la aplicación

El recorrido es:

```text
app_init
├── Serial.begin
├── button_init
│   ├── pinMode INPUT_PULLUP
│   ├── digitalRead
│   └── guardar estado y tiempo iniciales
├── level_indicator_init
│   ├── configurar tres salidas
│   └── level_indicator_reset
├── scale_init
│   ├── hx711.begin
│   ├── wait_ready_timeout
│   └── hx711.set_scale
├── delay de preparación
└── perform_tare
    ├── scale_tare
    ├── invalidar medida
    └── level_indicator_reset
```

### 17.3 Iteración normal

Arduino llama repetidamente a `loop()`, que delega en `app_update()`.

```text
app_update
├── process_serial_commands
├── button_was_pressed
├── update_weight_measurement
└── print_weight_periodically
```

### 17.4 Medida disponible

```text
app crea weight_grams local
→ pasa su dirección a scale_read_weight
→ scale comprueba is_ready
→ Bogde obtiene unidades
→ scale escribe mediante el puntero
→ app copia a latest_weight_grams
→ app marca measurement_available
→ level_indicator actualiza estado y LED
```

### 17.5 Medida no disponible

Si el HX711 no está listo:

```text
scale_read_weight devuelve false
→ update_weight_measurement retorna
→ la última medida válida no se sobrescribe
```

La no disponibilidad no se representa como una masa cero. Cero podría ser una
medida perfectamente válida después de tara.

### 17.6 Pulsación

Cuando el nivel se mantiene bajo durante el debounce:

```text
button_was_pressed devuelve true una vez
→ app llama a perform_tare
→ scale recalcula offset
→ app invalida última medida
→ indicador vuelve a UNKNOWN
```

El evento y su consecuencia están separados.

---

## 18. Propiedad de datos y estado

### 18.1 Tabla de estado

- `scale.cpp` posee el objeto `HX711 hx711` y es el único que lo observa
  directamente.
- `level_indicator.cpp` posee `current_level`; el exterior solo obtiene su
  nombre textual.
- `app.cpp` conserva la instancia `tare_button`; `button.cpp` modifica sus
  campos mediante el puntero recibido.
- `app.cpp` posee `latest_weight_grams`, `measurement_available` y
  `last_print_ms`.
- `config.h` define constantes visibles en las unidades que incluyen la
  cabecera.

### 18.2 Dos modelos distintos

`scale` guarda internamente una única instancia privada del HX711. Su API no
recibe un identificador de báscula. El módulo representa una sola báscula.

`button`, en cambio, recibe un `button_t *`. El estado pertenece a cada instancia
y el mismo código puede operar con varias.

Ambos modelos son válidos para sus necesidades históricas:

```text
scale:
singleton de módulo, simple para un único sensor

button:
instancias explícitas, reutilizable para varios pines
```

### 18.3 Posible evolución

Si el producto necesitase dos básculas, la interfaz actual de `scale` sería
insuficiente o ambigua. Podría evolucionar hacia un contexto por instancia,
parecido a `button_t`.

No debemos generalizar antes de necesitarlo, pero sí reconocer la decisión.

---

## 19. Punteros introducidos por la arquitectura

### 19.1 Por qué aparecen ahora

En el monolito, una función podía modificar directamente variables globales. Al
crear módulos reutilizables necesitamos pasar explícitamente qué dato se va a
leer o modificar.

Los punteros de esta lección no se usan para reservar memoria dinámica. Se usan
para compartir acceso a objetos existentes.

### 19.2 Mapa de sintaxis

| Expresión | Significado en este contexto |
| --- | --- |
| `button_t tare_button;` | Crea una instancia |
| `&tare_button` | Obtiene su dirección |
| `button_t *button` | Declara un puntero a `button_t` |
| `button->pin` | Accede a un campo a través del puntero |
| `float *weight_grams` | Declara puntero a `float` |
| `&weight_grams` | Obtiene dirección del `float` local |
| `*weight_grams = value` | Escribe en el `float` apuntado |
| `button == nullptr` | Comprueba si el puntero es nulo |

### 19.3 Duración de la variable local de masa

`weight_grams` existe mientras se ejecuta `update_weight_measurement()`. Su
dirección es válida durante la llamada síncrona a `scale_read_weight()`.

`scale` no guarda el puntero para usarlo más tarde. Si lo hiciese después de que
la función local terminase, aparecería un puntero colgante.

### 19.4 Mutabilidad

Los parámetros no llevan `const` porque las funciones modifican el objeto
apuntado:

- `button_init()` rellena campos.
- `button_was_pressed()` actualiza el debounce.
- `scale_read_weight()` escribe el resultado.

Si una función solo necesitase leer un `button_t`, podría recibir un puntero a
`const button_t`.

### 19.5 No hay memoria dinámica

No aparecen:

```cpp
new
delete
malloc
free
```

Todas las instancias tienen almacenamiento automático o estático. Esto mantiene
el uso de memoria predecible en el ATmega328P.

---

## 20. ¿Cómo sabemos que el comportamiento se conserva?

### 20.1 Intención no es demostración

Los mensajes de commit describen una extracción, pero no garantizan por sí solos
equivalencia.

### 20.2 Evidencias disponibles

Podemos reunir:

1. Comparación de constantes antes y después.
2. Comparación de algoritmos movidos.
3. Revisión del orden de inicialización.
4. Revisión del orden de tareas en el bucle.
5. Compilación satisfactoria.
6. Tamaño de memoria comparable.
7. Pruebas físicas con los mismos estímulos.
8. Salida serie y LED esperados.

### 20.3 Qué demuestra compilar

Compilar demuestra, entre otras cosas:

- Que las declaraciones son utilizables.
- Que las definiciones necesarias se enlazan.
- Que no hay ciertos errores de tipo o sintaxis.

No demuestra que la histéresis sea correcta ni que el botón físico funcione.

### 20.4 Qué demuestra una prueba física

Una prueba física puede confirmar escenarios observados, pero no todos los
posibles estados y transiciones. Además, puede mezclar fallos de software,
cableado y mecánica.

### 20.5 Ausencia de tests automáticos

`v0.2` todavía no incorpora tests nativos. Por tanto, la afirmación de
equivalencia se apoya en revisión, compilación y validación manual, no en una
prueba formal exhaustiva.

Esta limitación será uno de los motivos para introducir tests más adelante.

### 20.6 Pequeñas diferencias estructurales permitidas

La refactorización cambia:

- Nombres de funciones internas.
- Lugares donde reside el estado.
- Fronteras de llamada.
- Tipos de tiempo explícitos en `button_t`.
- Sufijos de constantes.

En la plataforma objetivo, estas decisiones pretenden conservar el resultado
observable. Aun así, son puntos que deben revisarse, no ignorarse.

### 20.7 Prueba de regresión manual mínima

Una tabla útil sería:

| Escenario | Resultado esperado |
| --- | --- |
| Arranque sin HX711 | Mensaje de error y espera |
| Arranque con HX711 | Tara automática tras tres segundos |
| Carga baja | LED LOW |
| Cruce ascendente de 520 g | Paso a MEDIUM |
| Zona de histéresis | Mantener estado anterior |
| Cruce ascendente de 1020 g | Paso a HIGH |
| Comando `t` | Nueva tara e indicador apagado hasta nueva medida |
| Pulsación estable | Una tara por pulsación |
| Rebote rápido | No generar varias taras |

---

## 21. Costes y beneficios de la modularización

### 21.1 Beneficios

- Menos motivos de cambio por archivo.
- Estado interno localizado.
- Dependencia de Bogde concentrada.
- `main.cpp` fácil de entender.
- Algoritmo de botón reutilizable.
- Interfaz de nivel pequeña.
- Camino preparado para sustituciones futuras.
- Errores de dependencia más visibles.

### 21.2 Costes

- Más archivos que navegar.
- Necesidad de comprender cabeceras y enlazado.
- Más nombres de interfaz.
- Posible sobrearquitectura si las fronteras se eligen mal.
- Posibles copias conceptuales de constantes definidas en cabecera.
- Llamadas adicionales, aunque el compilador puede optimizar algunas.

### 21.3 Modular no significa orientado a objetos

La arquitectura usa principalmente:

- Funciones libres.
- `struct`.
- `enum`.
- Estado estático de módulo.

Solo Bogde expone una clase. Modularidad no exige herencia, clases propias ni
patrones complejos.

### 21.4 Modular no significa archivos diminutos

`level_indicator.cpp` sigue siendo relativamente largo porque contiene una
máquina de estados cohesiva. Dividir cada función en un archivo empeoraría la
navegación sin crear responsabilidades útiles.

---

## 22. Limitaciones que permanecen en `v0.2`

### 22.1 Calibración fija

El factor sigue compilado en `config.h`. No puede cambiarse en ejecución ni se
guarda en EEPROM.

### 22.2 Tara no persistente

El offset se pierde al apagar. El arranque realiza tara automática y supone que
la plataforma está en la condición correcta.

### 22.3 Bloqueos

Persisten:

- Espera de hasta dos segundos al detectar HX711.
- `delay(3000)` antes de tara.
- Muestreo bloqueante durante tara.
- Bucle infinito de error.

### 22.4 Dependencias de Arduino

`app`, `button`, `level_indicator`, `scale` y `main` incluyen o usan Arduino.
Todavía no existe una HAL del proyecto.

### 22.5 Dependencia de Bogde

Está encapsulada, pero sigue siendo necesaria para construir `scale.cpp`.

### 22.6 Consola acoplada

`app.cpp` usa directamente el objeto global `Serial`. No existe todavía una
interfaz de consola intercambiable.

### 22.7 Textos y SRAM

Los literales de `Serial` aún no usan `F()`. En AVR pueden consumir SRAM. El
problema será especialmente visible al crecer la calibración interactiva.

### 22.8 Sin tests nativos

Los módulos son una condición útil para probar por separado, pero todavía no
existe infraestructura de tests.

### 22.9 `config.h` centralizado

La configuración es cómoda, aunque todos los consumidores conocen la misma
cabecera. En sistemas mayores podría dividirse por dominio o inyectarse por
interfaces.

---

## 23. La conexión con `v0.3`

La siguiente etapa necesita:

- Cambiar el factor en ejecución.
- Validarlo.
- Guardarlo en EEPROM.
- Recuperarlo al arrancar.
- Guiar una calibración por consola.
- Cancelar mediante pulsador.
- Señalizar progreso y resultado.

La arquitectura de `v0.2` permite colocar cada cambio donde corresponde:

```text
factor y lectura
→ scale

flujo y política
→ app

entrada física
→ button

señalización
→ módulos de indicador

valor por defecto y direcciones
→ configuración/almacenamiento
```

Sin la refactorización, todas esas funciones volverían a crecer dentro de
`main.cpp`.

---

## 24. Práctica guiada con Git

### 24.1 Inspeccionar el tag inicial

```bash
git switch --detach v0.1-minimal-functional
```

Abrir `src/main.cpp` y localizar las cinco responsabilidades que después se
extraerán.

### 24.2 Recorrer los commits

```bash
git show --stat 61d3315
git show --stat e1f23d0
git show --stat e1dd6d2
git show --stat 0f2f5a6
git show --stat 18ba555
git show --stat 037e714
```

Después usar:

```bash
git diff <commit-anterior>..<commit-nuevo> -- src
```

### 24.3 Dibujar dependencias

Para cada `.cpp`, anotar:

- Cabeceras incluidas.
- Funciones públicas llamadas.
- Estado propio.
- Dependencia Arduino o Bogde.

### 24.4 Compilar el hito

```bash
git switch --detach v0.2-structured-bogde
pio run
```

Registrar flash y SRAM. Volver después a la rama de estudio:

```bash
git switch lesson/03-modular-architecture
```

El nombre será el que hayas dado realmente a tu rama.

### 24.5 No editar en detached HEAD sin intención

Se pueden hacer cambios en detached HEAD, pero un commit nuevo no pertenecerá a
una rama hasta que creemos una referencia. Para experimentar de forma duradera:

```bash
git switch -c experiment/v02-module-change v0.2-structured-bogde
```

---

## 25. Diagnóstico de errores frecuentes

### 25.1 `was not declared in this scope`

Comprobar:

- Que se incluyó la cabecera correcta.
- Que la declaración aparece antes del uso tras el preprocesado.
- Que el nombre coincide exactamente.
- Que no se confundió función pública con auxiliar `static`.

### 25.2 `undefined reference`

Comprobar:

- Que existe una definición.
- Que el `.cpp` forma parte del build.
- Que firma, tipos y namespace coinciden.
- Que no se declaró una función y se definió otra distinta.

### 25.3 `multiple definition`

Posibles causas:

- Definir una función no `inline` en una cabecera incluida varias veces.
- Incluir un `.cpp`.
- Definir una variable externa en varias unidades.
- Compilar dos copias del mismo código.

### 25.4 Tipo incompleto o desconocido

Si no se reconoce `button_t`, comprobar que `button.h` se incluyó. Si la propia
cabecera usa `uint8_t` o `bool`, debe incluir las cabeceras que los declaran.

### 25.5 Pulsador no conserva estado

Comprobar que se pasa la dirección de la instancia original:

```cpp
button_was_pressed(&tare_button)
```

y que no se crea una instancia local nueva en cada iteración.

### 25.6 La masa no se actualiza

Comprobar el contrato de `scale_read_weight()`:

- Puntero no nulo.
- HX711 listo.
- Retorno `true` antes de usar el resultado.

### 25.7 Cambiar `config.h` recompila muchos archivos

Es esperado: una cabecera compartida forma parte de varias unidades de
traducción. Al cambiarla, sus consumidores deben recompilarse.

### 25.8 El editor no encuentra `HX711.h`

La dependencia sigue declarada en `platformio.ini`. Ejecutar el proyecto en el
entorno correcto y revisar que PlatformIO resolvió `bogde/HX711`.

---

## 26. Ideas incorrectas que debemos evitar

### 26.1 «Un `.h` se ejecuta antes que un `.cpp`»

No. La cabecera se incorpora durante el preprocesado. No es una fase de
ejecución del firmware.

### 26.2 «`#include` importa el archivo como Python»

La intuición puede ayudar al principio, pero el mecanismo es diferente:
principalmente inclusión textual y posterior compilación/enlazado.

### 26.3 «Cada `.h` tiene que tener un `.cpp`»

No. `config.h` no tiene `config.cpp`. Tampoco toda implementación necesita una
pareja exacta si el diseño no la requiere.

### 26.4 «`static` significa constante»

No. `static` y `const` responden a preguntas distintas. Una variable puede ser
estática y modificable, como `current_level`.

### 26.5 «`static` guarda automáticamente algo en EEPROM»

No. Su estado se pierde al cortar alimentación. EEPROM requiere operaciones de
almacenamiento explícitas.

### 26.6 «Un puntero es memoria dinámica»

No. Un puntero almacena una dirección. En esta lección apunta a instancias ya
existentes y no se reserva memoria dinámica.

### 26.7 «`nullptr` demuestra que cualquier puntero es válido»

No. Solo permite detectar el valor nulo. Un puntero no nulo también podría ser
inválido.

### 26.8 «Más archivos garantizan mejor arquitectura»

No. Las fronteras deben representar responsabilidades y contratos útiles.

### 26.9 «Encapsular Bogde elimina Bogde»

No. Localiza la dependencia y crea un punto de sustitución.

### 26.10 «Si compila, la refactorización es equivalente»

No. Compilar no valida el comportamiento.

### 26.11 «`main.cpp` ya no hace nada»

Sí cumple una responsabilidad concreta: conecta el ciclo de vida de Arduino con
la interfaz de aplicación.

### 26.12 «`app` debe implementar todos los detalles»

No. Coordina. Los detalles especializados pertenecen a sus módulos.

### 26.13 «Todas las dependencias deben apuntar a `app`»

No. La capa de aplicación depende de servicios especializados. La dirección se
diseña para que las políticas de alto nivel no conozcan más detalle del
necesario.

### 26.14 «El módulo de botón realiza la tara»

No. Detecta una pulsación. La aplicación asigna significado al evento.

---

## 27. Validación histórica y técnica

### 27.1 Historia

Comprobar:

```bash
git log --reverse --oneline \
  v0.1-minimal-functional..v0.2-structured-bogde
```

La salida debe contener los ocho commits de la referencia histórica.

### 27.2 Árbol final

```bash
git ls-tree -r --name-only v0.2-structured-bogde
```

Debe mostrar los diez archivos bajo `src/` documentados en esta lección.

### 27.3 Fuente anotada

Al retirar exclusivamente comentarios educativos y espacio no significativo,
las sentencias de `annotated-source/` deben corresponder al tag.

### 27.4 Compilación

La comprobación definitiva de AVR se realiza con el entorno histórico de
PlatformIO:

```bash
pio run
```

### 27.5 Hardware

Repetir al menos:

- Arranque correcto.
- Error sin HX711.
- Tara automática.
- Tara física.
- Tara serie.
- Tres niveles.
- Histéresis ascendente y descendente.

---

## 28. Criterio para terminar la lección

Podemos considerar terminada la Lección 03 cuando seamos capaces de:

### 28.1 Explicar la arquitectura sin mirar

Dibujar:

```text
main → app → button / scale / level_indicator
scale → Bogde/HX711
```

y describir la responsabilidad de cada módulo.

### 28.2 Seguir una llamada

Partir de `loop()` y llegar hasta la lectura de Bogde, indicando cada cabecera,
declaración, definición y llamada atravesada.

### 28.3 Explicar construcción

Distinguir:

- Preprocesado.
- Unidad de traducción.
- Compilación.
- Archivo objeto.
- Enlazado.

### 28.4 Explicar visibilidad

Justificar por qué `hx711`, `current_level` y las funciones auxiliares usan
`static` y no aparecen en las cabeceras.

### 28.5 Explicar punteros

Interpretar correctamente:

```cpp
button_init(&tare_button, ...);
button->stable_state = raw_state;
scale_read_weight(&weight_grams);
*weight_grams = ...;
```

### 28.6 Evaluar la refactorización

Nombrar beneficios, costes, evidencias de equivalencia y al menos cinco
limitaciones restantes.

---

## 29. Fuentes primarias y referencias

### Historial del proyecto

- [Commit `d237143`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/d237143b569c6dfd0d2c495d64b0b8116b6e48b6)
- [Commit `61d3315`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/61d3315332755050530a875e69038579faca399d)
- [Commit `e1f23d0`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/e1f23d08c6c88079593f8c1027d2f17a33a16c7b)
- [Commit `e1dd6d2`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/e1dd6d23a9d2ec633c94f47d8315429110740e0b)
- [Merge `0f2f5a6`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/0f2f5a6581b629595f0a84681edf6b67388dcb0a)
- [Commit `18ba555`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/18ba555b720ba1cfd599e9e59dc880bda1ab96e4)
- [Commit `037e714`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/037e714a1b27c2e134047d6a6d21c3e726a76944)
- [Commit `e2941cd`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/e2941cd95acf995e5f94f048c2e761a9b8b0eaf4)
- [Tag `v0.2-structured-bogde`](https://github.com/CycloniteRDX/load-cell-level-indicator/tree/v0.2-structured-bogde)

### Herramientas y lenguaje

- [GCC: opciones de preprocesado](https://gcc.gnu.org/onlinedocs/gcc/Preprocessor-Options.html)
- [GNU `ld`: enlazador](https://sourceware.org/binutils/docs/ld/)
- [PlatformIO: proceso de construcción](https://docs.platformio.org/en/latest/scripting/actions.html)
- [Arduino language reference](https://docs.arduino.cc/language-reference/)

Para las afirmaciones históricas, la autoridad es el commit o tag concreto. La
documentación externa puede evolucionar después de publicarse esta lección.

---

## 30. Resumen

La evolución arquitectónica fue:

```text
main.cpp monolítico
→ configuración compartida
→ indicador con estado privado
→ pulsador reutilizable por instancia
→ integración de rama
→ báscula que oculta Bogde
→ aplicación coordinadora
→ main.cpp como adaptador de Arduino
```

Los conceptos fundamentales son:

```text
.h
→ interfaz y declaraciones

.cpp
→ implementación y definiciones

#include
→ incorporación durante el preprocesado

static a nivel de archivo
→ nombre interno al módulo

puntero
→ dirección para acceder o escribir en una instancia existente

refactorización
→ mejorar estructura conservando comportamiento observable
```

`v0.2` no termina la arquitectura. Crea las primeras fronteras que permitirán
evolucionarla de forma controlada.

La Lección 04 estudiará:

```text
v0.3-persistent-calibration
```

y responderá:

```text
¿cómo convertir un factor fijo en una calibración interactiva,
validada y persistente sin romper la aplicación modular?
```

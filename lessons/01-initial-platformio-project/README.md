# Lección 01 — Proyecto inicial con PlatformIO

Esta lección estudia el primer estado real del repositorio de producción:

```text
Commit corto: e509f93
Commit completo: e509f9357ce82c4e1951f55f754d13bdd4eb753f
Mensaje: Create initial PlatformIO project for Arduino Nano
Fecha: 20 de julio de 2026
Tipo: commit raíz, sin padre
```

En esta etapa todavía no aparecen la célula de carga, el HX711, los pulsadores
ni los tres LED de nivel. El programa solo hace dos cosas visibles:

1. Hace parpadear el LED integrado del Arduino Nano.
2. Escribe mensajes por el puerto serie.

Aunque el comportamiento sea pequeño, el commit ya contiene casi todas las
capas necesarias para transformar texto escrito en C++ en señales eléctricas:

```text
código fuente
→ framework Arduino
→ plataforma Atmel AVR
→ compilador y enlazador
→ archivo de firmware
→ bootloader
→ memoria Flash del ATmega328P
→ instrucciones ejecutadas
→ registros de hardware
→ tensión en un pin
→ luz y comunicación serie
```

Por eso no estudiaremos este commit como un simple ejemplo de parpadeo. Lo
utilizaremos para construir una base precisa sobre PlatformIO, C++, Arduino,
compilación, carga y ejecución.

---

## 1. Objetivos de aprendizaje

Al terminar la lección deberías poder explicar, con tus propias palabras:

- Qué diferencia existe entre una placa Arduino Nano y su microcontrolador
  ATmega328P.
- Qué función cumplen VS Code, PlatformIO, la plataforma `atmelavr`, el
  framework Arduino y el compilador.
- Qué describe `platformio.ini`.
- Por qué `board = nanoatmega328new` no es un nombre arbitrario.
- Para qué sirven `src/`, `include/`, `lib/`, `test/`, `.pio/` y `.vscode/`.
- Qué hacen `.gitignore` y `.gitattributes`.
- Por qué `src/main.cpp` se compila como C++.
- Qué es una directiva `#include`.
- Qué son una cabecera, una declaración y una definición.
- Cómo se compone una función.
- Qué significan `void`, `setup`, `loop`, `()`, `{}`, `;` y `,`.
- Qué son un identificador, una palabra reservada, un literal y un argumento.
- Qué representan `LED_BUILTIN`, `OUTPUT`, `HIGH` y `LOW`.
- Qué hacen `pinMode()`, `digitalWrite()`, `Serial.begin()`,
  `Serial.println()` y `delay()`.
- Por qué `setup()` se ejecuta una vez y `loop()` se repite.
- Qué ocurre desde que se pulsa **Build** hasta que aparece `firmware.hex`.
- Qué ocurre desde que se pulsa **Upload** hasta que el microcontrolador
  comienza a ejecutar el programa.
- Cómo llega un mensaje desde la USART del ATmega328P hasta el monitor serie.
- Por qué el parpadeo tiene un periodo aproximado de un segundo.
- Qué partes del comportamiento pertenecen a nuestro código y cuáles están
  proporcionadas por Arduino o PlatformIO.

No es necesario memorizar todas las definiciones. El objetivo es poder seguir
el recorrido completo y saber dónde volver a consultar cada concepto.

---

## 2. Material necesario

Para la parte teórica basta con este repositorio.

Para realizar también la práctica física se necesita:

- Un Arduino Nano compatible con ATmega328P.
- Un cable USB que permita transferir datos.
- VS Code con la extensión PlatformIO IDE, o PlatformIO Core.
- El repositorio de producción `load-cell-level-indicator`.
- Un monitor serie configurado a `115200` baudios.

No se necesita hardware externo. El programa utiliza el LED incorporado en la
placa.

### 2.1 Sobre los clones de Arduino Nano

Un Nano compatible puede utilizar un conversor USB-serie diferente del de una
placa oficial. Es frecuente encontrar CH340, CP2102 o FTDI, según la placa.

Esto puede cambiar:

- El controlador que necesita el sistema operativo.
- El nombre que aparece en Windows, por ejemplo `COM4`.
- El procedimiento automático de detección del puerto.

No cambia necesariamente el ATmega328P ni la lógica del programa.

También existen placas que todavía utilizan el bootloader antiguo. Si el
firmware compila pero la carga falla repetidamente, la elección entre
`nanoatmega328new` y la variante de bootloader antiguo es una de las primeras
cosas que debemos comprobar.

---

## 3. Cómo estudiar esta lección

La lección tiene cuatro capas.

### 3.1 Primera lectura: comportamiento

Lee primero los apartados 4, 5 y 6.

El objetivo es comprender:

```text
qué contiene el commit
+
qué hace el programa
```

### 3.2 Segunda lectura: lenguaje

Estudia después los apartados 7 a 12.

Aquí analizaremos la sintaxis y cada línea de `main.cpp`.

### 3.3 Tercera lectura: implementación

Continúa con los apartados 13 a 18.

Seguiremos el recorrido por el core Arduino, la compilación, el bootloader y
el hardware.

### 3.4 Práctica activa

Finalmente:

1. Abre [`exercises.md`](exercises.md).
2. Escribe tus respuestas sin mirar las soluciones.
3. Realiza los experimentos que requieran hardware.
4. Compara después con [`solutions.md`](solutions.md).
5. Revisa la fuente de
   [`annotated-source/main.cpp`](annotated-source/main.cpp).

Una lectura pasiva puede producir sensación de familiaridad. Predecir,
modificar, ejecutar y explicar comprueba si el modelo mental es correcto.

---

## 4. Contexto histórico del commit

### 4.1 Es el primer commit

`e509f93` es un commit raíz.

Eso significa que no tiene un commit padre. No describe una modificación de
una versión anterior guardada en Git; crea el primer estado registrado del
proyecto.

Podemos comprobarlo con:

```bash
git rev-list --parents -n 1 e509f93
```

El resultado contiene únicamente el identificador del propio commit. En un
commit normal aparecería también el identificador de su padre.

### 4.2 Qué significa que Git muestre `/dev/null`

Al ejecutar:

```bash
git show e509f93
```

Git compara cada archivo nuevo con:

```text
/dev/null
```

En este contexto representa la ausencia anterior del archivo. No significa
que el proyecto tuviese realmente un archivo llamado `/dev/null`.

### 4.3 Qué demuestra este commit

El objetivo de esta etapa no era medir peso. Era verificar la infraestructura
más básica:

```text
VS Code y PlatformIO reconocen el proyecto
→ el código compila para el Nano
→ el firmware se puede cargar
→ el ATmega328P ejecuta el programa
→ el LED y la comunicación serie funcionan
```

Esta comprobación reduce riesgos antes de añadir el HX711.

Si el siguiente experimento no funcionase, podríamos separar dos preguntas:

```text
¿falla el entorno básico?
```

y:

```text
¿falla la integración del HX711?
```

---

## 5. Contenido exacto del commit

El commit añade ocho archivos:

| Archivo | Procedencia | Función |
| --- | --- | --- |
| `.gitattributes` | Configuración de Git | Normalizar archivos de texto |
| `.gitignore` | Configuración de Git | Excluir archivos generados o locales |
| `.vscode/extensions.json` | Configuración de VS Code | Recomendar PlatformIO IDE |
| `include/README` | Plantilla de PlatformIO | Explicar la carpeta de cabeceras |
| `lib/README` | Plantilla de PlatformIO | Explicar las bibliotecas privadas |
| `platformio.ini` | Configuración del proyecto | Seleccionar plataforma, placa y framework |
| `src/main.cpp` | Código del proyecto | Parpadear y escribir por serie |
| `test/README` | Plantilla de PlatformIO | Explicar la carpeta de pruebas |

La estructura visible queda así:

```text
load-cell-level-indicator/
├── .gitattributes
├── .gitignore
├── .vscode/
│   └── extensions.json
├── include/
│   └── README
├── lib/
│   └── README
├── src/
│   └── main.cpp
├── test/
│   └── README
└── platformio.ini
```

### 5.1 Archivos visibles y archivos ocultos

En Windows, el Explorador puede ocultar algunos archivos que comienzan por
punto o extensiones conocidas. En VS Code normalmente sí aparecen.

Los nombres:

```text
.gitignore
.gitattributes
.vscode
```

no indican que sean secretos. El punto inicial es una convención frecuente en
sistemas Unix para tratar un archivo o directorio como oculto.

### 5.2 `.git/` no forma parte del commit

El repositorio local posee además un directorio:

```text
.git/
```

Contiene objetos, referencias, ramas y metadatos de Git.

Git no versiona `.git/` dentro de sí mismo. Por eso no aparece en el árbol del
commit aunque sea imprescindible para que la carpeta sea un repositorio.

### 5.3 Todavía no existe `.pio/` en el commit

PlatformIO crea `.pio/` al resolver dependencias y compilar.

Puede contener:

- Paquetes descargados.
- Objetos intermedios.
- Bibliotecas compiladas.
- Metadatos de construcción.
- `firmware.elf`.
- `firmware.hex`.

No aparece en el commit porque es una salida reproducible del proceso de
construcción y `.gitignore` la excluye.

---

## 6. Qué hace el programa

La fuente original es:

```cpp
#include <Arduino.h>

void setup(void)
{
    pinMode(LED_BUILTIN, OUTPUT);
    Serial.begin(115200);
    Serial.println("Program started");
}

void loop(void)
{
    digitalWrite(LED_BUILTIN, HIGH);
    Serial.println("LED on");
    delay(500);

    digitalWrite(LED_BUILTIN, LOW);
    Serial.println("LED off");
    delay(500);
}
```

Su comportamiento conceptual es:

```text
preparar el LED como salida
preparar la comunicación serie
escribir "Program started"

repetir para siempre:
    encender LED
    escribir "LED on"
    esperar aproximadamente 500 ms
    apagar LED
    escribir "LED off"
    esperar aproximadamente 500 ms
```

### 6.1 Salida esperada por el monitor serie

Después de un reinicio se espera algo semejante a:

```text
Program started
LED on
LED off
LED on
LED off
LED on
LED off
...
```

`Program started` se genera una vez por arranque.

Los otros dos mensajes se alternan indefinidamente.

### 6.2 Salida esperada en el LED

El LED integrado:

```text
encendido durante unos 500 ms
→ apagado durante unos 500 ms
→ repetir
```

El periodo idealizado es:

```text
T = 500 ms + 500 ms = 1000 ms = 1 s
```

La frecuencia aproximada es:

```text
f = 1 / T = 1 / 1 s = 1 Hz
```

Un hercio significa un ciclo completo por segundo. Un ciclo no es solamente
un cambio. Contiene una fase encendida y una fase apagada.

### 6.3 Por qué decimos “aproximadamente”

Entre los dos `delay(500)` también se ejecutan:

- Dos llamadas a `digitalWrite()`.
- Dos llamadas a `Serial.println()`.
- El código que repite `loop()`.
- Interrupciones del framework Arduino.

Por tanto, el periodo real es ligeramente superior a un segundo.

Además, la transmisión serie utiliza hardware e interrupciones. Con estos
mensajes cortos su impacto es pequeño, pero no debemos interpretar el código
como un generador de tiempo de precisión.

---

## 7. Mapa de las capas utilizadas

Los nombres que aparecen alrededor de un proyecto embebido no son sinónimos.

| Capa | Elemento utilizado | Responsabilidad |
| --- | --- | --- |
| Editor | VS Code | Editar y mostrar archivos |
| Extensión | PlatformIO IDE | Integrar tareas de PlatformIO en VS Code |
| Sistema de construcción | PlatformIO Core | Resolver configuración, paquetes y comandos |
| Plataforma de desarrollo | `atmelavr` | Integrar herramientas y placas AVR |
| Placa | `nanoatmega328new` | Aportar la configuración concreta del Nano |
| Framework | `arduino` | Proporcionar API, inicialización y bucle |
| Lenguaje | C++ | Expresar `main.cpp` |
| Toolchain | AVR-GCC | Preprocesar, compilar, ensamblar y enlazar |
| Herramienta de carga | AVRDUDE | Transferir el firmware mediante el bootloader |
| Bootloader | Programa residente en el Nano | Recibir y escribir el firmware |
| Microcontrolador | ATmega328P | Ejecutar las instrucciones |
| Placa | Arduino Nano | Añadir alimentación, reloj, USB-serie, conectores y LED |

### 7.1 VS Code no compila por sí solo

VS Code es principalmente un editor extensible.

Puede mostrar botones de compilación porque una extensión registra comandos y
tareas. En este proyecto, PlatformIO IDE conecta la interfaz de VS Code con
PlatformIO Core.

Podemos representar la relación así:

```text
usuario
→ botón de VS Code
→ extensión PlatformIO IDE
→ PlatformIO Core
→ toolchain AVR
```

### 7.2 PlatformIO no es un compilador

PlatformIO coordina herramientas, pero no traduce directamente C++ a
instrucciones AVR.

Entre otras tareas:

- Lee `platformio.ini`.
- Localiza la placa.
- Instala o selecciona paquetes.
- Construye los comandos adecuados.
- Ejecuta el compilador.
- Ejecuta el enlazador.
- Genera informes de memoria.
- Ejecuta la herramienta de carga.

El compilador utilizado para esta plataforma pertenece a la toolchain
GNU AVR.

### 7.3 `atmelavr` no es la placa

`atmelavr` representa una plataforma de desarrollo que agrupa numerosos
microcontroladores y placas AVR.

Un Arduino Uno, un Nano y otras placas AVR pueden utilizar la misma plataforma
pero configuraciones de placa diferentes.

### 7.4 Arduino no es solamente una placa

En este contexto, “Arduino” aparece con dos significados:

```text
Arduino Nano:
placa física

framework Arduino:
software que proporciona una API y un modelo de ejecución
```

El framework incluye elementos como:

- `pinMode()`.
- `digitalWrite()`.
- `delay()`.
- `millis()`.
- `Serial`.
- La función `main()` que llama a `setup()` y `loop()`.

### 7.5 ATmega328P y Arduino Nano no son lo mismo

El ATmega328P es el microcontrolador.

El Nano es una placa que añade alrededor del microcontrolador:

- Regulación y distribución de alimentación.
- Reloj de 16 MHz.
- Circuito de reset.
- Conector USB.
- Conversor USB-serie.
- Bootloader pregrabado.
- LED integrado.
- Conectores con nombres Arduino.

Nuestro programa termina ejecutándose dentro del ATmega328P, no dentro de VS
Code ni dentro del conversor USB-serie.

---

## 8. `platformio.ini`

El archivo original es:

```ini
; PlatformIO Project Configuration File
;
;   Build options: build flags, source filter
;   Upload options: custom upload port, speed and extra flags
;   Library options: dependencies, extra library storages
;   Advanced options: extra scripting
;
; Please visit documentation for the other options and examples
; https://docs.platformio.org/page/projectconf.html

[env:nanoatmega328new]
platform = atmelavr
board = nanoatmega328new
framework = arduino
monitor_speed = 115200
```

PlatformIO define `platformio.ini` como el archivo de configuración situado en
la raíz de cada proyecto. Utiliza una sintaxis de estilo INI: secciones entre
corchetes y pares `clave = valor`. Véase la
[documentación oficial de `platformio.ini`](https://docs.platformio.org/en/latest/projectconf/index.html).

### 8.1 Por qué se llama `.ini`

`INI` procede de “initialization”.

No es un programa C++ y no se ejecuta instrucción por instrucción. Es un
archivo declarativo: describe cómo debe preparar PlatformIO el entorno.

### 8.2 Comentarios con `;`

En este archivo, una línea que comienza por:

```ini
;
```

es un comentario para PlatformIO.

Los comentarios documentan la configuración, pero no modifican el firmware.

No debemos generalizar este símbolo a todos los lenguajes:

```text
platformio.ini:
; comentario

C++:
// comentario de una línea
/* comentario de bloque */
```

### 8.3 `[env:nanoatmega328new]`

La línea:

```ini
[env:nanoatmega328new]
```

abre un entorno de construcción.

La forma general es:

```ini
[env:nombre]
```

Un mismo proyecto puede definir varios entornos, por ejemplo uno para Arduino
Nano, otro para pruebas en el ordenador y otro para una placa diferente.

La [documentación de entornos de PlatformIO](https://docs.platformio.org/en/latest/projectconf/sections/env/index.html)
explica que estos entornos son utilizados por tareas de construcción, carga,
pruebas, monitorización y depuración.

El nombre situado después de `env:` identifica el entorno. No selecciona la
placa por sí mismo. La selección efectiva aparece en `board = ...`.

Podríamos haber escrito:

```ini
[env:mi_nano]
board = nanoatmega328new
```

y seguir seleccionando la misma placa.

Utilizar el mismo nombre para entorno y placa facilita reconocerlo, pero no es
una obligación.

### 8.4 `platform = atmelavr`

La línea:

```ini
platform = atmelavr
```

selecciona la plataforma de desarrollo para microcontroladores AVR de Atmel,
actualmente Microchip.

Esta plataforma aporta la integración con:

- Las definiciones de placas AVR.
- La toolchain AVR-GCC.
- El framework Arduino AVR cuando se solicita.
- AVRDUDE para la carga.
- Las reglas de construcción correspondientes.

### 8.5 `board = nanoatmega328new`

La línea:

```ini
board = nanoatmega328new
```

selecciona el manifiesto de la placa Arduino Nano con ATmega328P y bootloader
nuevo.

La [ficha oficial de PlatformIO para esta placa](https://docs.platformio.org/en/latest/boards/atmelavr/nanoatmega328new.html)
indica, entre otros datos:

| Propiedad | Valor |
| --- | ---: |
| Microcontrolador | ATmega328P |
| Frecuencia | 16 MHz |
| SRAM | 2 KiB |
| Flash disponible indicada por PlatformIO | 30 KiB |
| Framework compatible | Arduino |

El manifiesto de la placa aporta además información como:

- `mcu = atmega328p`.
- `f_cpu = 16000000L`.
- Variante de pines `eightanaloginputs`.
- Protocolo de carga.
- Velocidad de carga predeterminada.
- Límites utilizados en el informe de memoria.

Puede consultarse el
[manifiesto `nanoatmega328new.json`](https://github.com/platformio/platform-atmelavr/blob/develop/boards/nanoatmega328new.json).

#### 8.5.1 Qué significa 16 MHz

```text
16 MHz = 16 000 000 ciclos de reloj por segundo
```

La duración de un ciclo es:

```text
1 / 16 000 000 s = 62,5 ns
```

Eso no significa que todas las instrucciones duren exactamente un ciclo. Es
la base temporal con la que funciona la CPU y de la que se derivan otras
temporizaciones.

#### 8.5.2 Bootloader nuevo frente a bootloader antiguo

El bootloader es un pequeño programa ya almacenado en el microcontrolador.
Durante el arranque ofrece una ventana en la que puede recibir un firmware por
serie y escribirlo en Flash.

Seleccionar la variante correcta importa porque la herramienta de carga debe
usar parámetros compatibles con el bootloader real.

Un desacuerdo típico produce errores de sincronización:

```text
PlatformIO intenta hablar como espera el bootloader nuevo
≠
la placa responde como el bootloader antiguo
```

El código de `setup()` y `loop()` puede ser válido aunque la carga falle.

### 8.6 `framework = arduino`

La línea:

```ini
framework = arduino
```

solicita el framework Arduino compatible con la placa.

Esto hace posible escribir:

```cpp
pinMode(...);
digitalWrite(...);
delay(...);
Serial.begin(...);
```

sin implementar todavía directamente:

- Los registros GPIO.
- Timer 0.
- La USART.
- Las interrupciones asociadas.
- La inicialización general del microcontrolador.

En versiones posteriores del proyecto sustituiremos progresivamente estas
capas. En este commit se utilizan deliberadamente.

### 8.7 `monitor_speed = 115200`

La línea:

```ini
monitor_speed = 115200
```

configura la velocidad que utilizará el monitor serie de PlatformIO.

La opción está documentada como una tasa en baudios para
[`pio device monitor`](https://docs.platformio.org/en/stable/projectconf/sections/env/options/monitor/monitor_speed.html).

Debe coincidir con:

```cpp
Serial.begin(115200);
```

Si el firmware transmite a una velocidad y el monitor interpreta los bits con
otra, suelen aparecer caracteres ilegibles.

#### 8.7.1 No configura la velocidad de carga

Este es un error conceptual frecuente:

```text
monitor_speed:
velocidad de la comunicación de nuestra aplicación

upload speed:
velocidad utilizada para comunicarse con el bootloader
```

En este proyecto ambas pueden ser `115200`, pero son configuraciones con
responsabilidades diferentes. La velocidad de carga predeterminada procede
del manifiesto de la placa, no de `monitor_speed`.

### 8.8 La dependencia no está fijada a una versión

La configuración utiliza:

```ini
platform = atmelavr
```

y no:

```ini
platform = atmelavr@<versión concreta>
```

Esto permite que PlatformIO resuelva una versión disponible de la plataforma.
Es cómodo para comenzar, pero significa que compilar el commit años después
no garantiza obtener exactamente los mismos paquetes ni un binario idéntico.

Debemos distinguir:

```text
reproducir el comportamiento del programa
```

de:

```text
reproducir byte por byte el binario histórico
```

El commit es suficiente para el primer objetivo en condiciones normales. Para
el segundo sería necesario registrar o fijar también versiones de plataforma,
framework y toolchain.

### 8.9 Falta de salto de línea final

El commit original registra:

```text
\ No newline at end of file
```

para `platformio.ini` y `src/main.cpp`.

No impide compilar. Indica que el último carácter del archivo no era un salto
de línea.

La convención habitual en archivos de texto es terminar la última línea con
un salto. Facilita algunas herramientas y evita indicadores especiales en los
diffs.

`text=auto` normaliza finales de línea, pero no inventa un salto final que no
existe.

---

## 9. Carpetas y archivos auxiliares

### 9.1 `src/`

`src` significa “source”, fuente.

Contiene el código fuente principal que PlatformIO debe construir como parte
del firmware.

En este commit solo existe:

```text
src/main.cpp
```

El nombre `main.cpp` es una convención de la plantilla. El archivo no define
todavía nuestra propia función `main()`. La aporta el framework Arduino.

### 9.2 `include/`

Está destinada a cabeceras del proyecto.

Una cabecera suele contener:

- Declaraciones de funciones.
- Declaraciones de tipos.
- `struct`.
- `enum`.
- Macros.
- Constantes compartidas.

En este commit solo contiene un `README` generado por la plantilla. Todavía no
hay cabeceras propias.

### 9.3 `lib/`

Está destinada a bibliotecas privadas del propio proyecto.

No debe confundirse con una biblioteca externa descargada desde el registro
de PlatformIO.

Una estructura futura podría ser:

```text
lib/
└── example/
    ├── example.h
    └── example.cpp
```

En este commit no hay ninguna biblioteca privada.

### 9.4 `test/`

Está destinada a suites de pruebas.

El `README` no constituye una prueba. Solo explica el propósito de la carpeta.

Por tanto, en `e509f93`:

```text
infraestructura potencial de pruebas:
sí

pruebas implementadas:
no
```

Las pruebas nativas reales aparecerán mucho más tarde en el historial.

### 9.5 Por qué los archivos se llaman simplemente `README`

Las plantillas de PlatformIO crean estos archivos sin extensión `.md`.

Siguen siendo texto. Su finalidad principal es conservar la carpeta en Git y
explicar para qué se utilizará.

Git no registra directorios vacíos. Registra archivos. Sin el `README`, una
carpeta vacía no aparecería en el commit.

---

## 10. Archivos relacionados con Git y VS Code

### 10.1 `.gitignore`

El contenido original es:

```gitignore
.pio
.vscode/.browse.c_cpp.db*
.vscode/c_cpp_properties.json
.vscode/launch.json
.vscode/ipch
```

`.gitignore` indica qué rutas no deberían incorporarse de forma normal como
archivos nuevos al seguimiento de Git.

No borra archivos y no impide que el programa los utilice.

#### `.pio`

Excluye el directorio de construcción de PlatformIO.

Sus archivos:

- Se regeneran.
- Pueden ocupar bastante espacio.
- Pueden depender del equipo.
- No son el código fuente del proyecto.

#### `.vscode/.browse_c_cpp.db*`

Excluye bases de datos de navegación de código generadas localmente.

El asterisco:

```text
*
```

representa una secuencia de caracteres en el patrón.

#### `c_cpp_properties.json`, `launch.json` e `ipch`

Son configuraciones o cachés que pueden ser generadas por extensiones y
depender del entorno local.

#### Lo ignorado puede seguir existiendo

Podemos tener:

```text
.pio/build/...
```

en el disco aunque:

```bash
git status
```

no lo muestre como contenido nuevo.

### 10.2 `.gitattributes`

El contenido es:

```gitattributes
# Auto detect text files and perform LF normalization
* text=auto
```

La primera línea es un comentario.

La segunda aplica un atributo a todas las rutas:

```text
*:
todas las rutas

text=auto:
Git intenta detectar archivos de texto
y normaliza su representación en el repositorio
```

La normalización evita que un mismo archivo parezca completamente modificado
solo porque un sistema usa:

```text
LF
```

y otro:

```text
CRLF
```

Los finales de línea son caracteres de control. En términos simplificados:

```text
LF:
salto de línea usado normalmente en Linux

CRLF:
retorno de carro + salto de línea usado tradicionalmente en Windows
```

La configuración de checkout de Git todavía puede decidir cómo escribir los
archivos en el sistema local.

### 10.3 `.vscode/extensions.json`

El contenido relevante es:

```jsonc
{
    "recommendations": [
        "platformio.platformio-ide"
    ],
    "unwantedRecommendations": [
        "ms-vscode.cpptools-extension-pack"
    ]
}
```

#### Llaves

Las llaves delimitan un objeto de configuración.

#### Claves y valores

Por ejemplo:

```jsonc
"recommendations": [...]
```

contiene:

- Una clave de texto: `"recommendations"`.
- Dos puntos que separan clave y valor.
- Un array como valor.

#### Corchetes

Los corchetes delimitan una lista o array.

#### Comas

Separan elementos o propiedades.

#### Comentarios

El archivo contiene comentarios `//`.

El JSON estándar no admite comentarios. VS Code trata estos archivos de
configuración como JSON con comentarios, habitualmente denominado JSONC.

#### `recommendations`

Hace que VS Code pueda sugerir la extensión:

```text
platformio.platformio-ide
```

No instala silenciosamente la extensión y no forma parte del firmware.

#### `unwantedRecommendations`

Permite desaconsejar un paquete de extensiones en este espacio de trabajo. No
desinstala nada por sí solo.

### 10.4 Qué configuración debe compartirse

El commit ilustra una distinción útil:

```text
configuración útil para todos:
.vscode/extensions.json
→ se versiona

cachés y configuración generada localmente:
.vscode/ipch
.vscode/c_cpp_properties.json
→ se ignoran
```

No toda la carpeta `.vscode/` se ignora. Se seleccionan archivos concretos.

---

## 11. Por qué el archivo es C++

La extensión:

```text
.cpp
```

indica a la toolchain que el archivo debe compilarse como C++.

### 11.1 Arduino utiliza C++

La API de Arduino puede parecer procedural:

```cpp
pinMode(...);
digitalWrite(...);
delay(...);
```

pero el programa se compila como C++.

Esto se vuelve visible en:

```cpp
Serial.begin(115200);
```

`Serial` es un objeto y `begin()` es una función miembro.

### 11.2 Podemos escribir C++ de estilo procedural

Utilizar C++ no obliga a utilizar:

- Herencia.
- Plantillas propias.
- Memoria dinámica.
- Excepciones.
- Una arquitectura orientada a objetos.

El proyecto puede mantener un estilo cercano a C mientras aprovecha el
framework Arduino, que expone algunas interfaces C++.

### 11.3 `.c` y `.cpp` no son intercambiables

Si renombrásemos el archivo a:

```text
main.c
```

se compilaría como C.

Entonces:

```cpp
Serial.begin(...)
```

no sería sintaxis válida de C y las declaraciones C++ del framework no se
usarían de la misma forma.

---

## 12. Anatomía de `src/main.cpp`

Antes de explicar las funciones externas, estudiaremos la gramática visible.

### 12.1 El código está formado por tokens

El compilador no interpreta el archivo como una fotografía. Lo divide en
elementos léxicos o tokens, entre ellos:

- Palabras reservadas: `void`.
- Identificadores: `setup`, `pinMode`, `Serial`.
- Literales numéricos: `500`, `115200`.
- Literales de texto: `"LED on"`.
- Signos de puntuación: `(`, `)`, `{`, `}`, `;`, `,`, `.`.
- Directivas de preprocesador: `#include`.

Los espacios y la indentación suelen separar tokens y mejorar la lectura, pero
en la mayoría de estas líneas no cambian el significado.

### 12.2 `#include <Arduino.h>`

La línea:

```cpp
#include <Arduino.h>
```

es una directiva para el preprocesador.

#### `#`

El símbolo inicial indica una directiva de preprocesado.

No es una llamada a función y no termina en punto y coma.

#### `include`

Solicita incluir el contenido declarado por una cabecera.

Conceptualmente:

```text
localizar Arduino.h
→ procesar su contenido en esta unidad de traducción
```

No debemos imaginar una copia textual completamente ingenua: existen guardas,
otras inclusiones y directivas condicionales. Pero la inclusión textual es un
buen primer modelo.

#### `<Arduino.h>`

Los signos `< >` indican una búsqueda en las rutas de inclusión configuradas
por la toolchain.

La forma:

```cpp
#include "mi_cabecera.h"
```

suele buscar primero con reglas apropiadas para cabeceras del proyecto.

#### Qué aporta `Arduino.h`

Entre otras cosas, hace visibles:

- Tipos enteros utilizados por Arduino.
- Declaraciones de funciones como `pinMode()` y `delay()`.
- Definiciones como `HIGH`, `LOW`, `INPUT` y `OUTPUT`.
- Declaraciones relacionadas con `Serial`.
- La cabecera de variante que aporta `LED_BUILTIN`.

#### Declaración frente a implementación

Una declaración informa al compilador de que algo existe y cómo se utiliza.

Ejemplo conceptual:

```cpp
void pinMode(unsigned char pin, unsigned char mode);
```

La implementación contiene las instrucciones que ejecutará esa función.

En este proyecto:

```text
Arduino.h:
declara y define interfaces

wiring_digital.c y otros archivos del core:
implementan parte del comportamiento
```

#### Por qué es explícito en PlatformIO

En un archivo `.ino`, el entorno Arduino puede realizar transformaciones
automáticas.

Aquí trabajamos directamente con un archivo `.cpp`. Por eso incluimos
`Arduino.h` de forma explícita. Esto hace visible una dependencia que el
Arduino IDE puede ocultar en un sketch tradicional.

### 12.3 `void setup(void)`

La línea:

```cpp
void setup(void)
```

es la cabecera de una definición de función.

Puede dividirse así:

```text
void      setup      (void)
↓         ↓          ↓
retorno   nombre     parámetros
```

#### Primer `void`

Indica que la función no devuelve un valor al llamador.

No significa que la función “no haga nada”. `setup()` modifica hardware y
configura objetos, pero no produce un valor de retorno.

#### `setup`

Es el identificador de la función.

No es una palabra reservada de C++. Su importancia procede del framework
Arduino, cuyo `main()` la llama.

#### `(void)`

Indica que no recibe parámetros.

En C++:

```cpp
void setup(void)
```

y:

```cpp
void setup()
```

declaran una función sin parámetros.

En C existe una diferencia histórica: una lista vacía `()` no expresa lo mismo
con la misma precisión que `(void)`. El archivo actual es C++, pero utilizar
`(void)` hace explícita la ausencia de parámetros y mantiene un estilo cercano
a C.

### 12.4 Llaves `{}` y cuerpo

Las llaves:

```cpp
{
    ...
}
```

delimitan el cuerpo de la función.

También crean un ámbito de bloque para variables que pudiésemos declarar
dentro.

En este programa no existen variables locales explícitas, pero las reglas de
ámbito siguen aplicándose.

### 12.5 Sentencias y `;`

Una línea como:

```cpp
pinMode(LED_BUILTIN, OUTPUT);
```

contiene una sentencia de expresión terminada por:

```text
;
```

El punto y coma marca el final sintáctico de la sentencia. No significa
“esperar” ni “ejecutar ahora”.

Las directivas de preprocesador y las cabeceras de función no utilizan ese
punto y coma en esta forma:

```cpp
#include <Arduino.h>  // sin ;
void setup(void)      // sin ;
```

### 12.6 Llamadas a función

La forma:

```cpp
pinMode(LED_BUILTIN, OUTPUT);
```

realiza una llamada.

```text
pinMode:
función llamada

(...):
lista de argumentos

LED_BUILTIN:
primer argumento

OUTPUT:
segundo argumento

,:
separador de argumentos
```

Un parámetro pertenece a la definición de la función. Un argumento es el valor
que proporcionamos en una llamada concreta.

### 12.7 `Serial.begin(115200)`

Aquí aparece:

```text
objeto.función_miembro(argumento)
```

El punto:

```text
.
```

accede a un miembro de un objeto.

`Serial` representa el objeto serie principal proporcionado para esta placa.
`begin` es una de sus funciones miembro.

### 12.8 Literales numéricos

En:

```cpp
delay(500);
```

`500` es un literal entero decimal.

`delay()` espera un valor de tipo `unsigned long`. El compilador convierte el
literal al tipo requerido por el parámetro.

En el AVR de este proyecto:

- `int` suele tener 16 bits.
- `long` suele tener 32 bits.

El literal decimal `115200` no cabe en un `int` con signo de 16 bits, por lo
que el compilador selecciona un tipo entero capaz de representarlo antes de
adaptarlo al parámetro de `Serial.begin()`.

### 12.9 Literales de cadena

En:

```cpp
Serial.println("LED on");
```

`"LED on"` es un literal de cadena.

Contiene los caracteres visibles y un terminador nulo oculto:

```text
'L' 'E' 'D' ' ' 'o' 'n' '\0'
```

El terminador permite que funciones de estilo C sepan dónde termina el texto.
No se transmite como carácter visible.

`println()` añade después un final de línea. En el core Arduino AVR se envían
normalmente:

```text
'\r' + '\n'
```

Es decir, retorno de carro y salto de línea.

### 12.10 Comentarios

El archivo original no contiene comentarios.

En C++ podríamos utilizar:

```cpp
// comentario hasta el final de línea
```

o:

```cpp
/*
 * comentario de bloque
 */
```

Los comentarios se eliminan durante el preprocesado y no generan instrucciones
para el ATmega328P.

---

## 13. Análisis línea por línea de `setup()`

### 13.1 `pinMode(LED_BUILTIN, OUTPUT);`

Esta sentencia configura el pin del LED integrado como salida digital.

#### `LED_BUILTIN`

Es un nombre definido por la variante de placa.

Para el Nano clásico se corresponde con el pin digital:

```text
D13
```

En el ATmega328P ese pin se relaciona con:

```text
PB5
```

PB5 significa bit 5 del puerto B. El mismo pin también puede tener funciones
alternativas, como el reloj SPI `SCK`.

Utilizar `LED_BUILTIN` expresa intención:

```text
usar el LED integrado de la placa
```

Utilizar directamente `13` expresaría solo un número. La constante permite
que código equivalente se adapte mejor a otras variantes.

`LED_BUILTIN` es una definición del framework/variante, no una variable
creada por nuestro programa.

#### `OUTPUT`

Representa el modo de salida.

En `Arduino.h` está definido mediante una macro con valor entero. Sin embargo,
lo importante en esta capa es el significado:

```text
el microcontrolador conducirá activamente el nivel lógico del pin
```

#### Qué ocurre por debajo

En el ATmega328P, la dirección de los pines del puerto B se controla mediante
el registro:

```text
DDRB
```

Para convertir PB5 en salida debe ponerse a uno su bit de dirección:

```text
DDRB bit 5 = 1
```

La implementación Arduino de `pinMode()` realiza el mapeo:

```text
número de pin Arduino
→ puerto
→ máscara de bit
→ registro de dirección
```

Puede consultarse la implementación oficial en
[`wiring_digital.c`](https://github.com/arduino/ArduinoCore-avr/blob/master/cores/arduino/wiring_digital.c).

#### Estado después del reset

Tras un reset, los GPIO comienzan normalmente como entradas de alta
impedancia. Esto evita que el microcontrolador conduzca inmediatamente niveles
arbitrarios sobre circuitos externos.

`pinMode(..., OUTPUT)` cambia deliberadamente esa dirección.

### 13.2 `Serial.begin(115200);`

Configura la comunicación serie de la aplicación.

#### USART

El ATmega328P contiene un periférico USART. Puede convertir bytes en una
secuencia temporal de bits y realizar la operación inversa.

Para la transmisión utilizada aquí:

```text
byte del programa
→ registro/buffer serie
→ trama UART
→ pin TX
```

#### Baud rate

En una UART binaria normal, `115200` baudios corresponde aproximadamente a
`115200` bits transmitidos por segundo.

La configuración habitual de Arduino es:

```text
8N1
```

Significa:

- 8 bits de datos.
- Sin bit de paridad.
- 1 bit de parada.

Cada byte necesita normalmente:

```text
1 bit de inicio
+ 8 bits de datos
+ 1 bit de parada
= 10 bits
```

La tasa útil ideal máxima es aproximadamente:

```text
115200 bits/s ÷ 10 bits/byte = 11520 bytes/s
```

No debe confundirse con 115200 bytes por segundo.

#### Error de baud rate

El periférico divide el reloj de 16 MHz mediante valores enteros. No siempre
puede generar exactamente la tasa solicitada.

El core elige una configuración cercana y tanto emisor como receptor toleran
un pequeño error. Este detalle explica por qué la frecuencia del reloj y la
configuración de placa importan también para la comunicación serie.

#### `begin()` no espera al monitor

En un Nano clásico:

```cpp
Serial.begin(115200);
```

configura el periférico, pero no espera indefinidamente a que una persona abra
el monitor serie.

Por eso el primer mensaje podría perderse si el monitor se conecta tarde. En
la práctica, abrir el puerto suele accionar DTR y provocar un reset automático
del Nano, haciendo que el programa comience de nuevo y el mensaje aparezca.

Este comportamiento depende del circuito y de la herramienta utilizada.

### 13.3 `Serial.println("Program started");`

Solicita imprimir el texto y terminar la línea.

#### Se ejecuta una vez por arranque

La sentencia está dentro de `setup()`. Como Arduino llama a `setup()` una sola
vez, el mensaje sirve como indicador de reinicio.

Si aparece repetidamente sin que lo esperemos, debemos sospechar:

- Resets.
- Caídas de alimentación.
- Watchdog.
- Aperturas del puerto que activan reset.
- Pulsaciones del botón RESET.

En este primer commit todavía no hay watchdog propio.

#### Cuántos caracteres produce

El texto visible:

```text
Program started
```

contiene 15 caracteres. `println()` añade dos caracteres de final de línea.

Por tanto se transmiten normalmente 17 bytes:

```text
15 de texto + 2 de final de línea
```

Con 8N1 son aproximadamente 170 bits. A 115200 bits/s:

```text
170 / 115200 s ≈ 1,48 ms
```

La escritura desde el programa puede apoyarse en un buffer y en
interrupciones, así que la llamada no tiene por qué mantener ocupada a la CPU
durante toda la transmisión física.

---

## 14. Análisis línea por línea de `loop()`

### 14.1 `digitalWrite(LED_BUILTIN, HIGH);`

Solicita un nivel lógico alto en el pin del LED.

Para PB5 configurado como salida, Arduino termina modificando el bit
correspondiente del registro:

```text
PORTB
```

Conceptualmente:

```text
PORTB bit 5 = 1
→ salida lógica alta en PB5
→ corriente a través del circuito del LED
→ LED encendido
```

`HIGH` representa un estado lógico, no una promesa de tensión exactamente
igual a 5,000 V en todas las condiciones. La tensión real depende de la
alimentación, la carga y las características eléctricas del pin.

El LED integrado ya dispone de su resistencia limitadora en la placa. Esto no
significa que cualquier LED externo pueda conectarse sin resistencia.

### 14.2 `Serial.println("LED on");`

Documenta por serie el estado que acaba de solicitarse.

El orden importa:

```text
primero cambiar salida
después anunciar el cambio
```

No existe una verificación física del LED. El mensaje expresa la intención del
software. Si el LED estuviese averiado, el texto seguiría diciendo `LED on`.

Esta diferencia será importante en sistemas industriales:

```text
comando enviado
≠
resultado físico confirmado
```

### 14.3 `delay(500);`

Solicita una espera de aproximadamente 500 milisegundos.

La referencia oficial de Arduino describe
[`delay()`](https://docs.arduino.cc/language-reference/en/functions/time/delay/)
como una pausa expresada en milisegundos.

```text
500 ms = 0,5 s
```

#### Es bloqueante para el flujo principal

Mientras esta llamada no termina, `loop()` no continúa hacia la siguiente
sentencia.

Por eso no puede, dentro del flujo principal:

- Leer un botón inmediatamente.
- Actualizar otra máquina de estados.
- Procesar una orden de aplicación.

#### Las interrupciones no se detienen

“Bloqueante” no significa que todo el microcontrolador quede congelado.

El core Arduino mantiene interrupciones activas. Timer 0 sigue proporcionando
la base temporal y la USART puede continuar transmitiendo bytes.

La implementación AVR de `delay()` consulta el tiempo derivado de `micros()` y
espera hasta consumir el intervalo. Puede estudiarse en el
[`wiring.c` oficial](https://github.com/arduino/ArduinoCore-avr/blob/master/cores/arduino/wiring.c).

#### No pone la CPU a dormir

`delay()` no es necesariamente un modo de bajo consumo. La CPU sigue
ejecutando un bucle de espera y atendiendo interrupciones.

Más adelante aprenderemos alternativas no bloqueantes basadas en comparar
marcas de tiempo.

### 14.4 Línea vacía

La línea vacía después del primer `delay(500)` no genera comportamiento.

Se utiliza para separar visualmente las dos fases:

```text
encender
```

y:

```text
apagar
```

La legibilidad también forma parte del diseño del código, aunque el compilador
ignore esa línea.

### 14.5 `digitalWrite(LED_BUILTIN, LOW);`

Solicita un nivel lógico bajo.

Conceptualmente:

```text
PORTB bit 5 = 0
→ salida lógica baja
→ cesa la corriente por el LED integrado
→ LED apagado
```

### 14.6 `Serial.println("LED off");`

Anuncia el nuevo estado solicitado.

El literal tiene un carácter visible más que `"LED on"`, por lo que su trama
completa tarda ligeramente más en transmitirse.

Esto demuestra que incluso un ejemplo simétrico en apariencia no tiene un
tiempo absolutamente idéntico en ambas mitades.

### 14.7 Segundo `delay(500);`

Mantiene la fase apagada antes de que finalice la llamada actual a `loop()`.

Cuando se alcanza la llave final, el framework vuelve a llamar a `loop()`.

---

## 15. `setup()` y `loop()` no son magia del lenguaje

C++ no contiene reglas especiales para funciones llamadas `setup` y `loop`.

La repetición la proporciona el core Arduino.

Su `main()` realiza conceptualmente:

```text
inicializar el core
inicializar la variante de placa
llamar una vez a setup()

repetir para siempre:
    llamar a loop()
    atender el gancho de eventos serie si existe
```

La implementación puede consultarse en el
[`main.cpp` oficial de ArduinoCore-avr](https://github.com/arduino/ArduinoCore-avr/blob/master/cores/arduino/main.cpp).

### 15.1 Dónde está `main()`

No aparece en nuestro `src/main.cpp`.

PlatformIO compila también los archivos del framework Arduino y enlaza su
`main()` con nuestras definiciones de `setup()` y `loop()`.

### 15.2 Cómo sabe el compilador que existen

`Arduino.h` declara las funciones:

```cpp
void setup(void);
void loop(void);
```

Nuestro archivo proporciona sus definiciones.

Durante el enlazado:

```text
core Arduino necesita setup y loop
+
src/main.cpp los define
→ símbolos resueltos
```

Si eliminásemos `setup()` o `loop()` sin proporcionar una alternativa, el
enlazador podría informar de una referencia no definida.

### 15.3 Bucle infinito

El core utiliza una repetición sin condición de salida.

En firmware embebido es normal:

```text
el dispositivo funciona
mientras tenga alimentación
o hasta que se reinicie
```

No existe un sistema operativo de escritorio al que “volver” cuando termina
la aplicación.

### 15.4 Qué pasa al llegar a la última llave de `loop()`

La función retorna al `main()` del core.

El bucle de ese `main()` vuelve a llamarla.

Por tanto:

```text
fin de loop()
≠
fin del programa
```

---

## 16. Recorrido temporal completo

Podemos seguir un arranque idealizado.

| Instante aproximado | Acción |
| ---: | --- |
| `t < 0` | La placa está sin alimentar |
| `t = 0` | Se aplica alimentación o se produce reset |
| Inicio | Se ejecuta el bootloader durante su ventana |
| Después | Arranca el firmware y el runtime inicializa memoria |
| Después | El core Arduino ejecuta `init()` |
| Después | El core llama a `setup()` |
| `setup` | D13/PB5 se configura como salida |
| `setup` | La USART se configura a 115200 |
| `setup` | Se envía `Program started` |
| Primera vuelta | El LED se enciende |
| Primera vuelta | Se envía `LED on` |
| Durante ~500 ms | `delay()` espera |
| Primera vuelta | El LED se apaga |
| Primera vuelta | Se envía `LED off` |
| Durante ~500 ms | `delay()` espera |
| Fin de vuelta | `loop()` retorna |
| Siguiente vuelta | El core vuelve a llamar a `loop()` |

### 16.1 El bootloader puede afectar a lo observado

Durante carga o arranque, el bootloader y las señales asociadas pueden producir
actividad breve antes de que nuestro `setup()` se ejecute.

No debemos atribuir automáticamente cada destello inicial a las 19 líneas de
nuestro archivo.

### 16.2 Abrir el monitor puede reiniciar la placa

En un Nano típico, la línea DTR del conversor USB-serie está acoplada al reset.

La secuencia puede ser:

```text
abrir monitor
→ cambia DTR
→ pulso de reset
→ bootloader
→ firmware comienza
→ aparece Program started
```

Por eso cerrar y abrir el monitor puede hacer reaparecer el mensaje inicial.

### 16.3 Ciclo de trabajo

Idealizando 500 ms encendido y 500 ms apagado:

```text
duty cycle = tiempo encendido / periodo
           = 500 ms / 1000 ms
           = 0,5
           = 50 %
```

El valor real se desvía ligeramente por el trabajo adicional.

---

## 17. Del código a los registros y al circuito

### 17.1 Camino del LED

```text
LED_BUILTIN
→ pin Arduino D13
→ variante de placa
→ puerto B, bit 5
→ DDRB5 para dirección
→ PORTB5 para nivel
→ patilla PB5 del ATmega328P
→ resistencia y LED de la placa
→ luz
```

### 17.2 `pinMode()` y DDRB

El registro de dirección distingue:

```text
bit DDRB5 = 0:
PB5 es entrada

bit DDRB5 = 1:
PB5 es salida
```

Arduino oculta esta operación detrás de:

```cpp
pinMode(LED_BUILTIN, OUTPUT);
```

### 17.3 `digitalWrite()` y PORTB

Con PB5 como salida:

```text
bit PORTB5 = 0:
nivel bajo

bit PORTB5 = 1:
nivel alto
```

La API Arduino añade mapeo y comprobaciones para trabajar con números de pin
de placa.

Más adelante el proyecto accederá a GPIO AVR mediante una HAL y registros
directos. Entonces volveremos a este mismo recorrido con las capas expuestas.

### 17.4 Camino del texto serie

```text
literal "LED on"
→ Serial.println()
→ buffer del core Arduino
→ periférico USART del ATmega328P
→ pin TX, D1/PD1
→ conversor serie-USB de la placa
→ cable USB
→ controlador del sistema operativo
→ puerto COM o tty
→ monitor serie de PlatformIO
→ caracteres en pantalla
```

El USB no sale directamente del ATmega328P en el Nano clásico. Interviene un
segundo circuito que actúa como puente.

### 17.5 Camino inverso

Aunque este programa no lee datos, la recepción seguiría:

```text
teclado/monitor
→ USB
→ conversor USB-serie
→ pin RX, D0/PD0
→ USART
→ buffer
→ Serial.read()
```

En commits posteriores utilizaremos esta dirección para calibrar por consola.

---

## 18. Qué ocurre al compilar

### 18.1 Construir no es cargar

Debemos separar:

```text
Build:
crear el firmware a partir del código

Upload:
transferir el firmware a la placa
```

Podemos compilar sin tener el Nano conectado.

No podemos realizar una carga normal sin una placa o programador accesible.

### 18.2 Lectura de la configuración

PlatformIO comienza leyendo:

```text
platformio.ini
```

Resuelve:

- Entorno.
- Plataforma.
- Placa.
- Framework.
- Toolchain.
- Rutas de inclusión.
- Macros del objetivo.
- Frecuencia de CPU.
- Reglas de enlazado.

### 18.3 Preprocesado

El preprocesador:

- Elimina comentarios.
- Procesa `#include`.
- Expande macros.
- Evalúa compilación condicional.

Ejemplo conceptual:

```cpp
digitalWrite(LED_BUILTIN, HIGH);
```

puede llegar a la compilación con definiciones numéricas asociadas a la placa,
aunque las llamadas continúan existiendo como código.

### 18.4 Compilación

El compilador analiza el C++ y genera representación para AVR.

Comprueba, entre otras cosas:

- Sintaxis.
- Tipos.
- Declaraciones visibles.
- Conversiones.
- Llamadas.

Cada unidad de traducción produce normalmente un archivo objeto.

Conceptualmente:

```text
src/main.cpp
→ preprocesado
→ compilación AVR
→ main.o
```

### 18.5 Compilación del framework

También se necesitan objetos procedentes del core Arduino:

- Inicio del programa.
- GPIO digital.
- Tiempo.
- USART.
- Impresión.

PlatformIO puede compilar y archivar estos componentes como una biblioteca
estática.

### 18.6 Ensamblado

Parte del resultado pasa por el ensamblador para producir código máquina AVR
relocable.

El código máquina son bytes que la CPU interpreta como instrucciones. El
archivo fuente no se copia tal cual a la Flash.

### 18.7 Enlazado

El enlazador combina:

```text
nuestro objeto
+ core Arduino
+ bibliotecas necesarias
+ código de arranque
```

Resuelve referencias entre archivos y asigna direcciones.

Ejemplo:

```text
nuestro archivo llama a digitalWrite
→ el enlazador localiza su implementación
```

El resultado principal suele ser:

```text
firmware.elf
```

ELF conserva código, datos, símbolos y otra información útil.

### 18.8 Conversión a Intel HEX

Para la carga mediante AVRDUDE se genera normalmente:

```text
firmware.hex
```

Intel HEX es una representación textual de bytes y direcciones. No es código
C++ ni un volcado de texto del programa.

### 18.9 Informe de memoria

PlatformIO muestra el uso de:

- Memoria de programa.
- Memoria de datos.

En el ATmega328P la SRAM disponible es muy limitada: 2 KiB. Aunque este primer
programa es pequeño, más adelante el proyecto tendrá que prestar atención a
los literales de texto.

### 18.10 Directorio de salida

La ruta habitual es:

```text
.pio/build/nanoatmega328new/
```

Es generada. Por eso no debe utilizarse como fuente autoritativa ni editarse
manualmente.

---

## 19. Qué ocurre al cargar

### 19.1 Detección del puerto

PlatformIO necesita localizar el puerto serie asociado a la placa.

En Windows puede ser:

```text
COM4
```

En Linux puede ser:

```text
/dev/ttyUSB0
```

El comando oficial para listar dispositivos es:

```bash
pio device list
```

Véase la
[documentación de `pio device list`](https://docs.platformio.org/en/latest/core/userguide/device/cmd_list.html).

### 19.2 Reset automático

La herramienta acciona normalmente las señales del puerto para provocar un
reset y abrir la ventana del bootloader.

### 19.3 Comunicación con el bootloader

AVRDUDE envía el firmware utilizando el protocolo y la velocidad definidos
para la placa.

El bootloader:

1. Recibe los datos.
2. Los escribe en la zona de aplicación de la Flash.
3. Verifica o responde según el protocolo.
4. Transfiere finalmente el control al programa.

### 19.4 El firmware persiste sin USB

Una vez escrito en Flash, el programa no necesita permanecer conectado al
ordenador.

Si proporcionamos una alimentación adecuada:

```text
encender
→ reset
→ bootloader
→ aplicación
```

El LED seguirá parpadeando.

El monitor serie sí necesita una ruta de comunicación si queremos ver los
mensajes.

### 19.5 La Flash no es la SRAM

La carga programa principalmente Flash:

```text
Flash:
conserva el programa sin alimentación

SRAM:
contiene estado de ejecución y se pierde al apagar
```

La EEPROM tampoco se utiliza en este commit. Se introducirá en la calibración
persistente.

---

## 20. Memoria utilizada por este programa

### 20.1 Flash

Almacena:

- Instrucciones de nuestro programa.
- Código del core Arduino que el enlazador incluya.
- Datos iniciales necesarios.
- Literales y metadatos según la organización generada.

### 20.2 SRAM

Durante la ejecución se utiliza para:

- Variables globales del runtime y de `Serial`.
- Buffers de transmisión y recepción.
- Pila de llamadas.
- Datos inicializados que deban residir en espacio de datos.
- Literales ordinarios cuando la implementación requiere una copia accesible
  desde SRAM.

### 20.3 Pila

La pila ayuda a gestionar:

- Direcciones de retorno.
- Estado guardado durante llamadas.
- Variables locales cuando no permanecen en registros.
- Contexto de interrupciones.

Aunque no declaremos variables locales, llamar funciones consume recursos.

### 20.4 Literales serie y `F()`

En AVR existe separación entre el espacio de programa y el espacio de datos.

Los literales ordinarios como:

```cpp
"Program started"
```

pueden consumir SRAM en la forma habitual de compilación Arduino AVR.

Más adelante el proyecto utilizará:

```cpp
F("Program started")
```

para permitir que las funciones de impresión lean el texto desde Flash y
reducir presión sobre la SRAM.

En esta versión mínima el consumo no es problemático. Introducir `F()` aquí
habría añadido un concepto antes de que existiese una necesidad real.

### 20.5 El código fuente no determina por sí solo el tamaño

El tamaño final depende también de:

- Versión del compilador.
- Opciones de optimización.
- Implementación del framework.
- Funciones alcanzables durante el enlace.
- Eliminación de secciones no utilizadas.

Por eso dos toolchains distintas pueden producir tamaños diferentes a partir
del mismo commit.

---

## 21. Comunicación serie con más precisión

### 21.1 Trama UART

Para un carácter, la línea permanece en reposo a nivel alto y transmite:

```text
bit de inicio
→ bits de datos
→ bit de parada
```

Emisor y receptor no comparten una línea de reloj. Deben acordar la velocidad
y muestrear con suficiente precisión.

De ahí “asíncrona” en UART.

### 21.2 `Serial` es un objeto

Conceptualmente, el framework declara un objeto semejante a:

```cpp
HardwareSerial Serial;
```

No es una declaración exacta que debamos copiar aquí; representa la relación:

```text
tipo/clase:
HardwareSerial

instancia:
Serial
```

Al llamar:

```cpp
Serial.begin(115200);
```

utilizamos el objeto asociado al periférico serie principal.

### 21.3 Sobrecarga de `println()`

C++ permite varias funciones miembro con el mismo nombre y diferentes tipos
de parámetro.

`println()` puede imprimir números, caracteres y cadenas.

Para:

```cpp
Serial.println("LED on");
```

el compilador selecciona una versión compatible con una cadena de caracteres.

Esto se denomina resolución de sobrecarga.

### 21.4 Buffer de transmisión

El core puede colocar bytes en un buffer circular y dejar que una interrupción
los entregue al periférico.

Esto separa:

```text
momento en que println acepta los datos
```

de:

```text
momento en que sale el último bit por TX
```

Si el buffer se llena, una escritura puede tener que esperar. Por eso imprimir
muchos datos también puede alterar el tiempo del programa.

### 21.5 El terminador nulo no viaja

La cadena en memoria termina con:

```text
'\0'
```

La función lo utiliza para conocer el final, pero no lo imprime como parte del
mensaje.

`println()` sí añade el final de línea.

---

## 22. Comandos de PlatformIO

Desde la raíz del repositorio de producción y con PlatformIO Core disponible:

### 22.1 Compilar

```bash
pio run -e nanoatmega328new
```

Como solo existe un entorno, normalmente también basta:

```bash
pio run
```

### 22.2 Cargar

```bash
pio run -e nanoatmega328new --target upload
```

Forma abreviada equivalente:

```bash
pio run -e nanoatmega328new -t upload
```

### 22.3 Listar puertos

```bash
pio device list
```

### 22.4 Abrir monitor

```bash
pio device monitor
```

PlatformIO lee `monitor_speed = 115200`.

También puede indicarse explícitamente:

```bash
pio device monitor --baud 115200
```

### 22.5 Terminar el monitor

En una terminal suele utilizarse:

```text
Ctrl+C
```

### 22.6 Botones de VS Code

PlatformIO IDE expone tareas equivalentes en la barra y en el panel del
proyecto.

Los iconos pueden cambiar entre versiones. Es más importante reconocer la
operación:

```text
Build
Upload
Serial Monitor
```

que memorizar la posición exacta de un icono.

---

## 23. Cómo recuperar el commit sin perder trabajo

### 23.1 Inspección sin cambiar de rama

Para ver archivos:

```bash
git show e509f93:platformio.ini
git show e509f93:src/main.cpp
```

Para ver el commit:

```bash
git show --stat e509f93
git show e509f93
```

### 23.2 Utilizar un `worktree`

Una forma segura de compilar el estado antiguo sin mover la rama actual es:

```bash
git worktree add ../load-cell-e509f93 e509f93
```

Git crea otra carpeta de trabajo en estado separado.

Después:

```bash
cd ../load-cell-e509f93
pio run
```

El `worktree` queda normalmente en estado `detached HEAD`, adecuado para
inspeccionar y compilar sin convertirlo en una rama de desarrollo.

### 23.3 Cambiar directamente de estado

También es posible:

```bash
git switch --detach e509f93
```

Debe hacerse solo con el árbol de trabajo limpio y entendiendo que `HEAD`
dejará de apuntar temporalmente a una rama.

Para regresar:

```bash
git switch main
```

No debemos ejecutar estos comandos a ciegas si existen cambios sin guardar.

### 23.4 Producción frente a estudio

El código auténtico se recupera desde el repositorio de producción.

Este repositorio de estudio conserva:

- Explicaciones.
- Copias anotadas.
- Ejercicios.
- Soluciones.

La copia anotada no sustituye al commit original como referencia histórica.

---

## 24. Práctica física guiada

### 24.1 Preparación

1. Conecta el Nano mediante un cable USB de datos.
2. Abre la carpeta del commit en VS Code.
3. Espera a que PlatformIO resuelva los paquetes.
4. Comprueba el puerto con `pio device list`.

### 24.2 Compilación

Ejecuta Build.

Resultado esperado:

```text
SUCCESS
```

y un informe de uso de memoria.

Si falla, no pulses Upload repetidamente. La carga depende de una compilación
correcta.

### 24.3 Carga

Ejecuta Upload.

Resultado esperado:

- El bootloader responde.
- La Flash se programa.
- La herramienta informa de éxito.
- El firmware comienza.

### 24.4 Observación del LED

Comprueba:

- Aproximadamente medio segundo encendido.
- Aproximadamente medio segundo apagado.
- Repetición continua.

### 24.5 Monitor serie

Abre el monitor a `115200`.

Comprueba:

```text
Program started
LED on
LED off
...
```

### 24.6 Reset deliberado

Pulsa RESET una vez.

Predicción:

1. Se interrumpe la ejecución actual.
2. Se ejecuta el arranque.
3. `setup()` vuelve a ejecutarse.
4. `Program started` aparece de nuevo.
5. La secuencia del LED comienza desde la fase encendida.

### 24.7 Funcionamiento sin monitor

Cierra el monitor serie.

El LED debe continuar parpadeando. Esto demuestra que el monitor observa el
programa, pero no lo ejecuta.

### 24.8 Funcionamiento con otra alimentación

Si utilizas una alimentación adecuada y segura para la placa, el firmware
persistente debe arrancar sin VS Code.

No conectes simultáneamente fuentes de alimentación de forma improvisada. La
alimentación se estudiará como un problema eléctrico propio; no es una
consecuencia automática del ejemplo de software.

---

## 25. Experimentos mínimos

Realiza un cambio cada vez.

### 25.1 Cambiar ambos retardos a un segundo

```cpp
delay(1000);
```

Predicción:

```text
1 s encendido + 1 s apagado
→ periodo aproximado de 2 s
→ frecuencia aproximada de 0,5 Hz
```

### 25.2 Hacer parpadeo asimétrico

```cpp
delay(100);
```

después de encender y:

```cpp
delay(900);
```

después de apagar.

Predicción idealizada:

```text
periodo = 1000 ms
duty cycle encendido = 100 / 1000 = 10 %
```

### 25.3 Intercambiar `HIGH` y `LOW`

El LED comienza por la fase apagada y después entra en la fase encendida.

La frecuencia aproximada no cambia si se conservan los retardos.

### 25.4 Cambiar solo `Serial.begin()`

Si escribes:

```cpp
Serial.begin(9600);
```

pero mantienes:

```ini
monitor_speed = 115200
```

el LED seguirá funcionando, pero el monitor interpretará incorrectamente la
transmisión.

Esto separa:

```text
GPIO correcto
```

de:

```text
configuración de comunicación incorrecta
```

### 25.5 Eliminar temporalmente `Serial.println()`

El LED seguirá parpadeando.

Así comprobamos que la salida física no depende del monitor.

### 25.6 Eliminar un `delay()`

Si eliminamos la espera con el LED encendido:

```text
se enciende
→ casi inmediatamente se apaga
→ permanece apagado unos 500 ms
```

El destello puede ser demasiado breve para percibirse claramente.

El osciloscopio o analizador lógico sí podría mostrarlo.

### 25.7 Cambiar el orden de mensaje y salida

Si imprimimos antes de `digitalWrite()`:

```cpp
Serial.println("LED on");
digitalWrite(LED_BUILTIN, HIGH);
```

el texto anuncia una acción antes de solicitarla.

La diferencia temporal será pequeña, pero la semántica del registro cambia.

---

## 26. Diagnóstico de fallos frecuentes

### 26.1 `pio` no se reconoce

Posible causa:

- PlatformIO Core no está disponible en el `PATH`.
- Se está utilizando una terminal distinta de la configurada por la extensión.

Comprobaciones:

```bash
pio --version
```

y, dentro de VS Code, utilizar la terminal de PlatformIO.

### 26.2 El proyecto no se reconoce

Comprueba que has abierto la carpeta que contiene directamente:

```text
platformio.ini
```

Abrir únicamente `src/` no equivale a abrir la raíz del proyecto.

### 26.3 La compilación no encuentra `Arduino.h`

Posibles causas:

- `framework = arduino` no se ha resuelto.
- No se descargaron los paquetes.
- La carpeta abierta no es la raíz correcta.
- El entorno seleccionado no es el esperado.

No conviene copiar manualmente un `Arduino.h` cualquiera al proyecto. La
cabecera debe corresponder al framework y a las rutas gestionadas por la
plataforma.

### 26.4 La carga falla con errores de sincronización

Comprobar:

- Puerto correcto.
- Cable de datos.
- Controlador USB-serie.
- Placa alimentada.
- Bootloader nuevo o antiguo.
- Otro programa ocupando el puerto.
- Reset automático.

Que Build funcione demuestra que el código se pudo construir. No demuestra
que exista comunicación con el bootloader.

### 26.5 El monitor muestra caracteres extraños

Primera comprobación:

```text
Serial.begin(...)
==
monitor_speed
```

También puede existir:

- Reset en mitad de la transmisión.
- Reloj incorrecto.
- Puerto equivocado.
- Ruido o hardware defectuoso.

### 26.6 El monitor no muestra `Program started`

Puede haberse abierto después de que el mensaje fuese transmitido.

Prueba:

- Pulsar RESET con el monitor abierto.
- Cerrar y volver a abrir el monitor.
- Confirmar la velocidad.
- Confirmar que se observa el puerto correcto.

### 26.7 El texto funciona pero el LED no

Comprobar:

- Que se observa el LED `L` correcto.
- Que la variante de placa corresponde al hardware.
- Si el LED integrado está averiado.
- Si el firmware realmente contiene el código esperado.

El texto no constituye realimentación del LED.

### 26.8 El LED funciona pero no hay texto

La CPU y el GPIO funcionan al menos parcialmente.

Centra el diagnóstico en:

- Puerto.
- Velocidad.
- Conversor USB-serie.
- Controlador.
- Monitor.
- Pines RX/TX o circuitería asociada.

### 26.9 El programa parece reiniciarse

Si `Program started` aparece repetidamente:

- Comprueba alimentación.
- Comprueba resets por DTR.
- Comprueba el botón y la línea RESET.
- Observa si la repetición coincide con abrir el monitor.

En este commit no existe lógica que vuelva deliberadamente a `setup()`.

---

## 27. Ideas incorrectas que debemos evitar

### 27.1 “`main.cpp` empieza en la primera línea”

No exactamente.

Antes de ejecutar nuestro `setup()` ocurren:

- Reset.
- Bootloader.
- Código de arranque.
- Inicialización de memoria.
- Inicialización Arduino.

### 27.2 “`setup()` es la función principal de C++”

No.

La función de entrada convencional es `main()`. En esta etapa la aporta
Arduino y llama a `setup()`.

### 27.3 “`loop()` se repite porque se llama loop”

No.

Se repite porque el `main()` del core la invoca dentro de un bucle infinito.

### 27.4 “PlatformIO es el compilador”

No.

PlatformIO orquesta la toolchain.

### 27.5 “`monitor_speed` controla la carga”

No.

Controla el monitor de la aplicación.

### 27.6 “`HIGH` significa siempre exactamente 5 V”

No.

Es un nivel lógico. La tensión física depende de la alimentación y de la
carga.

### 27.7 “`delay()` apaga la CPU”

No.

Bloquea el avance del flujo principal, pero la CPU y las interrupciones siguen
trabajando.

### 27.8 “El mensaje confirma que el LED emitió luz”

No.

Confirma que el programa alcanzó una sentencia de impresión después de
solicitar el cambio.

### 27.9 “Una carpeta vacía queda guardada en Git”

No.

Git versiona archivos. Los `README` conservan y explican esas carpetas.

### 27.10 “El código del commit garantiza un binario idéntico para siempre”

No completamente.

La versión de `atmelavr` y sus paquetes no está fijada.

### 27.11 “Un archivo ignorado no existe”

No.

`.gitignore` afecta al seguimiento normal de Git, no a la existencia en disco.

### 27.12 “Arduino oculta para siempre el hardware”

No.

La API es una capa. Podemos seguir su implementación hasta registros, y el
proyecto terminará sustituyéndola progresivamente.

---

## 28. Decisiones de diseño de esta primera versión

### 28.1 Utilizar Arduino

Ventajas:

- Arranque rápido.
- API conocida.
- Menos registros que estudiar simultáneamente.
- Prueba física inmediata.

Coste:

- Parte de la inicialización queda oculta.
- El firmware depende del core.
- Algunas operaciones tienen sobrecarga.

En esta etapa, las ventajas son coherentes con el objetivo.

### 28.2 Utilizar PlatformIO

Ventajas:

- Configuración guardada en el repositorio.
- Estructura explícita.
- Integración de dependencias y tareas.
- Escalabilidad hacia pruebas y varios entornos.

Coste:

- Añade conceptos propios.
- Gestiona paquetes fuera del repositorio.
- Puede ocultar los comandos de toolchain si solo se utilizan botones.

La lección expone esos conceptos para que la herramienta no se convierta en
una caja negra.

### 28.3 Probar LED y serie simultáneamente

El LED verifica una salida física local.

El puerto serie verifica una ruta de diagnóstico hacia el ordenador.

Las dos observaciones ayudan a aislar fallos:

| LED | Serie | Interpretación inicial |
| --- | --- | --- |
| Funciona | Funciona | Entorno básico operativo |
| Funciona | No funciona | Investigar ruta serie |
| No funciona | Funciona | Investigar LED, pin o placa |
| No funciona | No funciona | Investigar carga, reset, alimentación o firmware |

No es una prueba exhaustiva, pero aporta más información que una sola salida.

### 28.4 Utilizar `delay()`

Para un blink inicial, `delay()` hace visible la secuencia con muy poco código.

No es todavía un error de diseño porque no existen tareas concurrentes de la
aplicación.

Se convertirá en una limitación cuando debamos:

- Leer botones.
- Mantener una consola receptiva.
- Actualizar indicadores.
- Ejecutar máquinas de estados.

La calidad de una solución depende del problema que debe resolver.

---

## 29. Fuente anotada

La carpeta:

```text
annotated-source/
```

contiene:

- [`main.cpp`](annotated-source/main.cpp): mismo comportamiento con comentarios
  didácticos.
- [`platformio.ini`](annotated-source/platformio.ini): configuración comentada.

Los comentarios no pertenecen al commit de producción.

La relación es:

```text
producción:
código histórico exacto

estudio:
copia explicada
```

El archivo C++ anotado conserva las mismas sentencias ejecutables. Se puede
copiar temporalmente sobre el `src/main.cpp` del commit y debería conservar el
comportamiento, sujeto a la disponibilidad de la toolchain.

---

## 30. Validación de esta etapa

Esta etapa tiene tres niveles de validación.

### 30.1 Fidelidad histórica

Debe comprobarse que:

- El hash es `e509f93`.
- Es el commit raíz.
- Añade ocho archivos.
- `platformio.ini` contiene un entorno.
- `src/main.cpp` contiene las sentencias mostradas.
- El siguiente commit es `24c0544`.

### 30.2 Validación de construcción

En un entorno con PlatformIO:

```bash
pio run -e nanoatmega328new
```

debe construir el firmware.

El commit no fija versiones de paquetes, por lo que el informe exacto de bytes
puede cambiar.

### 30.3 Validación física

Después de cargar:

- El LED alterna.
- El monitor funciona a 115200.
- `Program started` aparece por arranque.
- `LED on` y `LED off` se alternan.
- Un reset reinicia la secuencia.

### 30.4 Qué no valida este commit

No demuestra:

- Lectura del HX711.
- Medida de masa.
- Tara.
- Pulsadores.
- Histéresis.
- Persistencia.
- Pruebas automáticas.
- Seguridad de arranque.

Esas afirmaciones requieren versiones posteriores.

---

## 31. Comprobación de comprensión

Intenta responder sin volver a leer.

1. ¿Qué diferencia hay entre PlatformIO y AVR-GCC?
2. ¿Qué diferencia hay entre Arduino Nano y ATmega328P?
3. ¿Qué selecciona `platform = atmelavr`?
4. ¿Qué selecciona `board = nanoatmega328new`?
5. ¿Qué aporta `framework = arduino`?
6. ¿Por qué `monitor_speed` debe coincidir con `Serial.begin()`?
7. ¿Por qué `monitor_speed` no es necesariamente la velocidad de carga?
8. ¿Por qué el archivo se compila como C++?
9. ¿Qué hace el preprocesador con `#include`?
10. ¿Qué diferencia existe entre declaración y definición?
11. ¿Qué significan los dos usos de `void` en `void setup(void)`?
12. ¿Quién llama a `setup()`?
13. ¿Quién repite `loop()`?
14. ¿Qué registro determina que PB5 sea salida?
15. ¿Qué registro determina su nivel de salida?
16. ¿Por qué el mensaje `LED on` no confirma físicamente que el LED funcione?
17. ¿Por qué `delay()` es bloqueante aunque las interrupciones continúen?
18. ¿Por qué `.pio/` no se versiona?
19. ¿Por qué sí se versiona `.vscode/extensions.json`?
20. ¿Por qué el binario podría no ser idéntico al recompilar en el futuro?

Los ejercicios completos están en [`exercises.md`](exercises.md).

---

## 32. Criterio para terminar la lección

La lección puede considerarse comprendida cuando puedas realizar estas tareas:

### 32.1 Explicación oral

Sin mirar el documento, explica el recorrido:

```text
main.cpp
→ PlatformIO
→ AVR-GCC
→ firmware.hex
→ AVRDUDE
→ bootloader
→ Flash
→ core Arduino
→ setup/loop
→ registros
→ LED
```

### 32.2 Lectura de código

Explica cada símbolo relevante de:

```cpp
digitalWrite(LED_BUILTIN, HIGH);
```

### 32.3 Predicción

Predice el periodo y duty cycle antes de probar:

```cpp
digitalWrite(LED_BUILTIN, HIGH);
delay(200);
digitalWrite(LED_BUILTIN, LOW);
delay(800);
```

Respuesta esperada ideal:

```text
periodo ≈ 1000 ms
frecuencia ≈ 1 Hz
duty cycle ≈ 20 %
```

### 32.4 Diagnóstico

Propón una secuencia ordenada para estos dos casos:

```text
Build funciona, Upload falla
```

y:

```text
LED funciona, monitor ilegible
```

### 32.5 Práctica

Si dispones de la placa:

- Compila.
- Carga.
- Abre el monitor.
- Modifica un retardo.
- Predice antes de observar.
- Restaura el código.

No hace falta memorizar los nombres de todos los archivos internos del core.
Sí debes saber qué responsabilidad buscar en cada capa.

---

## 33. Fuentes primarias

La explicación se apoya en:

- [Configuración `platformio.ini`](https://docs.platformio.org/en/latest/projectconf/index.html).
- [Entornos `[env:NAME]` de PlatformIO](https://docs.platformio.org/en/latest/projectconf/sections/env/index.html).
- [Arduino Nano ATmega328 con bootloader nuevo en PlatformIO](https://docs.platformio.org/en/latest/boards/atmelavr/nanoatmega328new.html).
- [Manifiesto de la placa en `platform-atmelavr`](https://github.com/platformio/platform-atmelavr/blob/develop/boards/nanoatmega328new.json).
- [Monitor serie de PlatformIO](https://docs.platformio.org/en/latest/projectconf/sections/env/options/monitor/index.html).
- [Core oficial Arduino AVR](https://github.com/arduino/ArduinoCore-avr).
- [`main.cpp` del core Arduino AVR](https://github.com/arduino/ArduinoCore-avr/blob/master/cores/arduino/main.cpp).
- [`wiring_digital.c` del core Arduino AVR](https://github.com/arduino/ArduinoCore-avr/blob/master/cores/arduino/wiring_digital.c).
- [`wiring.c` del core Arduino AVR](https://github.com/arduino/ArduinoCore-avr/blob/master/cores/arduino/wiring.c).
- [Referencia oficial de `pinMode()`](https://docs.arduino.cc/language-reference/en/functions/digital-io/pinMode/).
- [Referencia oficial de `delay()`](https://docs.arduino.cc/language-reference/en/functions/time/delay/).
- [Datasheet del Arduino Nano](https://docs.arduino.cc/resources/datasheets/A000005-datasheet.pdf).
- [Datasheet del ATmega328P](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf).

La fuente histórica autoritativa del código estudiado sigue siendo:

```text
repositorio de producción
commit e509f9357ce82c4e1951f55f754d13bdd4eb753f
```

Las fuentes externas pueden evolucionar. El commit no fija la versión exacta
de la plataforma, del core ni de la toolchain utilizados originalmente.

---

## 34. Resumen

El primer commit construye una cadena completa con un comportamiento pequeño:

```text
platformio.ini
→ selecciona AVR + Nano + Arduino

main.cpp
→ define setup() y loop()

Arduino.h
→ expone la API

core Arduino
→ inicializa hardware y aporta main()

AVR-GCC
→ genera código para ATmega328P

AVRDUDE + bootloader
→ escriben el firmware en Flash

ATmega328P
→ configura PB5 y la USART

placa
→ enciende el LED y convierte UART a USB

ordenador
→ muestra los mensajes
```

También establece varias ideas que permanecerán durante todo el estudio:

- El comportamiento visible atraviesa muchas capas.
- Una API cómoda no elimina el hardware que existe debajo.
- Compilar, cargar y ejecutar son procesos distintos.
- Un mensaje expresa una decisión del software, no necesariamente confirma el
  resultado físico.
- Un ejemplo bloqueante puede ser adecuado para una primera prueba y dejar de
  serlo cuando el sistema crece.
- Git conserva un estado histórico, mientras el repositorio de estudio explica
  ese estado.

---

## 35. Qué viene después

El siguiente commit de producción es:

```text
24c0544 — Add bogde HX711 dependency
```

Ese commit no utiliza todavía el HX711. Primero declara una dependencia en
`platformio.ini`.

La [Lección 02](../02-minimal-functional/README.md) sigue el camino completo
hasta:

```text
v0.1-minimal-functional
```

y se dividirá en pasos:

| Orden | Referencia | Pregunta |
| ---: | --- | --- |
| 1 | `24c0544` | ¿Cómo declara PlatformIO una biblioteca externa? |
| 2 | `9a88a45` | ¿Cómo obtenemos una lectura bruta del HX711? |
| 3 | `32e2abd` | ¿Qué son tara, offset y lectura neta? |
| 4 | `09df97f` | ¿Cómo obtenemos un factor de calibración? |
| 5 | `3a9749a` | ¿Cómo convertimos cuentas en masa? |
| 6 | `25855fb` | ¿Cómo convertimos una pulsación con rebote en un evento? |
| 7 | `ea5ddd6` | ¿Cómo calculamos un nivel y aplicamos histéresis? |

Antes de avanzar deberíamos conservar una idea clara:

```text
esta versión todavía no es el indicador de nivel
```

Es el entorno mínimo verificado sobre el que comenzaremos a construirlo.

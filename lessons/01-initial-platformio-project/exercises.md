# Ejercicios — Lección 01

Estos ejercicios utilizan como referencia:

```text
e509f9357ce82c4e1951f55f754d13bdd4eb753f
```

Intenta resolverlos antes de abrir [`solutions.md`](solutions.md).

No todos requieren hardware. Los marcados como **Práctica física** necesitan
un Arduino Nano compatible.

---

## 1. Reconstruir el mapa

### Ejercicio 1.1

Asocia cada elemento con su responsabilidad principal:

| Elemento | Responsabilidad |
| --- | --- |
| VS Code | A. Ejecutar las instrucciones del firmware |
| PlatformIO Core | B. Editar y navegar archivos |
| AVR-GCC | C. Coordinar configuración, paquetes y tareas |
| AVRDUDE | D. Traducir y enlazar para AVR |
| Bootloader | E. Enviar el firmware al programador o bootloader |
| ATmega328P | F. Recibir el firmware y escribirlo en Flash |

### Ejercicio 1.2

Ordena el recorrido:

```text
firmware.hex
src/main.cpp
ATmega328P
AVRDUDE
AVR-GCC
bootloader
```

### Ejercicio 1.3

Explica por qué estas dos expresiones no son equivalentes:

```text
Arduino Nano
framework Arduino
```

### Ejercicio 1.4

Clasifica cada elemento:

```text
ATmega328P
Arduino Nano
atmelavr
arduino
nanoatmega328new
PlatformIO IDE
```

Categorías:

- Microcontrolador.
- Placa física.
- Plataforma de desarrollo.
- Framework.
- Identificador de placa.
- Extensión de VS Code.

---

## 2. Leer `platformio.ini`

Utiliza:

```ini
[env:nanoatmega328new]
platform = atmelavr
board = nanoatmega328new
framework = arduino
monitor_speed = 115200
```

### Ejercicio 2.1

¿Qué parte es el nombre del entorno y qué parte selecciona realmente la placa?

### Ejercicio 2.2

¿Podría cambiarse:

```ini
[env:nanoatmega328new]
```

por:

```ini
[env:prueba]
```

sin cambiar la placa? Escribe la configuración resultante.

### Ejercicio 2.3

Explica qué problema esperas si:

```cpp
Serial.begin(9600);
```

pero se conserva:

```ini
monitor_speed = 115200
```

¿Afectaría necesariamente al parpadeo?

### Ejercicio 2.4

Verdadero o falso, justificando:

> `monitor_speed = 115200` obliga al bootloader a utilizar 115200.

### Ejercicio 2.5

¿Qué información esperamos que aporte el manifiesto
`nanoatmega328new`, aunque no aparezca escrita directamente en nuestro
`platformio.ini`?

Nombra al menos cuatro propiedades.

### Ejercicio 2.6

Explica la diferencia entre:

```ini
platform = atmelavr
```

y una forma hipotética con versión fijada:

```ini
platform = atmelavr@X.Y.Z
```

### Ejercicio 2.7

¿Qué símbolo inicia un comentario en `platformio.ini`?

¿Es el mismo que se utiliza normalmente para comentar una línea en C++?

---

## 3. Estructura del proyecto

### Ejercicio 3.1

Asocia cada ruta:

```text
src/
include/
lib/
test/
.pio/
.vscode/
```

con:

- Código fuente principal.
- Cabeceras del proyecto.
- Bibliotecas privadas.
- Pruebas.
- Salidas y dependencias generadas.
- Configuración del editor.

### Ejercicio 3.2

¿Por qué las carpetas `include/`, `lib/` y `test/` contienen un `README` si
todavía no se utilizan?

### Ejercicio 3.3

¿Por qué `.pio/` debe poder borrarse y regenerarse?

### Ejercicio 3.4

¿Qué diferencia existe entre:

```text
un archivo ignorado por Git
```

y:

```text
un archivo inexistente
```

### Ejercicio 3.5

Explica qué objetivo tiene:

```gitattributes
* text=auto
```

### Ejercicio 3.6

¿Por qué se versiona:

```text
.vscode/extensions.json
```

pero se ignora:

```text
.vscode/ipch
```

### Ejercicio 3.7

El archivo `extensions.json` contiene comentarios `//`.

¿Es JSON estándar estricto? ¿Por qué VS Code puede aceptarlo?

---

## 4. Sintaxis de C++

### Ejercicio 4.1

Separa en tokens y clasifica:

```cpp
digitalWrite(LED_BUILTIN, HIGH);
```

Debes localizar:

- Identificador de función.
- Paréntesis.
- Primer argumento.
- Coma.
- Segundo argumento.
- Punto y coma.

### Ejercicio 4.2

Explica los tres componentes de:

```cpp
void setup(void)
```

### Ejercicio 4.3

¿Por qué:

```cpp
#include <Arduino.h>
```

no termina en punto y coma?

### Ejercicio 4.4

Explica la diferencia conceptual entre:

```cpp
#include <Arduino.h>
```

y:

```cpp
#include "my_header.h"
```

### Ejercicio 4.5

Clasifica cada elemento:

```cpp
void
setup
500
"LED on"
Serial
.
```

Categorías posibles:

- Palabra reservada.
- Identificador de función.
- Literal entero.
- Literal de cadena.
- Identificador de objeto.
- Operador de acceso a miembro.

### Ejercicio 4.6

En la llamada:

```cpp
pinMode(LED_BUILTIN, OUTPUT);
```

¿Qué diferencia hay entre “argumentos” y “parámetros”?

### Ejercicio 4.7

¿Por qué `src/main.cpp` se compila como C++? ¿Qué parte del código deja visible
que estamos usando una interfaz C++?

### Ejercicio 4.8

¿Son equivalentes en este archivo?

```cpp
void loop(void)
```

y:

```cpp
void loop()
```

¿Por qué conviene recordar que la respuesta sería más matizada en C?

### Ejercicio 4.9

¿Cuántos caracteres visibles contiene:

```cpp
"LED off"
```

¿Qué carácter adicional existe al final de la cadena en memoria?

¿Se transmite ese carácter con `println()`?

---

## 5. Flujo de ejecución

### Ejercicio 5.1

Ordena:

```text
loop()
bootloader
setup()
reset
inicialización Arduino
```

### Ejercicio 5.2

¿Quién llama a `setup()`?

### Ejercicio 5.3

¿Por qué `loop()` vuelve a ejecutarse después de alcanzar su llave final?

### Ejercicio 5.4

Si se pulsa RESET mientras el LED está apagado, predice la secuencia observable
posterior.

### Ejercicio 5.5

¿Por qué abrir el monitor serie puede hacer que reaparezca:

```text
Program started
```

### Ejercicio 5.6

¿Qué seguiría funcionando si se cierra VS Code después de cargar el firmware?

### Ejercicio 5.7

¿Qué afirmación es más precisa?

A.

```text
delay(500) detiene completamente el microcontrolador.
```

B.

```text
delay(500) impide que el flujo principal avance durante aproximadamente
500 ms, mientras las interrupciones pueden continuar.
```

Justifica.

---

## 6. Tiempo y predicción

Ignora primero el pequeño tiempo de ejecución adicional.

### Ejercicio 6.1

Para:

```cpp
digitalWrite(LED_BUILTIN, HIGH);
delay(500);
digitalWrite(LED_BUILTIN, LOW);
delay(500);
```

calcula:

- Tiempo encendido.
- Tiempo apagado.
- Periodo.
- Frecuencia.
- Duty cycle encendido.

### Ejercicio 6.2

Repite el cálculo para:

```cpp
digitalWrite(LED_BUILTIN, HIGH);
delay(200);
digitalWrite(LED_BUILTIN, LOW);
delay(800);
```

### Ejercicio 6.3

Repite el cálculo para:

```cpp
digitalWrite(LED_BUILTIN, HIGH);
delay(1000);
digitalWrite(LED_BUILTIN, LOW);
delay(1000);
```

### Ejercicio 6.4

Queremos aproximadamente 2 Hz con duty cycle del 50 %.

¿Qué valor común pondrías en los dos `delay()`?

### Ejercicio 6.5

Queremos un periodo aproximado de 2 s y un duty cycle encendido del 25 %.

Calcula los dos retardos.

### Ejercicio 6.6

Explica por qué la frecuencia real es un poco menor que la ideal calculada a
partir de los dos retardos.

### Ejercicio 6.7

¿Qué observarías si se elimina el primer `delay(500)` pero se conserva el
segundo?

---

## 7. GPIO y hardware

### Ejercicio 7.1

Completa:

```text
LED_BUILTIN
→ pin Arduino ______
→ pin del microcontrolador ______
→ registro de dirección ______
→ registro de salida ______
```

### Ejercicio 7.2

¿Qué valor lógico debe tener el bit de dirección de PB5 para que actúe como
salida?

### Ejercicio 7.3

¿Qué diferencia hay entre configurar una dirección y escribir un nivel?

### Ejercicio 7.4

¿Por qué es preferible:

```cpp
LED_BUILTIN
```

a:

```cpp
13
```

para expresar la intención de utilizar el LED de placa?

### Ejercicio 7.5

¿Por qué `HIGH` no debe describirse siempre como “exactamente 5 V”?

### Ejercicio 7.6

El programa imprime `LED on`.

Enumera dos fallos físicos que podrían impedir que exista luz aunque el texto
se muestre correctamente.

### Ejercicio 7.7

¿Por qué no deberíamos conectar un LED externo directamente a cualquier GPIO
basándonos únicamente en que el LED integrado funciona?

---

## 8. Comunicación serie

### Ejercicio 8.1

Ordena:

```text
monitor de PlatformIO
USART
pin TX
cable USB
Serial.println()
conversor USB-serie
```

### Ejercicio 8.2

Con 8N1, ¿cuántos bits de trama se necesitan normalmente para transportar un
byte?

### Ejercicio 8.3

Calcula la tasa útil ideal aproximada en bytes por segundo para 115200 baudios
con 8N1.

### Ejercicio 8.4

El texto:

```text
LED on
```

contiene 6 caracteres visibles. `println()` añade dos de final de línea.

Calcula:

- Bytes transmitidos.
- Bits aproximados con 8N1.
- Duración ideal a 115200 bits/s.

### Ejercicio 8.5

¿Para qué sirve el terminador nulo de una cadena?

¿Por qué no se muestra?

### Ejercicio 8.6

Explica la diferencia entre:

```text
momento en que println() acepta un byte
```

y:

```text
momento en que el último bit sale por TX
```

### Ejercicio 8.7

¿Por qué una gran cantidad de mensajes serie puede alterar la temporización
del programa?

### Ejercicio 8.8

¿Qué pines Arduino utiliza la USART principal del Nano para RX y TX?

---

## 9. Compilación y carga

### Ejercicio 9.1

Ordena las etapas:

```text
enlazado
carga
preprocesado
conversión a HEX
compilación
```

### Ejercicio 9.2

¿Qué tarea realiza el preprocesador con `LED_BUILTIN`?

### Ejercicio 9.3

¿Qué problema resuelve el enlazador en esta relación?

```text
src/main.cpp llama a digitalWrite()
wiring_digital.c contiene su implementación
```

### Ejercicio 9.4

Explica la diferencia entre:

```text
firmware.elf
```

y:

```text
firmware.hex
```

sin necesitar describir todos sus campos internos.

### Ejercicio 9.5

¿Por qué Build puede funcionar con la placa desconectada?

### Ejercicio 9.6

¿Por qué Upload necesita una ruta hacia la placa?

### Ejercicio 9.7

Si Build funciona y Upload falla, ¿qué parte de la cadena ya ha quedado
comprobada y qué parte debemos investigar?

### Ejercicio 9.8

¿Por qué elegir el bootloader incorrecto puede impedir Upload sin convertir el
código C++ en incorrecto?

---

## 10. Memoria

### Ejercicio 10.1

Asocia:

| Memoria | Característica |
| --- | --- |
| Flash | A. Estado temporal y pila |
| SRAM | B. Programa persistente |
| EEPROM | C. Datos persistentes modificables por la aplicación |

### Ejercicio 10.2

¿En qué memoria se conserva el firmware cuando se desconecta la alimentación?

### Ejercicio 10.3

¿Por qué puede existir consumo de SRAM aunque no veamos variables locales en
`main.cpp`?

### Ejercicio 10.4

¿Qué problema ayudará a resolver más adelante:

```cpp
F("texto")
```

en un AVR?

### Ejercicio 10.5

¿Por qué el mismo código fuente podría producir tamaños de firmware algo
distintos con otra versión de toolchain?

---

## 11. Git e historia

### Ejercicio 11.1

¿Qué significa que `e509f93` sea un commit raíz?

### Ejercicio 11.2

¿Por qué aparece `/dev/null` en el diff de archivos creados?

### Ejercicio 11.3

¿Qué comando permite ver el `main.cpp` histórico sin cambiar la rama actual?

### Ejercicio 11.4

¿Qué ventaja aporta:

```bash
git worktree add ../load-cell-e509f93 e509f93
```

frente a cambiar la rama de trabajo principal?

### Ejercicio 11.5

¿Por qué la copia anotada del repositorio de estudio no sustituye al commit
como fuente histórica?

### Ejercicio 11.6

El commit registra que dos archivos no terminaban con salto de línea.

¿Es necesariamente un error de compilación? ¿Por qué sigue siendo recomendable
añadir el salto final?

---

## 12. Diagnóstico

Para cada caso, escribe:

1. Qué sabemos que funciona.
2. Qué todavía no sabemos.
3. Las comprobaciones en orden.

### Caso 12.1

```text
Build termina con SUCCESS.
Upload muestra errores de sincronización.
```

### Caso 12.2

```text
El LED parpadea correctamente.
El monitor muestra símbolos ilegibles.
```

### Caso 12.3

```text
El monitor alterna LED on y LED off.
El LED integrado nunca emite luz.
```

### Caso 12.4

```text
Program started aparece cada pocos segundos sin intervención.
```

### Caso 12.5

```text
Al abrir el monitor aparece Program started una vez.
```

¿Es necesariamente un fallo?

### Caso 12.6

```text
El ordenador detecta un puerto COM.
PlatformIO no logra cargar.
```

¿Demuestra la presencia del puerto que el bootloader seleccionado sea correcto?

---

## 13. Modificaciones razonadas

Antes de tocar el código, escribe la predicción.

### Ejercicio 13.1 — Práctica física

Cambia ambos retardos a:

```cpp
delay(1000);
```

Registra:

- Predicción.
- Resultado observado.
- Explicación si difieren.

### Ejercicio 13.2 — Práctica física

Configura:

```text
100 ms encendido
900 ms apagado
```

Calcula periodo, frecuencia y duty cycle.

### Ejercicio 13.3 — Práctica física

Cambia el firmware a 9600 y deja el monitor a 115200.

Comprueba por separado:

- LED.
- Texto.

Después restaura la coincidencia.

### Ejercicio 13.4 — Práctica física

Comenta temporalmente las tres llamadas a `Serial.println()`.

¿Cambia el comportamiento esencial del LED?

### Ejercicio 13.5 — Práctica física opcional

Con un osciloscopio o analizador lógico y una conexión segura, observa D13.

Comprueba:

- Nivel alto.
- Nivel bajo.
- Periodo.
- Duty cycle.

No conectes la masa de un osciloscopio de sobremesa sin comprender su relación
con tierra y con la alimentación del circuito.

### Ejercicio 13.6

Reescribe el comportamiento en pseudocódigo sin utilizar nombres de Arduino.

### Ejercicio 13.7

Escribe una variante que empiece apagada durante 500 ms y después se encienda
durante 500 ms.

Actualiza también los mensajes para que describan el orden real.

---

## 14. Explicación profunda

### Ejercicio 14.1

Explica esta frase:

> `setup()` y `loop()` pertenecen a nuestro programa, pero la política que
> decide cuándo llamarlas pertenece en esta etapa al framework Arduino.

### Ejercicio 14.2

Explica esta frase:

> `Serial.println("LED on")` proporciona observabilidad del flujo del software,
> no realimentación física.

### Ejercicio 14.3

Explica por qué `delay()` es una solución razonable aquí y una mala candidata
para el firmware completo con botones, consola e indicadores.

### Ejercicio 14.4

Explica cómo este commit reduce el número de causas posibles cuando el HX711 se
añada en el siguiente experimento.

### Ejercicio 14.5

¿Qué dependencia está oculta por cada una de estas líneas?

```cpp
pinMode(LED_BUILTIN, OUTPUT);
Serial.begin(115200);
delay(500);
```

### Ejercicio 14.6

¿Qué parte de esta lección volverá a aparecer cuando el proyecto llegue al
punto de entrada AVR propio?

---

## 15. Autoevaluación final

Marca cada afirmación únicamente cuando puedas explicarla sin leer:

- [ ] Distingo editor, extensión, sistema de construcción, toolchain,
      framework, bootloader, placa y microcontrolador.
- [ ] Puedo leer cada línea de `platformio.ini`.
- [ ] Entiendo por qué `monitor_speed` y `Serial.begin()` deben coincidir.
- [ ] Sé qué contienen `src/`, `include/`, `lib/`, `test/` y `.pio/`.
- [ ] Puedo explicar `.gitignore` y `.gitattributes`.
- [ ] Puedo descomponer una definición y una llamada de función.
- [ ] Sé por qué `main.cpp` es C++.
- [ ] Entiendo `#include <Arduino.h>`.
- [ ] Sé quién llama a `setup()` y repite `loop()`.
- [ ] Puedo seguir D13 hasta PB5, DDRB y PORTB.
- [ ] Puedo seguir un texto desde `println()` hasta el monitor.
- [ ] Distingo tiempo ideal y tiempo real.
- [ ] Distingo Build, Upload y Monitor.
- [ ] Puedo diagnosticar una carga fallida sin culpar inmediatamente al código.
- [ ] Sé qué afirma y qué no afirma este primer commit.

Cuando todas las casillas sean verdaderas, vuelve al
[`README.md`](README.md#35-qué-viene-después) para situar la Lección 02.

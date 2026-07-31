# Soluciones — Lección 01

Estas soluciones sirven para contrastar el razonamiento. Una respuesta
equivalente expresada con otras palabras también puede ser correcta.

---

## 1. Reconstruir el mapa

### Solución 1.1

| Elemento | Responsabilidad |
| --- | --- |
| VS Code | B. Editar y navegar archivos |
| PlatformIO Core | C. Coordinar configuración, paquetes y tareas |
| AVR-GCC | D. Traducir y enlazar para AVR |
| AVRDUDE | E. Enviar el firmware al programador o bootloader |
| Bootloader | F. Recibir el firmware y escribirlo en Flash |
| ATmega328P | A. Ejecutar las instrucciones del firmware |

### Solución 1.2

```text
src/main.cpp
→ AVR-GCC
→ firmware.hex
→ AVRDUDE
→ bootloader
→ ATmega328P
```

PlatformIO coordina varias de estas transiciones aunque no estuviese incluido
en la lista.

### Solución 1.3

Arduino Nano es una placa física. Incluye ATmega328P, alimentación, reloj,
reset, USB-serie, LED y conectores.

El framework Arduino es software. Proporciona inicialización, API y el modelo
`setup()`/`loop()`.

### Solución 1.4

| Elemento | Categoría |
| --- | --- |
| ATmega328P | Microcontrolador |
| Arduino Nano | Placa física |
| `atmelavr` | Plataforma de desarrollo |
| `arduino` | Framework |
| `nanoatmega328new` | Identificador de placa |
| PlatformIO IDE | Extensión de VS Code |

---

## 2. Leer `platformio.ini`

### Solución 2.1

En:

```ini
[env:nanoatmega328new]
```

`nanoatmega328new` es el nombre del entorno.

La placa se selecciona mediante:

```ini
board = nanoatmega328new
```

Los valores coinciden por conveniencia, pero sus responsabilidades son
diferentes.

### Solución 2.2

Sí:

```ini
[env:prueba]
platform = atmelavr
board = nanoatmega328new
framework = arduino
monitor_speed = 115200
```

La placa no cambia porque `board` conserva el mismo valor.

### Solución 2.3

El firmware transmite a 9600 y el monitor intenta muestrear a 115200. El texto
será ilegible o no se interpretará correctamente.

El parpadeo GPIO no depende de esa coincidencia, por lo que debería continuar.

### Solución 2.4

Falso.

`monitor_speed` configura el monitor de la aplicación. La carga utiliza los
parámetros de upload del manifiesto de placa, salvo que se sobrescriban con
opciones específicas.

### Solución 2.5

Por ejemplo:

- Microcontrolador ATmega328P.
- Frecuencia de 16 MHz.
- Variante de pines.
- Tamaño de SRAM.
- Límite de Flash para la aplicación.
- Protocolo de carga.
- Velocidad de carga.
- Archivo o tipo de bootloader.

### Solución 2.6

Sin versión, PlatformIO puede resolver una versión disponible de `atmelavr`.
Con una versión fijada se reduce la variación de esa dependencia y mejora la
reproducibilidad.

Fijar solo la plataforma no siempre garantiza por sí mismo cada paquete
transitivo, pero es un paso hacia una construcción más controlada.

### Solución 2.7

En `platformio.ini` se utiliza:

```ini
; comentario
```

En C++ se usa normalmente:

```cpp
// comentario
```

o:

```cpp
/* comentario */
```

---

## 3. Estructura del proyecto

### Solución 3.1

| Ruta | Función |
| --- | --- |
| `src/` | Código fuente principal |
| `include/` | Cabeceras del proyecto |
| `lib/` | Bibliotecas privadas |
| `test/` | Pruebas |
| `.pio/` | Salidas y dependencias generadas |
| `.vscode/` | Configuración del editor |

### Solución 3.2

Git no registra directorios vacíos. Los `README` hacen que las carpetas existan
en el commit y explican su finalidad futura.

### Solución 3.3

`.pio/` contiene resultados derivados del código y la configuración. Una
construcción limpia debe poder recrearlo al resolver paquetes y compilar.

Si un archivo generado fuese la única copia de información esencial, el
proyecto no sería reproducible desde sus fuentes.

### Solución 3.4

Ignorado significa que Git no lo propone normalmente como archivo nuevo para
versionar. Puede existir y ser utilizado.

Inexistente significa que no está en el sistema de archivos.

### Solución 3.5

Git intenta reconocer archivos de texto y normalizar sus finales de línea en
la representación guardada, evitando diffs causados únicamente por LF frente
a CRLF.

### Solución 3.6

`extensions.json` comunica una recomendación útil para cualquier persona que
abra el proyecto.

`ipch` es una caché local generada, dependiente del equipo y regenerable.

### Solución 3.7

No es JSON estándar estricto porque JSON no admite comentarios.

VS Code interpreta sus archivos de configuración mediante una variante con
comentarios, frecuentemente llamada JSONC.

---

## 4. Sintaxis de C++

### Solución 4.1

```text
digitalWrite  → identificador de función
(             → abre lista de argumentos
LED_BUILTIN   → primer argumento
,             → separador
HIGH          → segundo argumento
)             → cierra lista
;             → termina sentencia
```

### Solución 4.2

```text
void:
no devuelve valor

setup:
nombre de función

(void):
no recibe parámetros
```

### Solución 4.3

Es una directiva de preprocesado, no una sentencia C++.

### Solución 4.4

Los signos `< >` solicitan búsqueda en las rutas de inclusión configuradas
para cabeceras del sistema, framework o bibliotecas.

Las comillas suelen dar prioridad a reglas y rutas apropiadas para una
cabecera local del proyecto.

Los detalles exactos dependen de las opciones del preprocesador.

### Solución 4.5

| Elemento | Clase |
| --- | --- |
| `void` | Palabra reservada |
| `setup` | Identificador de función |
| `500` | Literal entero |
| `"LED on"` | Literal de cadena |
| `Serial` | Identificador de objeto |
| `.` | Operador de acceso a miembro |

### Solución 4.6

Los parámetros aparecen en la declaración o definición y describen las
entradas que acepta la función.

Los argumentos son los valores o expresiones proporcionados en una llamada
concreta.

### Solución 4.7

La extensión `.cpp` selecciona C++.

`Serial.begin(...)` muestra una interfaz orientada a objeto: se accede con `.`
a una función miembro de `Serial`.

### Solución 4.8

Sí, en C++ ambas formas expresan una función sin parámetros.

En C, una lista vacía tradicionalmente no especifica de la misma manera que no
existan parámetros. `(void)` lo expresa explícitamente.

### Solución 4.9

`LED off` tiene 7 caracteres visibles.

En memoria le sigue:

```text
'\0'
```

El terminador indica el final de la cadena y no se transmite. `println()` añade
por separado el final de línea.

---

## 5. Flujo de ejecución

### Solución 5.1

```text
reset
→ bootloader
→ inicialización Arduino
→ setup()
→ loop()
```

`loop()` continúa siendo llamada repetidamente.

### Solución 5.2

La llama la función `main()` proporcionada por el core Arduino.

### Solución 5.3

Al retornar `loop()`, el control vuelve al bucle infinito de `main()`, que la
llama otra vez.

El nombre no crea la repetición por sí solo.

### Solución 5.4

De forma ideal:

1. Se interrumpe la ejecución.
2. Pasa el bootloader.
3. Se inicializa el core.
4. `setup()` configura LED y serie.
5. Aparece `Program started`.
6. La primera vuelta solicita LED encendido.
7. Aparece `LED on`.

Puede existir actividad breve del LED durante arranque o carga que no proceda
del `loop()` de la aplicación.

### Solución 5.5

Abrir el puerto suele modificar DTR. En el Nano típico, el circuito convierte
ese cambio en un pulso de reset. El firmware comienza de nuevo y vuelve a
ejecutar `setup()`.

### Solución 5.6

El firmware ya está en la Flash y el ATmega328P lo ejecuta. El LED continúa.

Sin un monitor conectado no veremos los mensajes, pero la placa no necesita
VS Code para ejecutar.

### Solución 5.7

B es más precisa.

El flujo principal no llega a la siguiente sentencia, pero Timer 0 y la USART
pueden continuar mediante interrupciones. La CPU tampoco entra
necesariamente en sueño.

---

## 6. Tiempo y predicción

### Solución 6.1

```text
encendido = 500 ms
apagado = 500 ms
periodo = 1000 ms = 1 s
frecuencia = 1 / 1 s = 1 Hz
duty cycle = 500 / 1000 = 50 %
```

### Solución 6.2

```text
encendido = 200 ms
apagado = 800 ms
periodo = 1000 ms = 1 s
frecuencia = 1 Hz
duty cycle = 200 / 1000 = 20 %
```

### Solución 6.3

```text
encendido = 1000 ms
apagado = 1000 ms
periodo = 2000 ms = 2 s
frecuencia = 1 / 2 s = 0,5 Hz
duty cycle = 50 %
```

### Solución 6.4

Para 2 Hz:

```text
T = 1 / f = 1 / 2 = 0,5 s = 500 ms
```

Con 50 %:

```text
delay encendido ≈ 250 ms
delay apagado ≈ 250 ms
```

### Solución 6.5

Periodo:

```text
2000 ms
```

Encendido:

```text
0,25 × 2000 ms = 500 ms
```

Apagado:

```text
2000 ms - 500 ms = 1500 ms
```

### Solución 6.6

También se ejecutan `digitalWrite()`, `println()`, retornos, llamadas e
interrupciones. Ese tiempo se suma al periodo.

### Solución 6.7

El LED se encendería y se apagaría casi inmediatamente. Permanecería apagado
unos 500 ms. El pulso alto podría ser difícil de percibir a simple vista.

---

## 7. GPIO y hardware

### Solución 7.1

```text
LED_BUILTIN
→ pin Arduino D13
→ pin del microcontrolador PB5
→ registro de dirección DDRB
→ registro de salida PORTB
```

### Solución 7.2

```text
DDRB5 = 1
```

### Solución 7.3

La dirección determina si el pin actúa como entrada o salida.

El nivel determina qué valor lógico conduce cuando ya está configurado como
salida.

### Solución 7.4

`LED_BUILTIN` expresa la intención y permite que la variante de placa aporte el
pin correcto. `13` solo expresa un número y acopla directamente el código al
mapa de una placa concreta.

### Solución 7.5

`HIGH` describe un estado lógico. La tensión real depende de VCC, carga,
corriente y características eléctricas. Bajo carga puede no coincidir
exactamente con la tensión nominal.

### Solución 7.6

Ejemplos:

- LED integrado averiado.
- Resistencia o pista abierta.
- Variante o pin distinto en una placa compatible.
- Problema de soldadura.

El mensaje solo confirma el flujo del software.

### Solución 7.7

El LED integrado ya tiene circuito y resistencia limitadora. Un LED externo
requiere diseñar su corriente y respetar límites del GPIO. También hay que
considerar polaridad, tensión y retorno.

---

## 8. Comunicación serie

### Solución 8.1

```text
Serial.println()
→ USART
→ pin TX
→ conversor USB-serie
→ cable USB
→ monitor de PlatformIO
```

El sistema operativo y su controlador también intervienen.

### Solución 8.2

Normalmente 10:

```text
1 inicio + 8 datos + 1 parada
```

### Solución 8.3

```text
115200 bits/s ÷ 10 bits/byte = 11520 bytes/s
```

Es un máximo ideal aproximado sin contar otras limitaciones.

### Solución 8.4

```text
6 caracteres + 2 de final = 8 bytes
8 bytes × 10 bits/byte = 80 bits
80 / 115200 s ≈ 0,000694 s ≈ 0,694 ms
```

### Solución 8.5

Permite que una función encuentre el final del texto. La función deja de leer
al encontrarlo y no lo entrega como carácter de contenido.

### Solución 8.6

`println()` puede copiar o encolar datos en un buffer. El periférico los
transmite después bit a bit mediante hardware e interrupciones. Aceptar el dato
y terminar su transmisión física no son el mismo evento.

### Solución 8.7

Si el buffer se llena, la escritura puede esperar. Además, preparar, copiar y
transmitir información consume CPU, interrupciones y ancho de banda.

### Solución 8.8

```text
D0 / PD0:
RX

D1 / PD1:
TX
```

---

## 9. Compilación y carga

### Solución 9.1

```text
preprocesado
→ compilación
→ enlazado
→ conversión a HEX
→ carga
```

El ensamblado interviene dentro de la cadena de construcción aunque no estaba
en la lista.

### Solución 9.2

Expande la definición aportada por la variante de placa, haciendo disponible
el número o expresión que representa el LED integrado.

### Solución 9.3

Resuelve la referencia de la llamada con la definición compilada que debe
ejecutarse y la incorpora al programa final con sus direcciones.

### Solución 9.4

ELF es el resultado enlazado que puede conservar código, datos, símbolos y
metadatos.

HEX representa bytes y direcciones en un formato habitual para programar la
Flash.

### Solución 9.5

Build necesita archivos, paquetes y toolchain en el ordenador. No necesita
transferir nada al hardware.

### Solución 9.6

Upload debe enviar bytes a un dispositivo real mediante un puerto,
programador o interfaz de carga.

### Solución 9.7

Ya sabemos que la configuración y el código han podido producir un firmware.

Debemos investigar puerto, cable, controlador, reset, bootloader, alimentación
y parámetros de carga.

### Solución 9.8

El código se compila para el mismo microcontrolador, pero la herramienta y el
bootloader discrepan sobre protocolo o velocidad. Es un fallo de transferencia,
no necesariamente del lenguaje ni de la lógica.

---

## 10. Memoria

### Solución 10.1

| Memoria | Característica |
| --- | --- |
| Flash | B. Programa persistente |
| SRAM | A. Estado temporal y pila |
| EEPROM | C. Datos persistentes modificables por la aplicación |

### Solución 10.2

En Flash.

### Solución 10.3

El framework usa variables y buffers; existe una pila de llamadas; las
interrupciones guardan contexto; y algunos datos constantes ordinarios pueden
necesitar espacio de datos.

### Solución 10.4

Permite imprimir texto almacenado para lectura desde Flash sin mantener la
misma copia ordinaria en SRAM, reduciendo el consumo de la escasa SRAM del
ATmega328P.

### Solución 10.5

Pueden cambiar optimizaciones, implementación del core, bibliotecas,
eliminación de código no usado y generación de instrucciones.

---

## 11. Git e historia

### Solución 11.1

Es el primer commit y no tiene padre.

### Solución 11.2

Git compara un archivo recién creado con la ausencia anterior, representada en
el diff como `/dev/null`.

### Solución 11.3

```bash
git show e509f93:src/main.cpp
```

### Solución 11.4

Crea una carpeta de trabajo separada para inspeccionar y compilar el commit sin
mover `HEAD` ni alterar los archivos de la rama principal actual.

### Solución 11.5

Contiene comentarios y organización didáctica añadidos después. El objeto Git
identificado por el hash es el estado histórico auténtico e inmutable.

### Solución 11.6

No es necesariamente un error de compilación.

El salto final es una convención robusta para archivos de texto y evita avisos
o representaciones especiales en herramientas y diffs.

---

## 12. Diagnóstico

### Solución 12.1

Sabemos:

- PlatformIO pudo producir el firmware.

No sabemos:

- Si existe comunicación correcta con la placa y el bootloader.

Orden posible:

1. Confirmar placa alimentada.
2. Confirmar cable de datos.
3. Listar y seleccionar puerto.
4. Cerrar otros programas que usen el puerto.
5. Comprobar controlador USB-serie.
6. Comprobar variante de bootloader.
7. Observar reset automático.
8. Probar reset manual en el momento apropiado si procede.

### Solución 12.2

Sabemos:

- Firmware, CPU y ruta GPIO funcionan.
- Es probable que `loop()` se ejecute.

Investigar:

1. Igualdad entre `Serial.begin()` y `monitor_speed`.
2. Puerto correcto.
3. Reloj/placa correctos.
4. Calidad de la ruta serie.

### Solución 12.3

Sabemos:

- El programa alcanza las sentencias serie.
- La CPU y la comunicación funcionan.

Investigar:

1. LED observado.
2. Correspondencia de `LED_BUILTIN`.
3. Placa y variante.
4. LED, resistencia, pista o soldadura.
5. Medir D13 con un instrumento adecuado.

### Solución 12.4

`setup()` está volviendo a ejecutarse. Investigar:

- Alimentación inestable.
- Línea RESET.
- DTR.
- Watchdog externo o estado previo, si existiese.
- Cable o conexión.

En este commit el `loop()` no llama a `setup()`.

### Solución 12.5

No necesariamente.

La apertura puede activar DTR y resetear un Nano típico. Ver una vez el mensaje
al abrir puede ser el comportamiento esperado.

### Solución 12.6

No.

El puerto demuestra que el sistema operativo detectó una interfaz serie. No
demuestra que los parámetros seleccionados correspondan con el bootloader del
ATmega328P.

---

## 13. Modificaciones razonadas

### Solución 13.1

Predicción ideal:

```text
1 s encendido
1 s apagado
periodo ≈ 2 s
frecuencia ≈ 0,5 Hz
duty cycle ≈ 50 %
```

### Solución 13.2

```text
periodo = 100 + 900 = 1000 ms = 1 s
frecuencia = 1 Hz
duty cycle = 100 / 1000 = 10 %
```

### Solución 13.3

El LED debe continuar con su secuencia. El texto será ilegible mientras las
velocidades no coincidan. Al restaurarlas, la interpretación vuelve a ser
correcta.

### Solución 13.4

El LED conserva su comportamiento esencial. El periodo puede aproximarse un
poco más a la suma de retardos al eliminar el trabajo serie.

### Solución 13.5

Se espera una onda cuadrada aproximada:

```text
nivel alto ≈ 500 ms
nivel bajo ≈ 500 ms
periodo ligeramente superior a 1 s
duty cycle cercano a 50 %
```

### Solución 13.6

Ejemplo:

```text
configurar indicador como salida
configurar canal de diagnóstico
anunciar arranque

repetir:
    activar indicador
    anunciar activación
    esperar medio segundo
    desactivar indicador
    anunciar desactivación
    esperar medio segundo
```

### Solución 13.7

Una posibilidad:

```cpp
void loop(void)
{
    digitalWrite(LED_BUILTIN, LOW);
    Serial.println("LED off");
    delay(500);

    digitalWrite(LED_BUILTIN, HIGH);
    Serial.println("LED on");
    delay(500);
}
```

La configuración inicial en `setup()` no cambia.

---

## 14. Explicación profunda

### Solución 14.1

Nosotros definimos qué hacen las funciones. El core Arduino aporta `main()` y
decide llamar una vez a `setup()` y repetidamente a `loop()`.

Esto separa:

```text
contenido de las tareas
```

de:

```text
política de ejecución
```

### Solución 14.2

El mensaje demuestra que el flujo alcanzó la llamada y expresa el estado
ordenado. No existe sensor de luz ni lectura de retorno del pin que confirme el
resultado físico.

### Solución 14.3

Aquí solo hay una secuencia y el bloqueo hace el blink fácil de entender.

En el producto completo, esperar impediría que el flujo principal atendiese a
tiempo botones, consola, medida e indicadores. Necesitaremos actualizar tareas
sin detener a las demás.

### Solución 14.4

Antes de integrar el HX711 ya sabemos que:

- La placa puede programarse.
- El código básico se ejecuta.
- El LED funciona.
- La ruta serie funciona.
- El entorno PlatformIO está configurado.

Si falla la siguiente versión, la nueva dependencia y sus conexiones son
candidatos más específicos.

### Solución 14.5

```text
pinMode(...):
mapa de pines, registros GPIO y core Arduino

Serial.begin(...):
objeto HardwareSerial, USART, reloj y ruta USB-serie

delay(...):
Timer 0, interrupciones y base temporal Arduino
```

### Solución 14.6

Volveremos a estudiar:

- Qué ocurre antes de la lógica de aplicación.
- Quién define `main()`.
- Cómo se inicializa el hardware.
- Cómo se crea el bucle infinito.
- Cómo se llama a la coordinación de la aplicación.

En la etapa bare-metal esa política dejará de pertenecer al core Arduino y
pasará al proyecto.

---

## 15. Autoevaluación final

No existe una única respuesta escrita para las casillas. Deben validarse
mediante explicación y práctica.

Una señal útil de comprensión es poder conectar varias capas en una sola
respuesta. Por ejemplo:

```text
LED_BUILTIN lo aporta la variante seleccionada por el manifiesto de placa;
pinMode lo convierte en puerto y máscara y configura DDRB5; digitalWrite
modifica PORTB5; el nivel físico actúa sobre el LED integrado.
```

Si esa explicación todavía requiere copiar frases sin comprenderlas, vuelve a
los apartados 8, 12, 13, 15 y 17 del
[`README principal`](README.md).

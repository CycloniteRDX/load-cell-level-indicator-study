# Soluciones — Lección 15

## 1. Historia, alcance y arquitectura

### Solución 1.1

El tag inicial es `v0.13-console-abstraction`; el primer commit del tramo es
`68b8da7`; la estrategia USART comienza en `51783b6`; y el tag final es
`v0.14-direct-avr-uart`, sobre `5ee6f9f`.

### Solución 1.2

En orden: `68b8da7` completa memoria histórica; `51783b6` diseña USART;
`dbd890f` aísla el backend; `f1da888` añade configuración y TX; `460ef9b`
añade ISR y RX; `fd7ffdb` selecciona AVR; `11ad3df` descarta durante estados
ocupados; `fba9ff7` registra validación; y `5ee6f9f` corrige el descarte tras la
tara de cero.

### Solución 1.3

Porque la lección reproduce el tramo histórico exacto posterior a `v0.13`. El
commit corrige datos que eran deuda del hito anterior y es el primer descendiente
antes de la estrategia USART. Ocultarlo convertiría el relato en una secuencia
didáctica inventada, distinta de Git.

### Solución 1.4

Antes: `app -> console -> hal_serial -> hal_serial_arduino -> HardwareSerial`.
Después: `app -> console -> hal_serial -> hal_serial_avr -> USART0`. Las tres
primeras capas conservan su responsabilidad.

### Solución 1.5

`v0.13` movió cadenas, CRLF, enteros y floats a `console.c` y dejó una HAL de
bytes. El backend físico solo implementa inicialización, disponibilidad,
lectura y escritura de bytes; nunca necesita conocer cómo se construye un
número decimal.

### Solución 1.6

Permanecen el contrato `hal_serial.h` y los módulos portátiles `console.c` y
`console.h`. La lógica de comandos de `app.cpp` no necesita cambiar para
seleccionar el backend; sus cambios posteriores responden al comportamiento
descubierto durante la validación.

### Solución 1.7

La selección del backend ya funcionaba con el contrato existente. `app.cpp` se
modifica para decidir qué hacer con eventos que llegan durante bloqueos, una
política de dominio aplicable a cualquier backend RX asíncrono. No se cambia
para conocer registros, buffers ni detalles de USART.

### Solución 1.8

Significado de `c` y política durante tara: aplicación. CRLF y float con seis
decimales: consola. Byte RX y divisor de baud rate: backend `hal_serial_avr.c`.
La HAL pública define el contrato del byte, pero no calcula el divisor.

---

## 2. USART0, pines y trama

### Solución 2.1

UART solo expresa transmisión y recepción asíncronas. USART también puede
trabajar de forma síncrona. USART0 se usa aquí en modo asíncrono, por lo que su
comportamiento práctico es el de una UART.

### Solución 2.2

RXD0 corresponde a `PD0`, pin D0/RX del Nano. TXD0 corresponde a `PD1`, pin
D1/TX.

### Solución 2.3

El conversor USB-serie está conectado a las mismas señales físicas de USART0.
HardwareSerial era software que configuraba el periférico; no era el enlace
físico. El backend directo configura los registros y produce las mismas tramas.

### Solución 2.4

El bootloader usa USART0 antes de saltar a la aplicación. Después, el firmware
es propietario del periférico y lo reinicializa. Son etapas temporales, no dos
implementaciones ejecutándose simultáneamente.

### Solución 2.5

Una trama lleva un bit de inicio, ocho bits de datos, ningún bit de paridad y
un bit de parada: diez bits físicos en total por byte útil.

### Solución 2.6

`UMSEL01:0 = 00`, `UPM01:0 = 00`, `USBS0 = 0` y `UCSZ02:0 = 011`.

### Solución 2.7

La asignación de `UCSR0B` solo incluye las máscaras de `RXCIE0`, `RXEN0` y
`TXEN0`. Todos los demás bits, incluido `UCSZ02`, quedan a cero. Los dos bits
bajos del tamaño se fijan en `UCSR0C`.

### Solución 2.8

Son diez bits físicos para ocho bits útiles. La eficiencia de datos es
`8 / 10 = 0,8`, es decir, 80 %, sin contar pausas adicionales entre tramas.

---

## 3. Registros y configuración

### Solución 3.1

`UCSR0A` contiene estado y `U2X0`; `UCSR0B` habilita RX, TX e interrupciones;
`UCSR0C` fija modo y trama; `UBRR0H/L` contienen el divisor de baud; `UDR0`
entrega el byte recibido al leer y acepta el siguiente byte TX al escribir.

### Solución 3.2

El nombre C representa una dirección de E/S conectada a dos rutas internas. El
hardware define efectos distintos para lectura y escritura. No es una celda
ordinaria cuyo valor simplemente se reemplace.

### Solución 3.3

Activa doble velocidad asíncrona, haciendo que la fórmula use factor 8 en vez
de 16. La asignación completa deja desactivado `MPCM0`.

### Solución 3.4

`RXCIE0`, `RXEN0` y `TXEN0`: interrupción por recepción completa, receptor y
transmisor.

### Solución 3.5

Si se habilitase antes, un byte entrante podría ejecutar la ISR mientras el
divisor, el formato o el buffer aún están en transición. Habilitar al final
publica una configuración coherente de una sola vez.

### Solución 3.6

Deshabilita receptor, transmisor y todas las interrupciones controladas desde
ese registro. También deja a cero `UCSZ02` y demás opciones alojadas allí.

### Solución 3.7

La asignación establece tanto unos como ceros conocidos. El OR conserva otros
bits previos, como `MPCM0`, que podrían dejar un modo no deseado. La
inicialización busca un estado completo y determinista.

### Solución 3.8

`UCSR0A = _BV(U2X0);`, `UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);` y
`UCSR0B = _BV(RXCIE0) | _BV(RXEN0) | _BV(TXEN0);`.

---

## 4. Baud rate y aritmética defensiva

### Solución 4.1

`baud = F_CPU / (8 × (UBRR0 + 1))`.

### Solución 4.2

`8 × 115200 = 921600`; la mitad para redondeo es `460800`;
`(16000000 + 460800) / 921600 = 17` con división entera; y
`UBRR0 = 17 - 1 = 16`.

### Solución 4.3

`16000000 / (8 × 17) = 16000000 / 136 = 117647,0588` baudios
aproximadamente.

### Solución 4.4

`(117647,0588 - 115200) / 115200 × 100 = +2,124 %`, aproximadamente
`+2,12 %`. El signo es positivo: el enlace físico funciona algo más rápido que
el nominal.

### Solución 4.5

La división entera trunca. Añadir media unidad del denominador antes de dividir
transforma el truncamiento en redondeo al entero más próximo para valores
positivos.

### Solución 4.6

Puntero de salida nulo; baud cero; overflow de `8 × baud`; overflow de
`F_CPU + denominator/2`; divisor redondeado cero; o resultado superior a
`0x0FFF`.

### Solución 4.7

El overflow unsigned produce un valor módulo 2 elevado al ancho, que ya ha
perdido la información necesaria. Una comparación posterior podría aceptar un
resultado pequeño pero falso. La condición previa demuestra que la operación
es representable antes de ejecutarla.

### Solución 4.8

`16000000 / (8 × (4095 + 1)) = 16000000 / 32768 = 488,28125` baudios.
Es el baud físico ideal asociado al divisor máximo; los límites exactos de una
solicitud redondeada dependen del algoritmo de redondeo.

---

## 5. Inicialización y regiones críticas

### Solución 5.1

Entrar preservando `SREG`; poner `UCSR0B` a cero; reiniciar índices; fijar
`U2X0`; cargar `UBRR0H/L`; configurar 8N1; habilitar RX, TX y RXCIE; restaurar
el estado crítico anterior.

### Solución 5.2

Evita que receptor, transmisor o ISR utilicen una mezcla de valores antiguos
y nuevos. También impide una recepción publicada mientras los índices se
reinician.

### Solución 5.3

Podría leer un byte recibido con velocidad o trama antigua y publicarlo en un
buffer que se está reseteando. El resultado sería una carrera o un carácter
sin interpretación fiable.

### Solución 5.4

La función puede ser llamada dentro de otra sección crítica. Ejecutar `sei()`
rompería el contrato del llamador al habilitar interrupciones prematuramente.
Restaurar `SREG` conserva la composición.

### Solución 5.5

Asigna cero a `rx_head` y `rx_tail`; la cola pasa a estar vacía sin necesidad
de borrar físicamente cada byte del array.

### Solución 5.6

Los caracteres podrían haberse recibido con otra velocidad, formato o sesión.
Además, conservarlos haría que una nueva inicialización no partiera de un
estado bien definido.

### Solución 5.7

Se llama a `serial_disable()`: `UCSR0B` queda a cero y los índices quedan a
cero. La región crítica restaura el estado original, que ya era interrupciones
deshabilitadas; no ejecuta una habilitación global.

### Solución 5.8

Ejemplo: `rx_head == rx_tail == 0`; `U2X0 = 1`; `UBRR0` contiene el divisor
validado; 8N1 está seleccionado; RX, TX y RXCIE están activos; y el flag global
de interrupciones coincide con el estado que había al entrar.

---

## 6. Transmisión por polling

### Solución 6.1

Indica que el registro de datos TX puede aceptar un nuevo byte. No afirma que
el último bit del byte anterior ya haya abandonado físicamente el pin.

### Solución 6.2

Para encadenar salida solo hace falta no sobrescribir el registro de datos.
`UDRE0` anuncia espacio; esperar `TXC0` serializaría innecesariamente hasta el
final físico de cada trama.

### Solución 6.3

Entrega el byte a la ruta transmisora. El hardware lo moverá al registro de
desplazamiento cuando corresponda y generará inicio, datos y parada por TXD0.

### Solución 6.4

Sí, espera en el `while` si `UDRE0` es cero. La función no llama a `cli()` ni
entra en una región crítica, por lo que conserva el estado global que ya
existiese y las ISR pueden ejecutarse si estaban habilitadas.

### Solución 6.5

La aplicación produce los bytes de forma síncrona y tolera una espera breve.
No necesita continuar calculando mientras una cola TX se vacía. Eliminar esa
cola ahorra SRAM, índices e ISR.

### Solución 6.6

Antes de apagar un transceptor externo, deshabilitar la UART o cambiar la
dirección de un bus half-duplex, debe asegurarse que el último bit ya salió. En
ese caso interesaría `TXC0`, no solo `UDRE0`.

### Solución 6.7

Diez bits divididos por `117647 bit/s` dan aproximadamente `85 µs` por trama.
El valor nominal a 115200 daría unos `86,8 µs`.

### Solución 6.8

Polling solo necesita el byte argumento y el estado hardware. TX por ISR
requiere array, head, tail, política de lleno/vacío, habilitar/deshabilitar la
interrupción de registro vacío y resolver concurrencia entre productor e ISR.

---

## 7. ISR y recepción

### Solución 7.1

La finalización de la recepción de un byte por USART0 con la interrupción
`RXCIE0` habilitada y las interrupciones globales activas.

### Solución 7.2

Captura el dato asociado al evento y libera la ruta de recepción para el
siguiente byte. Aplazar la lectura aumenta el riesgo de overrun y mantiene el
hardware pendiente innecesariamente.

### Solución 7.3

Toma snapshots de índices, calcula ocupación, descarta si está lleno o escribe
el byte en el slot y, finalmente, incrementa `rx_head` para publicarlo.

### Solución 7.4

La impresión es bloqueante, llama otra vez al transporte serie y puede tardar
muchas tramas. Desde la propia ISR podría producir latencia extrema, reentrada
problemática o bloqueo. El diagnóstico debe registrarse en estado y mostrarse
desde código normal.

### Solución 7.5

Conecta el nombre al vector correcto y hace que el compilador genere el
protocolo de entrada/salida de una ISR, incluidos salvado de estado y retorno
de interrupción. Una función C normal no queda en la tabla por declararla.

### Solución 7.6

El hardware saltaría al handler por defecto o a otra rutina, no al código del
buffer. Podrían perderse bytes o reiniciarse el programa según la configuración
del vector por defecto. AVR-libc suele advertir nombres sospechosos.

### Solución 7.7

RXD0 recibe la trama; USART0 reconstruye el byte; `USART_RX_vect` lee `UDR0`;
la ISR escribe `rx_buffer[head & 63]` y avanza `head`; `console_read_char()`
consulta y lee por HAL; `process_console_commands()` entra en el caso `t`.

### Solución 7.8

Apropiadas: leer `UDR0`, escribir un slot y avanzar `head` después de escribir.
Inapropiadas: dividir floats y esperar espacio. La ISR debe ser finita y breve.

---

## 8. Ring buffer y aritmética modular

### Solución 8.1

Contiene 64 elementos `uint8_t`. `rx_head` y `rx_tail` también son
`volatile uint8_t`.

### Solución 8.2

El contador representa progreso módulo 256 y permite medir distancia. La
posición física solo selecciona una de 64 celdas mediante `counter & 63`.

### Solución 8.3

Con máscara 63: 62 -> 62; 63 -> 63; 64 -> 0; 65 -> 1; 130 -> 2.

### Solución 8.4

La resta matemática es -252. Módulo 256 produce 4, así que hay cuatro bytes
pendientes.

### Solución 8.5

Vacío tiene distancia de secuencia cero; lleno tiene distancia 64. Tras la
máscara las posiciones coinciden, pero la resta de contadores completos no.

### Solución 8.6

`counter & (size - 1)` equivale al módulo solo cuando el tamaño es potencia de
dos. Para otro tamaño, la máscara no genera todos los restos con la distribución
correcta.

### Solución 8.7

Desde cero, tras 64 producciones: `head = 64`, `tail = 0`, ocupación 64,
posición física de ambos 0. El estado es lleno, no vacío, porque la distancia
de secuencia es 64.

### Solución 8.8

Nunca debe publicar un nuevo `head` cuando la ocupación ya es igual al tamaño.
Así la distancia válida queda entre 0 y 64 y no se confunde con vueltas
adicionales del contador.

---

## 9. Concurrencia, `volatile` y publicación

### Solución 9.1

La ISR es la única escritora de `rx_head`; la aplicación es la única escritora
de `rx_tail`. Ambos contextos pueden leer el índice del otro.

### Solución 9.2

No hay dos operaciones concurrentes intentando actualizar el mismo índice. Se
evita una operación read-modify-write compartida y cada lado puede publicar su
progreso con una escritura atómica.

### Solución 9.3

Evita que el compilador suponga que los índices o slots no cambian fuera del
flujo actual, que elimine accesos observables o conserve valores obsoletos en
registros de forma incompatible con la ISR.

### Solución 9.4

No aporta atomicidad multibyte, exclusión mutua, transacciones entre campos,
orden lógico correcto ni ausencia general de data races. Cualquier cuatro de
esas propiedades son válidas.

### Solución 9.5

La CPU maneja ocho bits como su anchura natural y puede transferir un
`uint8_t` de una vez. Un `uint32_t` exige varias instrucciones; una ISR podría
interrumpir entre ellas y producir una lectura mezclada.

### Solución 9.6

`rx_head` indica qué bytes están disponibles. Si avanzase primero, el
consumidor podría observar el nuevo head y leer un slot aún antiguo o a medio
publicar.

### Solución 9.7

Avanzar `tail` libera la posición al productor. Si lo hiciese antes de copiar,
la ISR podría reutilizar el slot y reemplazar el byte que aún se estaba
consumiendo.

### Solución 9.8

Si la ISR llega tras leer `tail`, escribe el slot y publica un `head` nuevo.
La lectura posterior de `head` puede incluir ese byte y consumirlo de forma
segura, pues ya se almacenó. Si llega después de ambos snapshots, queda para la
siguiente llamada. No se pierde en ninguno de los dos órdenes.

---

## 10. Lectura, overflow y errores

### Solución 10.1

Devuelve `false` si el puntero es nulo o si los snapshots de head y tail son
iguales, es decir, si no había byte disponible para esa llamada.

### Solución 10.2

Solo desreferencia `received_byte` después de superar todas las comprobaciones
y encontrar un slot válido. Las ramas de fallo retornan antes de escribirlo.

### Solución 10.3

Solo compara índices. No copia un slot ni avanza `rx_tail`, por lo que una
lectura posterior sigue encontrando el mismo primer byte.

### Solución 10.4

Entre consulta y lectura puede intervenir otro consumidor en una arquitectura
distinta. Este proyecto tiene un consumidor único, pero el contrato sigue
devolviendo `bool` y el llamador debe respetarlo en vez de inferir una promesa
universal de dos operaciones separadas.

### Solución 10.5

Se lee `UDR0` para atender al hardware, se comprueba ocupación 64 y se retorna
sin escribir slot ni avanzar `rx_head`. Los 64 bytes anteriores permanecen.

### Solución 10.6

*Drop newest* conserva lo antiguo y no toca el índice del consumidor.
*Drop oldest* conserva lo nuevo, pero tendría que avanzar `tail` desde la ISR o
coordinar esa modificación, rompiendo la propiedad de escritor único actual.

### Solución 10.7

`FE0` para error de trama, `DOR0` para data overrun y `UPE0` para error de
paridad.

### Solución 10.8

Puede añadirse un `static volatile uint8_t` o `uint16_t` contador saturado de
overflows, incrementado por la ISR y leído mediante una función HAL. Si es
multibyte necesitaría lectura atómica; también habría que definir reset,
saturación y quién es su escritor.

---

## 11. Política durante operaciones ocupadas

### Solución 11.1

El botón se muestrea desde el superloop y una pulsación durante la tara no se
procesa. La ISR serie sí guarda un comando durante el bloqueo, que antes se
ejecutaba al terminar. Dos entradas equivalentes tenían semánticas distintas.

### Solución 11.2

La tara bloquea código normal, no deshabilita necesariamente las interrupciones
globales durante todo el proceso. USART0 puede interrumpir y llenar el buffer
mientras `app_update()` no retorna.

### Solución 11.3

Después de tara normal; después de tara de cero de calibración; después de la
toma bloqueante de muestras; y durante patrones temporales de éxito o error.

### Solución 11.4

Los caracteres problemáticos llegan durante la operación. Vaciar al principio
solo elimina entrada anterior y deja que la ISR vuelva a llenar la cola antes
del final. Debe descartarse al cerrar el intervalo ocupado o mientras este se
mantiene.

### Solución 11.5

El primer `c` inicia la tara de cero. Un segundo `c` recibido durante el bloqueo
queda en RX. Tras cambiar a `CALIBRATION_WAITING_FOR_MASS`, ese mismo carácter
podría interpretarse como confirmación de masa antes de colocarla.

### Solución 11.6

No. El descarte elimina lo que ya estaba pendiente en los puntos definidos. Un
carácter enviado después llega a un buffer vacío y se procesa en una iteración
normal.

### Solución 11.7

El primer `t` se consume e inicia tara. El segundo entra en el ring buffer
durante el bloqueo y se elimina con el descarte final. El `s` enviado después
se publica posteriormente y se procesa normalmente; no inicia una segunda
tara.

### Solución 11.8

Podría conservarse cada comando con timestamp y estado de origen, procesándolo
al terminar. Eso haría que acciones solicitadas mientras el equipo estaba
ocupado se ejecutasen después, justo el comportamiento que `v0.14` decide
eliminar. Requeriría además capacidad, overflow y semántica de eventos.

---

## 12. Build, tests y validación

### Solución 12.1

El Nano excluye `hal_serial_arduino.cpp`; `hal_serial_avr.c` queda activo por el
filtro general de inclusión.

### Solución 12.2

Ambos definen las mismas cuatro funciones con linkage C. El linker encontraría
definiciones múltiples. HardwareSerial también podría aportar el mismo vector
USART RX que el backend directo.

### Solución 12.3

Botón 10, HX711 18, nivel 14, operaciones 14, scale 32, almacenamiento 40 y
consola 43: total 171.

### Solución 12.4

Ese ejecutable incluye `console.c` y `fake_hal_serial.c`. El filtro Native no
compila `hal_serial_avr.c`, ni tiene los registros y vectores físicos del Nano.

### Solución 12.5

Detecta errores de preprocesador, tipos, nombres de registros, macro ISR y
sintaxis del backend antes de activarlo. No demuestra la temporización o el
comportamiento eléctrico.

### Solución 12.6

Link-time optimization ve varias unidades y puede insertar el cuerpo de una
función pequeña directamente en sus llamadores, eliminando el símbolo externo
ya innecesario. El código se conserva transformado, no como función separada.

### Solución 12.7

El filtro excluye el backend Arduino; la inspección de objetos/ELF encuentra un
solo vector RX y no encuentra la implementación HardwareSerial ni el objeto
global `Serial`; además, la consola física funciona con el backend directo.

### Solución 12.8

Native detecta regresiones lógicas portátiles; sintaxis simulada detecta errores
de compilación básicos; build AVR detecta toolchain, enlace y LTO reales;
símbolos detectan backend o vector duplicado; hardware detecta baud, pines,
bootloader, temporización y comportamiento integrado.

---

## 13. Memoria, límites y siguiente hito

### Solución 13.1

`v0.13`: 312 bytes de SRAM y 12.564 de Flash. `v0.14`: 203 bytes de SRAM y
11.762 de Flash.

### Solución 13.2

Con el mismo `app.cpp` de `v0.14`, Arduino usa 312/12.600 y AVR 203/11.762.
La diferencia es `203 - 312 = -109` bytes de SRAM y
`11762 - 12600 = -838` bytes de Flash.

### Solución 13.3

El array propio reemplaza una implementación más general que aportaba buffers
RX y TX, objetos y código adicional. La métrica es el total enlazado, no el
tamaño aislado del archivo nuevo.

### Solución 13.4

El startup, el `main()` interno que llama a `setup()` y `loop()`, y las
funciones `delay()` que aún usa `app.cpp`. PlatformIO y el bootloader también
siguen en el flujo, aunque no son sinónimos de la API periférica Arduino.

### Solución 13.5

Una frase duplicada en la sección 18, otra en la sección 36 y un bloque de
código `text` sin cierre en la sección 37 de las notas USART.

### Solución 13.6

La regresión general y el ciclo de alimentación demuestran que el sistema
funciona, pero no aíslan ni observan específicamente las formas de onda,
consumo y secuencia del modo power-down/up del HX711. Una evidencia indirecta
no sustituye la prueba física dedicada que se había definido.

### Solución 13.7

Ejemplos: sin TX buffer, sin protocolo por líneas, sin flow control, sin
paridad, sin estadísticas RX, sin autodetección y sin eliminar Arduino. No
añadir TX por ISR evita estado y SRAM que la consola humana no necesita.

### Solución 13.8

La Lección 16 debe sustituir las llamadas directas a `delay()` por una espera
proporcionada por la capa propia correspondiente y conservar el comportamiento
bloqueante observado. No debe convertir todos los flujos en nuevas máquinas de
estados ni rediseñar todavía toda la temporización de la aplicación.

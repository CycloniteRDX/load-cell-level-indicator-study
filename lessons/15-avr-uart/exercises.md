# Ejercicios — Lección 15

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. En los cálculos, conserva las
unidades y distingue baud nominal, baud real y error. En los problemas de
concurrencia, indica qué contexto lee o escribe cada dato y en qué orden se
publica.

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varias piezas.
- **Avanzado**: justificar, predecir o diagnosticar.
- **Práctica**: calcular, diseñar o modificar una copia temporal.

---

## 1. Historia, alcance y arquitectura

### Ejercicio 1.1 — Básico

Indica el tag inicial, el primer commit, el commit de estrategia y el tag final.

### Ejercicio 1.2 — Básico

Enumera los nueve commits de la etapa en orden y resume su función.

### Ejercicio 1.3 — Intermedio

¿Por qué `68b8da7` pertenece al tramo aunque no implemente USART?

### Ejercicio 1.4 — Intermedio

Dibuja la ruta de salida antes y después de sustituir el backend.

### Ejercicio 1.5 — Avanzado

¿Qué trabajo previo de `v0.13` hace posible cambiar el backend sin reescribir
el formateo de números?

### Ejercicio 1.6 — Básico

¿Qué archivos públicos o portátiles permanecen sin cambios al seleccionar el
backend físico?

### Ejercicio 1.7 — Avanzado

Explica por qué modificar después `app.cpp` no contradice la afirmación de que
la HAL permitió sustituir el backend sin cambiar la aplicación.

### Ejercicio 1.8 — Práctica

Clasifica estas responsabilidades por capa: significado de `c`, CRLF, byte RX,
divisor de baud rate, float con seis decimales y política durante una tara.

---

## 2. USART0, pines y trama

### Ejercicio 2.1 — Básico

¿Qué diferencia conceptual existe entre UART y USART?

### Ejercicio 2.2 — Básico

Relaciona RXD0 y TXD0 con el puerto AVR y los pines lógicos del Nano.

### Ejercicio 2.3 — Intermedio

¿Por qué el monitor USB-serie continúa funcionando sin HardwareSerial?

### Ejercicio 2.4 — Intermedio

Explica por qué el bootloader y la aplicación pueden usar USART0 en momentos
distintos sin que este hito modifique el bootloader.

### Ejercicio 2.5 — Básico

Descompón una trama 8N1 en sus campos.

### Ejercicio 2.6 — Intermedio

Indica los valores de `UMSEL01:0`, `UPM01:0`, `USBS0` y `UCSZ02:0`.

### Ejercicio 2.7 — Avanzado

¿Por qué `UCSZ02` queda a cero aunque `UCSR0B` se escriba con varios bits a uno?

### Ejercicio 2.8 — Práctica

Calcula cuántos bits físicos transmite una trama por cada byte útil en 8N1 y
qué eficiencia de bits de datos resulta.

---

## 3. Registros y configuración

### Ejercicio 3.1 — Básico

Resume la función de `UCSR0A`, `UCSR0B`, `UCSR0C`, `UBRR0H/L` y `UDR0`.

### Ejercicio 3.2 — Intermedio

¿Por qué leer y escribir `UDR0` producen efectos distintos?

### Ejercicio 3.3 — Básico

¿Qué activa `_BV(U2X0)` en `UCSR0A`?

### Ejercicio 3.4 — Intermedio

¿Qué bits se escriben a uno en `UCSR0B` al final de la inicialización?

### Ejercicio 3.5 — Avanzado

¿Por qué conviene habilitar `RXCIE0` después de escribir el resto de la
configuración?

### Ejercicio 3.6 — Intermedio

¿Qué efecto tiene `UCSR0B = 0U`?

### Ejercicio 3.7 — Avanzado

Compara una asignación completa a `UCSR0A` con usar `UCSR0A |= _BV(U2X0)`.

### Ejercicio 3.8 — Práctica

Escribe las expresiones de registro que configuran doble velocidad, 8N1 y la
habilitación final de RX, TX e interrupción RX.

---

## 4. Baud rate y aritmética defensiva

### Ejercicio 4.1 — Básico

Escribe la fórmula del baud real en modo asíncrono de doble velocidad.

### Ejercicio 4.2 — Práctica

Calcula denominador, offset de redondeo, divisor y `UBRR0` para 115200 baudios.

### Ejercicio 4.3 — Práctica

Calcula el baud real producido por `UBRR0 = 16` a 16 MHz.

### Ejercicio 4.4 — Práctica

Calcula el error porcentual respecto a 115200 y determina su signo.

### Ejercicio 4.5 — Intermedio

¿Por qué se suma `denominator / 2` antes de la división entera?

### Ejercicio 4.6 — Avanzado

Enumera las seis causas de fallo de `serial_calculate_ubrr()`.

### Ejercicio 4.7 — Avanzado

Explica por qué deben comprobarse las multiplicaciones y sumas antes de
ejecutarlas, no después.

### Ejercicio 4.8 — Práctica

Estima el baud mínimo ideal que puede representar un UBRR de 12 bits en doble
velocidad a 16 MHz usando `UBRR0 = 4095`.

---

## 5. Inicialización y regiones críticas

### Ejercicio 5.1 — Básico

Ordena los pasos de `hal_serial_init()` desde la región crítica hasta su salida.

### Ejercicio 5.2 — Intermedio

¿Por qué se deshabilita USART0 antes de modificar sus registros?

### Ejercicio 5.3 — Avanzado

¿Qué podría observar una ISR si `RXCIE0` se activase antes de cargar `UBRR0` y
el formato?

### Ejercicio 5.4 — Intermedio

¿Por qué `hal_critical_exit()` restaura un estado previo en vez de ejecutar
siempre `sei()`?

### Ejercicio 5.5 — Básico

¿Qué hace `serial_reset_rx_buffer()`?

### Ejercicio 5.6 — Intermedio

¿Por qué reinicializar USART descarta la cola antigua?

### Ejercicio 5.7 — Avanzado

Describe el estado final si `hal_serial_init(0)` se llama con interrupciones
globales inicialmente deshabilitadas.

### Ejercicio 5.8 — Práctica

Diseña cuatro invariantes que deban cumplirse justo al salir de una
inicialización válida.

---

## 6. Transmisión por polling

### Ejercicio 6.1 — Básico

¿Qué significa el flag `UDRE0`?

### Ejercicio 6.2 — Intermedio

¿Por qué `hal_serial_write_byte()` espera `UDRE0` y no necesariamente `TXC0`?

### Ejercicio 6.3 — Básico

¿Qué efecto físico inicia `UDR0 = transmitted_byte`?

### Ejercicio 6.4 — Avanzado

¿Puede bloquearse la función? ¿Mantiene por ello deshabilitadas las
interrupciones globales?

### Ejercicio 6.5 — Intermedio

¿Por qué no se necesita un buffer TX para la consola actual?

### Ejercicio 6.6 — Avanzado

Explica un escenario futuro en el que sí interesaría esperar a transmisión
completa y no solo a registro vacío.

### Ejercicio 6.7 — Práctica

Estima el tiempo físico de una trama 8N1 a 117647 baudios.

### Ejercicio 6.8 — Práctica

Compara el estado adicional necesario para TX por polling y para TX mediante
ring buffer e interrupción `UDRE0`.

---

## 7. ISR y recepción

### Ejercicio 7.1 — Básico

¿Qué evento ejecuta `USART_RX_vect`?

### Ejercicio 7.2 — Intermedio

¿Por qué la primera operación útil de la ISR es leer `UDR0`?

### Ejercicio 7.3 — Básico

¿Qué trabajo mínimo realiza la ISR tras capturar el byte?

### Ejercicio 7.4 — Avanzado

¿Por qué la ISR no debe llamar a `console_print()` para informar de overflow?

### Ejercicio 7.5 — Intermedio

¿Qué aporta el macro `ISR()` frente a declarar una función C ordinaria?

### Ejercicio 7.6 — Avanzado

¿Qué pasaría si se escribiese mal el nombre `USART_RX_vect` y el compilador no
lo conectase al vector esperado?

### Ejercicio 7.7 — Práctica

Traza la ruta completa del carácter `t` desde el pin RX hasta el `switch` de
`app.cpp`.

### Ejercicio 7.8 — Práctica

Clasifica estas operaciones como apropiadas o inapropiadas dentro de la ISR:
leer `UDR0`, dividir floats, escribir un slot, esperar espacio y avanzar `head`.

---

## 8. Ring buffer y aritmética modular

### Ejercicio 8.1 — Básico

¿Cuántos bytes físicos contiene el buffer y qué tipos tienen sus índices?

### Ejercicio 8.2 — Intermedio

Diferencia contador de secuencia y posición física.

### Ejercicio 8.3 — Práctica

Calcula las posiciones físicas para los contadores 62, 63, 64, 65 y 130.

### Ejercicio 8.4 — Práctica

Calcula la ocupación para `head = 2` y `tail = 254` usando `uint8_t`.

### Ejercicio 8.5 — Avanzado

¿Por qué este diseño puede distinguir vacío y lleno aunque la posición física
de `head` y `tail` coincida?

### Ejercicio 8.6 — Intermedio

¿Por qué el tamaño debe ser potencia de dos para usar la máscara actual?

### Ejercicio 8.7 — Práctica

Construye el estado de `head`, `tail`, ocupación y posiciones tras producir 64
bytes desde cero sin consumir ninguno.

### Ejercicio 8.8 — Avanzado

¿Qué invariante debe mantener la ISR para que la resta modular represente una
ocupación válida?

---

## 9. Concurrencia, `volatile` y publicación

### Ejercicio 9.1 — Básico

¿Qué contexto escribe `rx_head` y cuál escribe `rx_tail`?

### Ejercicio 9.2 — Intermedio

¿Por qué esa propiedad de escritor único simplifica el diseño?

### Ejercicio 9.3 — Básico

¿Qué evita `volatile` en este caso?

### Ejercicio 9.4 — Avanzado

Enumera cuatro garantías que `volatile` no proporciona.

### Ejercicio 9.5 — Intermedio

¿Por qué un acceso a `uint8_t` es atómico en el ATmega328P y uno a `uint32_t`
no lo sería necesariamente?

### Ejercicio 9.6 — Avanzado

Explica por qué la ISR escribe el slot antes de incrementar `rx_head`.

### Ejercicio 9.7 — Avanzado

Explica por qué el consumidor copia el byte antes de incrementar `rx_tail`.

### Ejercicio 9.8 — Práctica

Analiza una interrupción que llega entre los snapshots de `tail` y `head` en
`hal_serial_read_byte()`. ¿Se pierde el nuevo byte?

---

## 10. Lectura, overflow y errores

### Ejercicio 10.1 — Básico

¿Cuándo devuelve `false` `hal_serial_read_byte()`?

### Ejercicio 10.2 — Intermedio

¿Cómo preserva la función la variable de salida en caso de fallo?

### Ejercicio 10.3 — Básico

¿Qué significa que `hal_serial_rx_available()` no consuma?

### Ejercicio 10.4 — Avanzado

¿Por qué una disponibilidad verdadera no convierte una lectura posterior en
una promesa general para cualquier arquitectura concurrente?

### Ejercicio 10.5 — Intermedio

Describe la política aplicada al byte 65 cuando hay 64 pendientes.

### Ejercicio 10.6 — Avanzado

Compara *drop newest* y *drop oldest* respecto a datos conservados y propiedad
de índices.

### Ejercicio 10.7 — Intermedio

¿Qué tres flags de error RX relevantes no expone el contrato actual?

### Ejercicio 10.8 — Práctica

Diseña una ampliación de diagnóstico que cuente overflows sin imprimir desde
la ISR. Indica qué nuevo estado compartido requeriría.

---

## 11. Política durante operaciones ocupadas

### Ejercicio 11.1 — Básico

Describe la incoherencia observada entre un botón y un comando serie durante
una tara bloqueante.

### Ejercicio 11.2 — Intermedio

¿Por qué la ISR sigue funcionando aunque `app_update()` no avance?

### Ejercicio 11.3 — Básico

Enumera los cuatro lugares donde se descarta entrada pendiente.

### Ejercicio 11.4 — Avanzado

¿Por qué no basta con descartar una vez al comenzar cada operación?

### Ejercicio 11.5 — Avanzado

Explica el fallo específico de dos confirmaciones `c` durante la tara de cero.

### Ejercicio 11.6 — Intermedio

¿Los comandos enviados después de terminar la operación también se descartan?

### Ejercicio 11.7 — Práctica

Traza el contenido del buffer para `t`, luego otro `t` durante la tara y un `s`
después de que la tara haya terminado.

### Ejercicio 11.8 — Práctica

Propón una política alternativa basada en cola de eventos y explica por qué
cambiaría el comportamiento visible del hito.

---

## 12. Build, tests y validación

### Ejercicio 12.1 — Básico

¿Qué backend excluye el entorno Nano final y cuál queda activo?

### Ejercicio 12.2 — Intermedio

¿Por qué enlazar simultáneamente ambos backends produciría un error?

### Ejercicio 12.3 — Básico

Indica las siete suites y el total de tests.

### Ejercicio 12.4 — Avanzado

¿Por qué los 43 tests de consola no prueban `USART_RX_vect`?

### Ejercicio 12.5 — Intermedio

¿Qué aporta una compilación aislada de `hal_serial_avr.c`?

### Ejercicio 12.6 — Avanzado

Explica por qué LTO puede ocultar nombres de funciones correctas en el ELF.

### Ejercicio 12.7 — Intermedio

¿Qué evidencia confirma que HardwareSerial no está en la ruta final?

### Ejercicio 12.8 — Práctica

Construye una matriz que relacione tests Native, sintaxis simulada, build AVR,
símbolos y prueba física con los defectos que puede detectar cada capa.

---

## 13. Memoria, límites y siguiente hito

### Ejercicio 13.1 — Básico

Indica SRAM y Flash de `v0.13` y `v0.14`.

### Ejercicio 13.2 — Práctica

Calcula la diferencia entre backends usando el mismo código de aplicación
`v0.14`.

### Ejercicio 13.3 — Avanzado

¿Por qué puede bajar la SRAM si el backend añade un array de 64 bytes?

### Ejercicio 13.4 — Intermedio

Enumera las responsabilidades que aún conserva Arduino Core.

### Ejercicio 13.5 — Básico

Indica tres defectos editoriales de las notas USART del tag.

### Ejercicio 13.6 — Avanzado

¿Por qué la deuda física de `power_down()`/`power_up()` sigue abierta aunque la
validación general del sistema pasase?

### Ejercicio 13.7 — Intermedio

Enumera cuatro no-objetivos de `v0.14` y justifica uno.

### Ejercicio 13.8 — Práctica

Describe con precisión qué debe cambiar y qué no debe rediseñarse en la
Lección 16, asociada a `v0.15-remove-arduino-delay`.

# Ejercicios — Lección 14

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. Cuando analices una salida, escribe
los bytes exactos y distingue RAM, Flash y el buffer simulado. Cuando
diagnostiques, separa consola, HAL, backend y hardware físico.

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varias piezas.
- **Avanzado**: justificar, predecir o diagnosticar.
- **Práctica**: calcular, diseñar o modificar una copia temporal.

---

## 1. Historia y alcance

### Ejercicio 1.1 — Básico

Indica el tag inicial, el primer commit y el tag final de esta etapa.

### Ejercicio 1.2 — Básico

Enumera los seis commits en orden y resume el papel de cada uno.

### Ejercicio 1.3 — Intermedio

¿Qué llamadas de Arduino deja de realizar directamente `app.cpp`?

### Ejercicio 1.4 — Intermedio

¿Qué comportamiento visible debía permanecer estable durante la migración?

### Ejercicio 1.5 — Avanzado

¿Por qué crear una abstracción de consola antes del backend USART directo
reduce el riesgo del proyecto?

### Ejercicio 1.6 — Básico

¿Cuántos tests nuevos se añaden y cuál es el total nativo final?

### Ejercicio 1.7 — Intermedio

¿Qué defecto documental relacionado con memoria permanece en el tag?

### Ejercicio 1.8 — Básico

Indica el hito siguiente y qué archivo productivo pretende sustituir.

---

## 2. Capas y responsabilidades

### Ejercicio 2.1 — Básico

Diferencia transporte serie, consola y procesador de comandos.

### Ejercicio 2.2 — Intermedio

Asigna a una capa la decisión de imprimir dos decimales para un peso.

### Ejercicio 2.3 — Intermedio

Asigna a una capa la configuración física del baud rate.

### Ejercicio 2.4 — Intermedio

Asigna a una capa el significado del carácter `x`.

### Ejercicio 2.5 — Avanzado

¿Qué acoplamiento aparecería si `hal_serial_write_byte()` aceptase un `float`?

### Ejercicio 2.6 — Avanzado

¿Por qué `console.c` no debe incluir `config.h` para fijar 115200 baudios?

### Ejercicio 2.7 — Práctica

Dibuja la ruta completa de salida de `Weight: 12.50 g` hasta USART0.

### Ejercicio 2.8 — Práctica

Clasifica estas responsabilidades: CRLF, comando `t`, registro UDR0, redondeo,
disponibilidad RX y mensaje de error de calibración.

---

## 3. Contrato de `hal_serial`

### Ejercicio 3.1 — Básico

Enumera las cuatro funciones de `hal_serial.h`.

### Ejercicio 3.2 — Intermedio

¿Por qué la HAL usa `uint8_t` para los bytes y la consola usa `char` para
caracteres?

### Ejercicio 3.3 — Intermedio

¿Qué significa que `hal_serial_rx_available()` sea no bloqueante?

### Ejercicio 3.4 — Avanzado

¿Por qué una disponibilidad verdadera no elimina la necesidad de comprobar el
resultado de lectura?

### Ejercicio 3.5 — Intermedio

Enumera las causas de fallo documentadas para `hal_serial_read_byte()`.

### Ejercicio 3.6 — Avanzado

Explica la garantía de preservación del parámetro de salida.

### Ejercicio 3.7 — Intermedio

¿Qué información de error no expone `hal_serial_write_byte()`?

### Ejercicio 3.8 — Práctica

Diseña cinco casos de contrato para un backend futuro sin mencionar registros
concretos.

---

## 4. Backend Arduino e interoperabilidad

### Ejercicio 4.1 — Básico

Relaciona cada función de la HAL con su llamada HardwareSerial.

### Ejercicio 4.2 — Intermedio

¿Por qué se convierte el baud rate a `unsigned long`?

### Ejercicio 4.3 — Intermedio

¿Por qué `Serial.read()` devuelve `int`?

### Ejercicio 4.4 — Avanzado

¿Por qué se comprueba `received_value < 0` si antes se consultó
disponibilidad?

### Ejercicio 4.5 — Práctica

Predice los bytes de `Serial.write(65)` y `Serial.print(65)`.

### Ejercicio 4.6 — Intermedio

¿Qué expresa `(void)Serial.write(...)`?

### Ejercicio 4.7 — Avanzado

Explica el problema de enlazado que evita `extern "C"`.

### Ejercicio 4.8 — Práctica

Indica qué construcciones públicas impedirían compilar `hal_serial.h` como C.

---

## 5. Entrada y descarte

### Ejercicio 5.1 — Básico

Describe los cuatro pasos de `console_read_char()`.

### Ejercicio 5.2 — Intermedio

¿Por qué usa una variable temporal `uint8_t`?

### Ejercicio 5.3 — Avanzado

¿Qué ocurriría si escribiese el `char` de salida antes de conocer el resultado
de la HAL?

### Ejercicio 5.4 — Intermedio

Explica el bucle de `console_discard_input()`.

### Ejercicio 5.5 — Avanzado

¿Por qué el bucle contiene un `break` tras un fallo de lectura?

### Ejercicio 5.6 — Práctica

Predice qué comando procesa la aplicación si RX contiene `t\r\n` al entrar.

### Ejercicio 5.7 — Práctica

Predice qué ocurre si RX contiene `cs` completo al entrar.

### Ejercicio 5.8 — Avanzado

Compara el protocolo actual con un parser de líneas y una cola de comandos.

---

## 6. Texto RAM y finales de línea

### Ejercicio 6.1 — Básico

¿Qué es una cadena C terminada en nulo?

### Ejercicio 6.2 — Intermedio

Diferencia un puntero `NULL` de una cadena vacía.

### Ejercicio 6.3 — Intermedio

¿Qué garantiza `const char *` y qué no garantiza sobre la memoria física?

### Ejercicio 6.4 — Básico

Escribe los bytes exactos de CRLF.

### Ejercicio 6.5 — Práctica

Predice la salida de `console_println(NULL)`.

### Ejercicio 6.6 — Práctica

Predice la salida concatenada de imprimir `A`, nueva línea y `B`.

### Ejercicio 6.7 — Avanzado

¿Por qué `console_write_character()` tiene `static`?

### Ejercicio 6.8 — Práctica

Anota el recorrido de un carácter desde `console_print()` hasta el fake TX.

---

## 7. Literales en Flash y macros

### Ejercicio 7.1 — Básico

Explica la separación Harvard relevante para este código.

### Ejercicio 7.2 — Intermedio

¿Qué problema de SRAM evitaba antes `F()`?

### Ejercicio 7.3 — Básico

Indica el papel de `PSTR`, `PGM_P` y `pgm_read_byte()`.

### Ejercicio 7.4 — Avanzado

¿Por qué no debe sustituirse `pgm_read_byte(text)` por `*text` en AVR?

### Ejercicio 7.5 — Intermedio

¿Cómo cambia `console_progmem_string_t` en un build Native?

### Ejercicio 7.6 — Práctica

Expande conceptualmente `CONSOLE_PRINTLN("Saved")` en AVR y en Native.

### Ejercicio 7.7 — Avanzado

¿Qué parte de la ruta Flash no verifican los tests nativos?

### Ejercicio 7.8 — Práctica

Decide entre `CONSOLE_PRINTLN` y `console_println` para un literal y para un
nombre de nivel obtenido en ejecución.

---

## 8. Formato de enteros

### Ejercicio 8.1 — Básico

¿Por qué un `uint32_t` necesita como máximo diez dígitos decimales?

### Ejercicio 8.2 — Intermedio

Traza cocientes y restos para el valor 507.

### Ejercicio 8.3 — Intermedio

¿Por qué los dígitos deben emitirse en orden inverso al de extracción?

### Ejercicio 8.4 — Avanzado

¿Por qué `digits[10]` no reserva una posición para `\0`?

### Ejercicio 8.5 — Intermedio

¿Por qué se usa `do ... while`?

### Ejercicio 8.6 — Práctica

Traza el caso `UINT32_MAX` y justifica que no desborda el array.

### Ejercicio 8.7 — Avanzado

Explica por qué `-INT32_MIN` no es una operación válida en `int32_t`.

### Ejercicio 8.8 — Práctica

Evalúa paso a paso la fórmula usada para la magnitud de `INT32_MIN`.

---

## 9. Formato de `float`

### Ejercicio 9.1 — Básico

Enumera los cuatro resultados especiales `nan`, `inf`, `-inf` y `ovf`.

### Ejercicio 9.2 — Intermedio

¿Por qué se comprueba NaN antes que el rango ordinario?

### Ejercicio 9.3 — Avanzado

Explica el significado del límite `4294967040.0F`.

### Ejercicio 9.4 — Intermedio

¿Qué precisión se usa si el llamador solicita nueve decimales?

### Ejercicio 9.5 — Práctica

Calcula el incremento de redondeo para 0, 2, 3 y 6 decimales.

### Ejercicio 9.6 — Práctica

Traza `1.9996F` con tres decimales.

### Ejercicio 9.7 — Intermedio

¿Por qué se imprimen ceros finales?

### Ejercicio 9.8 — Avanzado

Explica por qué un algoritmo correcto puede sorprender con ciertos decimales
representados en binario.

---

## 10. Casos límite del `float`

### Ejercicio 10.1 — Intermedio

¿Por qué `-0.0F` no imprime el signo menos?

### Ejercicio 10.2 — Práctica

Predice la salida de `console_print_float(-10.0F, 2U)`.

### Ejercicio 10.3 — Práctica

Predice la salida de `console_print_float(1.6F, 0U)`.

### Ejercicio 10.4 — Práctica

Predice la salida de `console_print_float(45.589332F, 6U)`.

### Ejercicio 10.5 — Avanzado

¿Para qué sirve el guard `digit > 9U`?

### Ejercicio 10.6 — Intermedio

Enumera cuatro prestaciones de `printf()` que este módulo no implementa.

### Ejercicio 10.7 — Avanzado

¿Por qué limitar el contrato puede ser ventajoso en un ATmega328P?

### Ejercicio 10.8 — Práctica

Diseña seis tests adicionales sin duplicar exactamente los 43 existentes.

---

## 11. Fake, enlazado y aislamiento

### Ejercicio 11.1 — Básico

¿Qué unidades forman el ejecutable `native_console`?

### Ejercicio 11.2 — Intermedio

¿Por qué no se enlaza `hal_serial_arduino.cpp`?

### Ejercicio 11.3 — Intermedio

Diferencia las funciones de los buffers RX y TX del fake.

### Ejercicio 11.4 — Avanzado

¿Por qué TX tiene capacidad 1025 si solo admite 1024 bytes transmitidos?

### Ejercicio 11.5 — Intermedio

Clasifica contadores, `fail_next_read` y buffers como spy, stub o fake.

### Ejercicio 11.6 — Avanzado

¿Qué contaminación entre tests aparecería sin `fake_hal_serial_reset()`?

### Ejercicio 11.7 — Práctica

Describe Arrange, Act y Assert de un test de fallo de lectura.

### Ejercicio 11.8 — Práctica

Diseña un test que detecte una implementación errónea de LF sin CR.

---

## 12. Cobertura y validación

### Ejercicio 12.1 — Básico

Reparte los 43 tests entre sus grupos funcionales principales.

### Ejercicio 12.2 — Práctica

Suma las siete suites y comprueba el total 171.

### Ejercicio 12.3 — Intermedio

¿Qué demuestra que pasen las seis suites anteriores sin cambios?

### Ejercicio 12.4 — Avanzado

¿Por qué los 43 tests no demuestran que el baud rate físico sea correcto?

### Ejercicio 12.5 — Avanzado

¿Qué añade el build AVR respecto al test Native?

### Ejercicio 12.6 — Avanzado

¿Qué añade la validación física respecto al build AVR?

### Ejercicio 12.7 — Intermedio

Enumera ocho comportamientos confirmados físicamente.

### Ejercicio 12.8 — Práctica

Construye una matriz de riesgo con tres filas: lógica, integración AVR y
hardware.

---

## 13. Aplicación, memoria y siguiente paso

### Ejercicio 13.1 — Básico

Enumera las sustituciones principales realizadas en `app.cpp`.

### Ejercicio 13.2 — Intermedio

¿Por qué `process_console_commands()` sigue perteneciendo a `app.cpp`?

### Ejercicio 13.3 — Práctica

Calcula la diferencia de SRAM y Flash entre `v0.12` y `v0.13`.

### Ejercicio 13.4 — Avanzado

¿Por qué no puede atribuirse cada byte ahorrado a una única función sin un mapa
del enlazador?

### Ejercicio 13.5 — Intermedio

Enumera las dependencias activas de Arduino que quedan en `v0.13`.

### Ejercicio 13.6 — Avanzado

¿Qué ausencia de cambios esperamos observar al introducir
`hal_serial_avr.c`?

### Ejercicio 13.7 — Práctica

Diagnostica: Native imprime bien, pero el Nano muestra caracteres corruptos.

### Ejercicio 13.8 — Práctica

Propón un experimento temporal para demostrar que dos comandos recibidos en el
mismo lote no se encolan en esta versión.

# Soluciones — Lección 12

Utiliza estas respuestas después de intentar cada ejercicio. En los de diseño
pueden existir variantes correctas si conservan las fronteras y garantías.

---

## 1. Historia y alcance

### Solución 1.1

El inicio es `v0.10-native-scale-tests`, la primera modificación es `269c4d7`
y el cierre es `v0.11-calibration-storage-hal`.

### Solución 1.2

`269c4d7` diseña; `4b5a000` añade HAL/backend Arduino; `cc493d5` añade codec;
`5a1737b` prueba el codec; `6abe939` migra la política; `c339126` añade fake y
tests de operaciones; `e796dfc` registra validación; `6d2e3d3` registra memoria.

### Solución 1.3

Permanecen `calibration_storage_load()`, `save()` y `clear()`. La aplicación no
debe migrar porque el significado observable de la persistencia no cambia.

### Solución 1.4

Validación del factor, estructura, magic, versión, CRC, capacidad, lectura,
escritura, verificación e invalidación estaban en el mismo archivo.

### Solución 1.5

El comportamiento público permanece. Los archivos nuevos separan
responsabilidades y los tests aportan evidencia sobre ese mismo comportamiento.

### Solución 1.6

Se añaden 40 y el total acumulado es 128.

### Solución 1.7

Confirma que bytes escritos antes mediante el `struct` AVR son leídos por el
codec explícito, además de comprobar EEPROM, toolchain e integración reales.

### Solución 1.8

La siguiente etapa empieza en `aab2260` y termina en
`v0.12-direct-avr-eeprom`.

---

## 2. Arquitectura y responsabilidades

### Solución 2.1

`calibration_record.cpp` posee el formato; `calibration_storage.cpp`, la
política; `hal_storage_arduino.cpp`, el acceso físico de producción.

### Solución 2.2

Conoce magic, versión, offsets, float, dominio y CRC. Ignora EEPROM, dirección
del registro, Arduino y decisiones de carga/guardado/borrado.

### Solución 2.3

Decide dirección, capacidad necesaria, orden de E/S, verificación posterior y
cuántos bytes invalidar al borrar.

### Solución 2.4

Porque convertiría una abstracción de almacenamiento en una API específica de
calibración. Un backend debería transferir bytes sin interpretar su significado.

### Solución 2.5

Producción enlaza política, codec, HAL y backend Arduino. El test enlaza la
misma política y codec, pero satisface la HAL con `fake_hal_storage.cpp`.

### Solución 2.6

La capa superior depende de la interfaz, no de Arduino. `hal_storage_avr.c`
podrá definir los mismos símbolos sin cambiar consumidores.

### Solución 2.7

`calibration_storage.cpp` deja de incluir `EEPROM.h`. La dependencia permanece
confinada en `hal_storage_arduino.cpp`.

### Solución 2.8

Por ejemplo, un registro de configuración de umbrales podría definir su codec y
usar `hal_storage_read/write()` sin ampliar la HAL.

---

## 3. Contrato de la HAL

### Solución 3.1

`hal_storage_capacity()`, `hal_storage_read(address, destination, length)` y
`hal_storage_write(address, source, length)`.

### Solución 3.2

Los bytes y la longitud son independientes de padding, alineamiento, ABI y tipo
concreto. Un `struct *` filtraría el formato hacia el backend.

### Solución 3.3

`size_t` es el tipo estándar para tamaños de objetos y puede representar todo
el rango direccionable de la plataforma.

### Solución 3.4

Solicita linkage C al compilar en C++, evitando name mangling. Así una unidad C
puede definir exactamente los símbolos que espera una unidad C++.

### Solución 3.5

Solo si `length == 0`, porque no se leerá ni escribirá ningún byte.

### Solución 3.6

La escritura consume bytes del origen pero no debe modificarlos. `const`
expresa esa garantía y permite pasar buffers de solo lectura.

### Solución 3.7

Capacidad usa `EEPROM.length()`, lectura repite `EEPROM.read()` y escritura
repite `EEPROM.update()`.

### Solución 3.8

Comprobar `destination == null && length > 0`; comprobar `address <= capacity`;
comprobar `length <= capacity - address`; copiar exactamente `length` bytes.

---

## 4. Rangos, overflow y EEPROM

### Solución 4.1

La suma sin signo puede desbordar y envolver a un número pequeño. Entonces un
rango enorme podría cumplir falsamente la comparación con la capacidad.

### Solución 4.2

Primero `address <= capacity`; después el espacio restante es
`capacity - address` y debe cumplirse `length <= restante`.

### Solución 4.3

Es válido: representa un rango vacío justo después del último byte.

### Solución 4.4

Es inválido porque no queda ningún byte desde la dirección 64.

### Solución 4.5

Si `address > capacity`, `capacity - address` sufriría underflow sin signo y
produciría un valor grande engañoso.

### Solución 4.6

Evita programar físicamente una celda cuyo contenido ya coincide, reduciendo
ciclos innecesarios.

### Solución 4.7

No cambia las direcciones usadas ni reparte escrituras entre celdas; solo omite
una escritura cuando el byte no cambia.

### Solución 4.8

Casos mínimos: `(0,0)`, `(0,capacity)`, `(capacity,0)`, `(capacity,1)`, dirección
mayor que capacidad, último byte válido y longitud que excede por uno.

---

## 5. Formato explícito de 12 bytes

### Solución 5.1

0–3 magic, 4–5 versión, 6–9 bits del factor y 10–11 CRC.

### Solución 5.2

Padding, alineamiento, endianness, tamaño/formato de `float` y ABI pueden variar
entre compiladores u objetivos.

### Solución 5.3

`4C 41 43 4C`.

### Solución 5.4

`01 00`.

### Solución 5.5

Aplicar máscaras `0xFF` y desplazar 0, 8, 16 y 24 bits; convertir cada resultado
a `uint8_t` y escribirlo en orden.

### Solución 5.6

Convertir cada byte a `uint32_t`, desplazarlo a su posición y combinar los
cuatro resultados con OR.

### Solución 5.7

Para que el desplazamiento se realice en un tipo capaz de contener todos los
bits y no pierda información por promoción o anchura insuficiente.

### Solución 5.8

`4C 41 43 4C` magic; `01 00` versión; `00 00 36 42` factor; `90 F3` checksum.

---

## 6. Float, aliasing y CRC

### Solución 6.1

Tamaño de 32 bits, radix 2, 24 bits de significando y exponente máximo 128:
propiedades de IEEE-754 binary32.

### Solución 6.2

`static_assert` verifica una expresión C++ como los tamaños. El preprocesador
evalúa macros de `<float.h>` antes de compilar y `#error` detiene el proceso.

### Solución 6.3

Desreferenciar el puntero convertido trata un objeto `float` como otro tipo y
puede violar strict aliasing, permitiendo optimizaciones con resultado indefinido.

### Solución 6.4

Copia la representación de bytes del objeto. El valor matemático se conserva
porque esos bits se reinterpretan después bajo el formato exigido.

### Solución 6.5

Polinomio `0x1021`, inicio `0xFFFF` y bytes 0 a 9.

### Solución 6.6

El checksum se calcula a partir de los datos que protege. Incluir el campo que
se está calculando crearía otra definición circular y rompería compatibilidad.

### Solución 6.7

Detecta muchas corrupciones accidentales. No cifra, no autentica y no impide
que alguien modifique datos y recalcule el CRC.

### Solución 6.8

Tras mezclar el byte, si `crc & 0x8000` es distinto de cero se calcula
`(crc << 1) ^ 0x1021`, truncado a 16 bits.

---

## 7. Validación y codec transaccional

### Solución 7.1

Son válidos los finitos con `abs(factor) >= 0.000001`. Son inválidos ambos
ceros, NaN, infinitos y magnitudes menores.

### Solución 7.2

La condición rechaza `fabsf(factor) < límite`, no `<= límite`.

### Solución 7.3

El signo de las cuentas depende del cableado y orientación mecánica. Un factor
negativo puede convertir correctamente esas cuentas a masa positiva.

### Solución 7.4

Entrada, salida, tamaño, magic, versión, CRC y factor reconstruido.

### Solución 7.5

Decodifica en una variable local y solo asigna `*calibration_factor` después de
que todas las comprobaciones tengan éxito.

### Solución 7.6

Destino nulo, buffer menor de 12 o factor inválido, porque se comprueban antes
de escribir el primer byte.

### Solución 7.7

El CRC solo prueba coherencia de bytes. Es posible recalcularlo sobre los bits
de NaN, infinito o un factor demasiado pequeño.

### Solución 7.8

Partir de un registro válido, sustituir los cuatro bytes del factor por un NaN
binary32 y recalcular los bytes 10–11. `decode()` debe rechazarlo por dominio.

---

## 8. Carga, guardado y borrado

### Solución 8.1

Validar salida, comprobar capacidad, leer 12 bytes, decodificar y publicar el
factor temporal.

### Solución 8.2

Una llamada de lectura, dirección cero y longitud 12; ninguna escritura.

### Solución 8.3

Capacidad, encode, escritura de 12 bytes, lectura de 12, decode de verificación
y comparación del factor.

### Solución 8.4

Escritura perdida, corrupción, CRC inválido, formato inválido o registro válido
que contiene otro factor.

### Solución 8.5

El proceso debe conservar exactamente los bits del mismo `float`; no compara
resultados de cálculos aproximados. Los casos especiales ya fueron rechazados.

### Solución 8.6

Escribe ceros en 0–3. Conserva 4–11 y después verifica los cuatro ceros.

### Solución 8.7

La EEPROM y el factor activo en SRAM son estados diferentes. `clear()` invalida
solo el estado persistente; el arranque posterior decidirá el factor activo.

### Solución 8.8

Se realiza una escritura y cero lecturas de verificación. La función retorna
`false` inmediatamente.

---

## 9. Fake y sustitución por enlazado

### Solución 9.1

`test_main.cpp`, `calibration_record.cpp`, `calibration_storage.cpp` y
`fake_hal_storage.cpp`, además de Unity.

### Solución 9.2

Fake y backend Arduino definirían los mismos símbolos HAL y causarían
definiciones múltiples; además arrastraría una dependencia que el host no usa.

### Solución 9.3

En producción los símbolos proceden de `hal_storage_arduino.cpp`; en el test,
de `fake_hal_storage.cpp`. El consumidor compila igual en ambos casos.

### Solución 9.4

Bytes a `0xFF`, capacidad 64, contadores, fallos, pérdida de escrituras,
registros de llamadas, flag inválido y override.

### Solución 9.5

Como stub entrega capacidad/datos/errores preparados. Como spy conserva cómo y
cuántas veces fue llamado.

### Solución 9.6

El fallo devuelve `false` inmediatamente. El descarte devuelve `true` pero deja
los bytes antiguos, obligando a que la verificación detecte el problema.

### Solución 9.7

Permite devolver corrupción o un registro alternativo solo en la lectura de
interés sin modificar el array subyacente.

### Solución 9.8

Arrange: reset, activar descarte y precargar memoria conocida. Act: `save()`.
Assert: `false`, una escritura, una lectura y contenido subyacente sin cambios.

---

## 10. Cobertura de pruebas

### Solución 10.1

20 para dominio/codec y 20 para carga/guardado/borrado.

### Solución 10.2

Encoder y decoder podrían cometer el mismo error de orden o layout y aun así
reconstruir entre sí el valor original.

### Solución 10.3

Fija magic, versión, bits del factor, endianness y CRC exactos del formato
histórico.

### Solución 10.4

Ejemplos: cero E/S con factor inválido, cero lectura tras fallo de write, salida
centinela intacta y bytes posteriores intactos tras clear.

### Solución 10.5

Un valor previo reconocible demuestra que una ruta fallida no escribió
parcialmente el parámetro de salida.

### Solución 10.6

Precargar los 12 bytes, ejecutar `clear()`, copiar el array y comparar 0–3 con
cero y 4–11 byte a byte con su estado anterior.

### Solución 10.7

Botón 10, HX711 18, nivel 14, operación 14, scale 32 y persistencia 40.

### Solución 10.8

Ejemplo: verificar explícitamente que una capacidad mayor que 12 no cambia las
direcciones ni las longitudes. Conserva el mismo contrato y alcance.

---

## 11. Memoria y validación física

### Solución 11.1

748 bytes de SRAM y 12606 bytes de flash.

### Solución 11.2

SRAM: aproximadamente 36,5 %, quedan 1300 bytes. Flash: aproximadamente 41,0 %,
quedan 18114 bytes.

### Solución 11.3

El fake solo se compila y enlaza en el ejecutable nativo. El filtro del entorno
Nano no incorpora esos objetos.

### Solución 11.4

Normalmente en la pila de SRAM como objeto automático de la función.

### Solución 11.5

El informe mide datos estáticos, pero la pila crece con llamadas, temporales e
interrupciones. Hay que reservar margen y estudiar el peor caso.

### Solución 11.6

Ejemplos: arranque, carga antigua, calibración nueva, persistencia tras reinicio,
borrado, factor predeterminado, HX711, tara, botones, LED y Serial.

### Solución 11.7

Que el nuevo layout explícito coincide con los bytes históricos producidos por
el `struct` y el toolchain AVR anterior.

### Solución 11.8

Los tests prueban lógica y fallos de forma reproducible; el build prueba
compilación/enlazado AVR; el hardware prueba EEPROM, integración y comportamiento
físicos. Ninguno sustituye completamente a los otros.

---

## 12. Límites y diagnóstico

### Solución 12.1

Por ejemplo: sin backend AVR directo, wear levelling, slots redundantes,
recuperación ante corte, perfiles, cifrado o versión nueva.

### Solución 12.2

Puede quedar una mezcla parcial de bytes antiguos y nuevos. Normalmente el CRC
la rechazará, pero el registro anterior puede haberse perdido.

### Solución 12.3

Detectar inconsistencia después del reinicio no revierte una programación
parcial ni conserva por sí solo una copia anterior válida.

### Solución 12.4

Capacidad, dirección/longitud HAL, bytes magic, versión, CRC, factor, publicación
de salida y aplicación del factor.

### Solución 12.5

Dominio, capacidad, encode, write, read-back, decode, comparación y prueba tras
reiniciar.

### Solución 12.6

La política ya no usa Arduino, pero el backend activo de producción todavía
envuelve `EEPROM.h`. La eliminación física llega en `v0.12`.

### Solución 12.7

Invalidaría igualmente el registro, pero realizaría hasta ocho actualizaciones
adicionales sin aportar una garantía necesaria.

### Solución 12.8

Dos slots con secuencia, CRC y publicación final de un marcador; al arrancar se
elige el registro válido con secuencia más reciente. Requeriría diseño y tests
adicionales fuera de `v0.11`.

---

## 13. Síntesis y transferencia

### Solución 13.1

La persistencia monolítica se divide en formato binario explícito, política de
operaciones y backend de bytes sustituible.

### Solución 13.2

El código superior solo necesita capacidad/read/write. Podemos cambiar Arduino
por fake o AVR sin modificar el codec ni la política, señal de frontera estable.

### Solución 13.3

No deberían cambiar `calibration_record.cpp`, `calibration_storage.cpp`, sus
interfaces ni `app.cpp`; solo selección de build y backend.

### Solución 13.4

El driver HX711 separó protocolo de GPIO/tiempo; aquí se separan formato y
política de EEPROM. En ambos casos una interfaz permite fake y backend real.

### Solución 13.5

El formato estable fija bytes legibles a través de versiones. El backend es una
implementación reemplazable que transporta esos bytes.

### Solución 13.6

Ejemplo para umbrales: codec posee layout/versión/CRC; política decide
cargar/guardar; HAL transfiere bytes; backend accede a EEPROM; fake simula E/S.

### Solución 13.7

Se rechaza como regla absoluta. Una capa se justifica si crea una frontera
coherente, reduce acoplamiento o mejora pruebas; capas arbitrarias añaden coste.

### Solución 13.8

Historial correcto, explicación completa, 51 fuentes equivalentes, 104 pares,
128 tests, sintaxis, Markdown/enlaces, LF, ZIP íntegro y roadmap actualizado.

# Soluciones — Lección 13

Utiliza estas respuestas después de intentar cada ejercicio. En los de diseño
pueden existir variantes correctas si conservan el contrato, el orden de
registros y los límites de la evidencia.

---

## 1. Historia y alcance

### Solución 1.1

La etapa parte de `v0.11-calibration-storage-hal`, empieza a modificarse en
`aab2260` y termina en `v0.12-direct-avr-eeprom`.

### Solución 1.2

`aab2260` diseña; `9f033ec` aísla el backend; `a0c46ca` implementa capacidad y
lectura; `c8d432f` implementa escritura/update; `007412f` selecciona el backend
AVR; `e4ce7eb` documenta validación.

### Solución 1.3

Cambia el backend físico activo de `hal_storage`: deja de llamar a la librería
EEPROM de Arduino y pasa a controlar registros del ATmega328P.

### Solución 1.4

Permanecen dirección cero, tamaño de 12 bytes, magic, versión, little-endian,
bits binary32, CRC-16/CCITT, dominio del factor y API `load/save/clear`.

### Solución 1.5

La HAL de `v0.11` ya escondía el mecanismo. Poder sustituirlo sin tocar al
consumidor demuestra que la interfaz contiene justo la información necesaria.

### Solución 1.6

El asunto dice `build: select AVR EEPROM backen`: falta la `d` final de
`backend`.

### Solución 1.7

La ruta activa deja de depender de `EEPROM.h`. Todavía se usan el arranque del
Core, `setup()/loop()`, `Serial` y algunas esperas Arduino.

### Solución 1.8

La siguiente referencia es `v0.13-console-abstraction`; introduce una interfaz
propia de consola antes del futuro backend USART AVR.

---

## 2. Memorias y registros EEPROM

### Solución 2.1

Flash no es volátil y guarda programa; SRAM es volátil y guarda estado de
ejecución; EEPROM no es volátil y guarda la calibración entre reinicios.

### Solución 2.2

Tiene 1024 bytes, desde la dirección 0 hasta la 1023, ambas inclusivas.

### Solución 2.3

`EEAR` selecciona dirección; `EEDR` transporta el byte; `EECR` controla estado,
modo y strobes; `SPMCSR` informa de autoprogramación Flash.

### Solución 2.4

Es una máscara con un único bit a uno en la posición numérica de `EEPE`,
equivalente conceptualmente a `1U << EEPE`.

### Solución 2.5

`EERE` dispara una lectura; `EEPE` dispara e indica una escritura; `EEMPE`
autoriza temporalmente que el siguiente `EEPE` inicie esa escritura.

### Solución 2.6

La EEPROM es otro espacio y posee un controlador. Hay que cargar registros,
disparar operaciones, esperar estados y respetar tiempos; una escritura además
desgasta físicamente la celda.

### Solución 2.7

Al menos 100.000 ciclos de borrado/escritura por celda. Guardar calibraciones
ocasionales es razonable; escribir en cada iteración del programa no lo sería.

### Solución 2.8

Un mapa válido es: CPU espera `EEPE`, carga dirección en `EEAR`, activa `EERE`,
el controlador lee la celda y coloca el byte en `EEDR`, que recoge la CPU.

---

## 3. Capacidad, rangos y punteros

### Solución 3.1

`E2END` es la última dirección válida, 1023. Como el rango empieza en cero, el
número de direcciones es `1023 + 1 = 1024`.

### Solución 3.2

`size_t` es sin signo. Una suma demasiado grande puede envolver a un número
pequeño y hacer que un rango inválido parezca caber.

### Solución 3.3

Primero debe cumplirse `address <= capacity`. El espacio restante es entonces
`capacity - address` y se exige `length <= capacity - address`.

### Solución 3.4

`(1012,12)` es válido; `(1013,12)`, inválido; `(1024,0)`, válido como rango
vacío; `(1024,1)`, inválido.

### Solución 3.5

Si `address > capacity`, la resta sin signo haría underflow y produciría un
valor enorme. La primera comprobación hace segura la segunda.

### Solución 3.6

Solo cuando `length == 0`, porque no habrá ninguna desreferenciación.

### Solución 3.7

El backend debe leer los bytes del origen, no modificarlos. `const` expresa y
hace cumplir esa parte del contrato.

### Solución 3.8

Por ejemplo, con capacidad 1024: `(0,0)`, `(0,1)`, `(0,1024)`, `(0,1025)`,
`(1023,1)`, `(1023,2)`, `(1024,0)` y `(1024,1)`.

---

## 4. Lectura directa

### Solución 4.1

Esperar `EEPE == 0`, entrar en región crítica, cargar `EEAR`, activar `EERE`,
leer `EEDR` y restaurar el estado previo de interrupciones.

### Solución 4.2

Mientras se programa una celda no es posible leer EEPROM ni cambiar `EEAR` de
forma válida. Hay que esperar la finalización anterior.

### Solución 4.3

Es el strobe de lectura: el controlador lee la celda indicada por `EEAR` y
deja el resultado disponible en `EEDR`.

### Solución 4.4

La dirección HAL usa `size_t`, pero el registro combinado de dirección se
expresa como 16 bits. La validación previa asegura que el valor cabe.

### Solución 4.5

Los tres accesos forman una única transacción. Una ISR que cambiase la
dirección o los datos intermedios podría romper la coherencia de la lectura.

### Solución 4.6

La espera puede prolongarse hasta que termine una programación anterior. Fuera
de la región crítica permite que Timer1 y otras interrupciones sigan activas.

### Solución 4.7

La CPU se detiene cuatro ciclos por la lectura. Programar una celda utiliza el
oscilador del controlador durante alrededor de milisegundos, una escala mucho
mayor.

### Solución 4.8

Validar `destination` según longitud; validar dirección y longitud; recorrer
`index` desde cero a `length - 1`; leer `address + index` con la secuencia de
un byte; copiar a `destination[index]`; devolver `true`.

---

## 5. Escritura y modos de programación

### Solución 5.1

Esperar `EEPE`; esperar `SPMEN`; entrar en región crítica; cargar `EEAR`;
cargar `EEDR`; seleccionar modo 00; activar `EEMPE`; activar `EEPE` a tiempo;
restaurar interrupciones; esperar fin de `EEPE`.

### Solución 5.2

EEPROM no puede programarse mientras la CPU programa Flash. El control evita
solapar ambas operaciones.

### Solución 5.3

Selecciona borrado y escritura del byte en una operación atómica del
controlador.

### Solución 5.4

El OR crea una máscara con ambos bits; el complemento coloca ceros en ellos;
el AND conserva los demás bits de `EECR` y limpia únicamente `EEPM1:0`.

### Solución 5.5

No se inicia la escritura. `EEMPE` debe seguir activo cuando se escribe uno en
`EEPE`.

### Solución 5.6

El compilador podría generar secuencias read-modify-write con más
instrucciones o reordenar trabajo. Dos `sbi` consecutivos hacen explícita la
secuencia dentro de la ventana.

### Solución 5.7

El modo erase-and-write se documenta alrededor de 3,4 ms; otra tabla del mismo
datasheet expresa 3,3 ms típicos. Es la misma escala de varios milisegundos.

### Solución 5.8

Fuera: esperar `EEPE` y `SPMEN`, y la espera final. Dentro: preparar `EEAR`,
`EEDR`, modo y ejecutar `EEMPE -> EEPE`.

---

## 6. Ensamblador inline

### Solución 6.1

Plantilla: las dos líneas `sbi`; salidas: ninguna; entradas: dirección de
`EECR` y números de los dos bits; clobber: `"memory"`.

### Solución 6.2

El bloque no calcula una variable C de salida. Su efecto observable es activar
bits de un periférico.

### Solución 6.3

Conservan el significado en la plantilla y evitan que cambiar el orden de la
lista obligue a renumerar referencias posicionales.

### Solución 6.4

Solicita una constante inmediata de la clase AVR `I`. La dirección y los
números de bit se conocen en compilación y deben codificarse directamente.

### Solución 6.5

La dirección de `EECR` en el espacio de E/S que espera la instrucción, no el
contenido actual del registro.

### Solución 6.6

`sbi` solo codifica registros en las primeras 32 direcciones de E/S. `EECR`
está en `0x1F`; registros extendidos necesitarían otras instrucciones.

### Solución 6.7

`__volatile__` evita eliminar el asm con efectos; `"memory"` impide que el
compilador trate accesos de memoria cercanos como independientes y los mueva a
través del bloque. Ninguno deshabilita interrupciones.

### Solución 6.8

La anotación debe identificar: `sbi` de autorización, salto de línea de la
plantilla, `sbi` de inicio, ausencia de salidas, tres inmediatos nombrados y
barrera de memoria, sin introducir instrucciones nuevas.

---

## 7. Interrupciones, sincronía y concurrencia

### Solución 7.1

Devuelve una representación del `SREG` previo. Debe conservarse para restaurar
exactamente si las interrupciones estaban activas o ya desactivadas.

### Solución 7.2

Si la función fue llamada desde un contexto con interrupciones deshabilitadas,
un `sei()` incondicional cambiaría el estado del llamador y rompería anidación.

### Solución 7.3

Desde antes de cargar `EEAR/EEDR` y el modo hasta inmediatamente después de
activar `EEMPE` y `EEPE`.

### Solución 7.4

Síncrona significa que la función no retorna hasta acabar. No exige bloquear
ISR: restaura interrupciones y espera en el contexto principal.

### Solución 7.5

El hilo principal no realiza trabajo útil y consume ciclos mientras espera,
aunque las interrupciones todavía puedan atenderse.

### Solución 7.6

La operación podría acceder a otra celda o combinar dirección y dato de dos
contextos. Por eso el proyecto no permite ese intercalado.

### Solución 7.7

Quedaría en un bucle infinito porque no existe timeout ni código de fallo del
controlador.

### Solución 7.8

Una línea correcta muestra: espera con ISR posibles; región crítica corta sin
ISR; activación de hardware; restauración; programación EEPROM paralela a una
posible ISR Timer1; fin de `EEPE`; retorno.

---

## 8. `update`, desgaste y cortes de alimentación

### Solución 8.1

Lee el byte actual; si coincide retorna sin programar; si difiere llama a la
escritura física.

### Solución 8.2

La postcondición de la operación es que la celda contenga el valor pedido. Ya
se cumple, aunque no haya sido necesario modificarla.

### Solución 8.3

Evita erase-and-write y sus ciclos de desgaste cuando hay igualdad, pero toda
posición debe leerse antes de decidir.

### Solución 8.4

No cambia de dirección ni distribuye escrituras. Las modificaciones reales
siguen afectando a las mismas celdas del registro.

### Solución 8.5

No. Cada celda se completa antes de la siguiente, pero un corte puede ocurrir
entre dos bytes y dejar una mezcla de datos antiguos y nuevos.

### Solución 8.6

Magic, versión, CRC, dominio del factor y verificación posterior detectan
muchas inconsistencias. Falta una transacción multibyte con copia anterior
garantizada y commit recuperable.

### Solución 8.7

Mantiene RESET durante VCC insuficiente y reduce el riesgo de ejecutar una
secuencia EEPROM fuera de las condiciones eléctricas permitidas.

### Solución 8.8

Dos slots con secuencia, CRC y marcador final. Se escribe el slot inactivo, se
verifica y se publica al final; al arrancar se elige el válido más reciente.

---

## 9. Build, backends y C/C++

### Solución 9.1

El archivo nuevo todavía no implementaba toda la HAL. Excluirlo mantuvo el
backend Arduino completo y el firmware estable durante el desarrollo.

### Solución 9.2

Queda `-<hal_storage_arduino.cpp>`, de modo que `hal_storage_avr.c` es el activo.

### Solución 9.3

Definiciones múltiples de `hal_storage_capacity`, `hal_storage_read` y
`hal_storage_write`.

### Solución 9.4

Sirve de referencia legible, comparación semántica y backend alternativo, pero
la configuración evita que forme parte del binario Nano de `v0.12`.

### Solución 9.5

La cabecera declara linkage C cuando la incluye C++. El objeto C exporta esos
mismos nombres sin mangling, y el enlazador los hace coincidir.

### Solución 9.6

`extern "C"` es sintaxis C++. Un compilador C ya usa linkage C para esas
definiciones.

### Solución 9.7

Determina qué implementación satisface un contrato y qué símbolos forman el
programa final. Cambiarlo altera dependencias y comportamiento enlazado.

### Solución 9.8

Intermedio: `+<*>`, exclusiones GPIO/tiempo Arduino y
`-<hal_storage_avr.c>`. Final: se reemplaza esta última por
`-<hal_storage_arduino.cpp>`.

---

## 10. Tests y validación

### Solución 10.1

Botón 10, HX711 18, nivel 14, operaciones 14, `scale` 32 y almacenamiento 40;
total 128.

### Solución 10.2

`fake_hal_storage.cpp`, con memoria, fallos y observaciones controlables.

### Solución 10.3

Demuestran que la lógica de producción por encima de la HAL conserva sus 128
comportamientos al cambiar la selección del backend Nano.

### Solución 10.4

No ejecutan instrucciones AVR ni modelan ciclos, registros, desgaste, tensión
o persistencia física; el fake reemplaza toda esa frontera.

### Solución 10.5

Comprueba cabeceras específicas, restricciones del asm, instrucciones AVR,
ABI C/C++ y enlace del backend en el objetivo real.

### Solución 10.6

Por ejemplo: compatibilidad anterior, nueva calibración, reset, power cycle,
borrado, factor por defecto, HX711, botones, indicadores, Timer1 y Serial.

### Solución 10.7

Que dirección, tamaño, orden de bytes y formato interpretado permanecen
compatibles a través de dos implementaciones físicas diferentes.

### Solución 10.8

Tests: lógica rápida, sin registros. Build: toolchain y enlace, sin efecto
físico. Hardware: registros y persistencia reales, pero menor cobertura de
rutas de error y menor repetibilidad.

---

## 11. Memoria y documentación histórica

### Solución 11.1

`v0.11`: 748 bytes SRAM y 12.606 bytes Flash. `v0.12`: 748 bytes SRAM y 12.630
bytes Flash.

### Solución 11.2

La diferencia es `12630 - 12606 = 24` bytes. Respecto a `v0.11`, es
aproximadamente `24 / 12606 * 100 = 0,19 %`.

### Solución 11.3

El código directo puede contener validaciones, esperas y secuencias que el
wrapper resolvía de otra forma. El enlazador solo conserva lo necesario; el
nombre “librería” no determina su coste final.

### Solución 11.4

No hay contradicción real. Cambiar código de acceso puede modificar Flash sin
crear estado global nuevo; por eso la SRAM puede permanecer idéntica.

### Solución 11.5

`<PREVIOUS_RAM_BYTES>` y `<PREVIOUS_FLASH_BYTES>`.

### Solución 11.6

`f6d2afe` escribió 748 bytes de RAM y 12.606 bytes de Flash para el hito
anterior.

### Solución 11.7

La lección debe describir exactamente qué contenía `v0.12` y distinguir una
corrección posterior. Reescribir el tag falsearía la secuencia que se estudia.

### Solución 11.8

SRAM libre: `2048 - 748 = 1300` bytes. Flash libre del espacio de 30.720 bytes:
`30720 - 12630 = 18090` bytes.

---

## 12. Límites, diagnóstico y alternativas

### Solución 12.1

No añade wear levelling, slots redundantes, escritura asíncrona, interrupción
EEPROM-ready, perfiles múltiples, formato nuevo, nueva dirección ni eliminación
total del Core Arduino.

### Solución 12.2

Revisar `EEPE` previo; `SPMEN`; dirección/dato; bits de modo; entrada en región
crítica; instrucciones `EEMPE -> EEPE`; dirección de `EECR`; selección del
backend y, finalmente, alimentación/hardware.

### Solución 12.3

Comprobar que se guardó; leer 12 bytes; revisar magic, versión, CRC y factor;
verificar dirección y backend activo; revisar cortes/brown-out y el flujo que
decide usar el valor predeterminado.

### Solución 12.4

Las funciones EEPROM de AVR libc, especialmente sus variantes de actualización
de byte o bloque.

### Solución 12.5

Cola o propiedad del buffer, estado en curso, callbacks o polling, concurrencia,
cancelación, errores, finalización, ISR EEPROM-ready y pruebas temporales.

### Solución 12.6

Solo si una restricción medida priorizase evitar la lectura y se supiese que el
valor siempre cambia o el nivel inferior ya compara, aceptando el desgaste. No
es preferible en este contrato histórico.

### Solución 12.7

La atomicidad de una celda no agrupa doce operaciones. Un corte entre celdas
puede dejar un registro parcial aunque ninguna celda individual quede a medias.

### Solución 12.8

Medir Timer1 antes/durante/después; comprobar que las esperas están fuera de la
región crítica; verificar restauración de `SREG`; revisar ISR habilitada; medir
la duración; separar bloqueo del hilo principal de bloqueo de interrupciones.

---

## 13. Síntesis y transferencia

### Solución 13.1

Se reemplaza el backend Arduino de una HAL estable por acceso directo a
registros EEPROM AVR, conservando formato, política y comportamiento.

### Solución 13.2

GPIO y tiempo primero obtuvieron interfaces estables y luego backends AVR.
EEPROM repite la sustitución de una responsabilidad física sin propagar
registros hacia la aplicación.

### Solución 13.3

`app` llama a save; la política pide encode y write; el codec forma 12 bytes;
la HAL los recorre; el backend compara y programa registros; después se lee,
decodifica y verifica el factor.

### Solución 13.4

Cada capa debe conocer solo sus decisiones: intención de usuario, orden de
operaciones, formato, transferencia de bytes o protocolo de registros. Mezclar
vocabularios vuelve a acoplarlas.

### Solución 13.5

`hal_gpio_avr.c`, `hal_critical_avr.c`, `hal_time_avr.c` y
`hal_storage_avr.c`.

### Solución 13.6

El arranque, `setup()/loop()`, Serial y algunas esperas todavía dependen del
Core. Solo varias responsabilidades concretas son ya directas.

### Solución 13.7

Dependencia directa, interfaz propia, backend provisional, tests de lógica y
posterior backend de registros; en este caso, para salida/entrada de texto.

### Solución 13.8

Historial correcto, explicación completa, 52 fuentes equivalentes, 104 pares,
128 tests, sintaxis C/C++, revisión del asm, Markdown/enlaces, LF, ZIP sin
`.git`, índices actualizados y deuda de potencia conservada.

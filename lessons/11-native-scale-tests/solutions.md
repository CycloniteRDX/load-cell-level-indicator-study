# Soluciones — Lección 11

Estas soluciones explican el razonamiento esperado. Otra respuesta puede ser
válida si respeta el código, la frontera de test y el estado histórico de
`v0.10`.

---

## 1. Historia, alcance y responsabilidades

### Solución 1.1

- Tag inicial: `v0.9-avr-timebase`.
- Primer commit: `b5125f5`, estrategia de pruebas de `scale`.
- Tag final: `v0.10-native-scale-tests`.

### Solución 1.2

1. `b5125f5` define la estrategia.
2. `b71b1b9` crea entorno, fake y base de la suite.
3. `f892f04` cubre inicialización y factores.
4. `b73c2dd` cubre tara y cuentas netas.
5. `3878ef2` cubre peso y errores.
6. `fdc26ce` registra cobertura y validación final.

### Solución 1.3

No cambia ningún `.c`, `.cpp` o `.h` de producción. Solo cambia
`platformio.ini` y se añaden documentación y tests. Esto aísla el objetivo del
hito: obtener evidencia sobre el comportamiento existente sin alterarlo.

### Solución 1.4

Inicializar y esperar el HX711, mantener tara y factor, validarlos, promediar
lecturas, restar offset, convertir a gramos, exponer cuentas netas y conservar
estado ante errores.

### Solución 1.5

`native_hx711` prueba protocolo: bits, pulsos, signo, timeout y regiones
críticas a partir de una plataforma fake. `native_scale` prueba semántica de
balanza a partir de una API HX711 fake: promedios, tara, factor y masa.

### Solución 1.6

Obligaría a `scale` a conocer detalles que pertenecen al driver, duplicaría la
suite anterior y haría que un cambio de protocolo rompiese pruebas de aritmética
de alto nivel. Sustituir el driver completo crea una frontera más estable.

### Solución 1.7

Añade el documento de estrategia/cierre, el entorno de PlatformIO, la cabecera
de control del fake, su implementación C y el ejecutable de pruebas C++.

### Solución 1.8

Comienza en `269c4d7`, `docs: define calibration storage HAL strategy`, y
termina en `v0.11-calibration-storage-hal`.

---

## 2. PlatformIO, compilación y enlazado

### Solución 2.1

Significa que el target es un ejecutable del ordenador anfitrión construido con
su toolchain, no un binario AVR para el ATmega328P.

### Solución 2.2

`test_build_src = yes` permite incorporar código de `src/`; `-<*>` lo excluye
todo inicialmente y `+<scale.cpp>` incluye solo la unidad real que queremos
probar. El resto lo aportan Unity y los ficheros de `test/test_scale/`.

### Solución 2.3

`src/scale.cpp`, `test/test_scale/fake_hx711_driver.c` y
`test/test_scale/test_main.cpp`, además de Unity y cabeceras.

### Solución 2.4

Porque el fake ya define la API `hx711_*` que necesita `scale.cpp`. Incluir el
driver y la plataforma reales introduciría hardware, duplicaría símbolos y
cambiaría la unidad probada.

### Solución 2.5

El compilador deja en el objeto de `scale.cpp` una referencia externa al símbolo
con linkage C. El objeto del fake exporta una definición compatible. El
enlazador une referencia y definición al construir el ejecutable.

### Solución 2.6

Normalmente el enlazador informaría definiciones múltiples del mismo símbolo.
Aunque una toolchain eligiese una por reglas especiales, el resultado sería
ambiguo y no una prueba aislada fiable.

### Solución 2.7

Cada entorno tiene sus propios filtros y produce un ejecutable distinto. El
entorno del Nano compila fuentes de producto y no incorpora los directorios de
test como unidades de firmware.

### Solución 2.8

Native: test → `scale.cpp` → cabecera HX711 → fake. Nano: aplicación →
`scale.cpp` → cabecera HX711 → `hx711_driver.c` → `hx711_platform.c` → HAL y
AVR. El contrato central coincide; cambia la definición enlazada.

---

## 3. Estado y cola del fake

### Solución 3.1

El estado retornado por init, el estado retornado por wait-ready y el booleano
retornado por is-ready.

### Solución 3.2

Una llamada debe poder devolver simultáneamente un resultado de operación y,
solo si es correcto, un valor bruto. Mantenerlos juntos conserva la relación
temporal y permite insertar errores en posiciones concretas.

### Solución 3.3

El primero indica cuántas entradas cargó Arrange. El segundo indica cuántas
solicitó el código de producción. Su diferencia revela respuestas que quedaron
sin usar.

### Solución 3.4

El código llamó a `hx711_read_raw()` cuando ya no quedaba una respuesta
preparada. El fake devuelve timeout y deja evidencia del consumo excesivo.

### Solución 3.5

Preparadas 5, consumidas 3 y `sequence_exhausted = false`. Detenerse antes no
es agotar la cola; quedan dos entradas disponibles.

### Solución 3.6

La tercera llamada detecta `consumed >= prepared`, devuelve
`HX711_STATUS_TIMEOUT`, deja consumidas 2, preparadas 2 y pone el flag a true.
El contador de llamadas a read-raw sí alcanza 3.

### Solución 3.7

255 es la mayor petición de producción. La posición adicional permite que el
contador interno llegue a 256 y que la comprobación de capacidad sea simple,
sin ampliar el dominio de `samples`.

### Solución 3.8

Un `uint8_t` pasa de 255 a cero y no puede representar «256 posiciones
preparadas». `uint16_t` sí representa de 0 a 256 y evita el rollover del estado
interno del fake.

---

## 4. Dobles, aislamiento y helpers

### Solución 4.1

Actúa como stub cuando devuelve un valor fijo, por ejemplo en power-down. Actúa
como spy cuando registra llamadas, argumentos y consumo para que el test los
consulte después.

### Solución 4.2

`setUp()` llama al reset del fake: respuestas configuradas, cola, contadores,
flag de agotamiento, pines y timeout observados.

### Solución 4.3

Son variables `static` privadas de otra unidad de traducción y duran todo el
proceso. El reset del fake no tiene acceso legítimo ni responsabilidad sobre el
estado real de `scale`.

### Solución 4.4

El primer reset limpia la dependencia simulada. Un `scale_init()` correcto
inicializa el dispositivo real del módulo y restablece offset 0/factor 1.0. Uno
no sustituye al otro.

### Solución 4.5

Cada caso establece el estado que necesita llamando a la API pública, mediante
`scale_init()`, una tara preparada o helpers. No presupone el valor dejado por
el test anterior.

### Solución 4.6

Crea deliberadamente un offset y factor distintos de los iniciales. Así un
fallo posterior puede demostrar preservación y un éxito posterior puede
demostrar reinicio.

### Solución 4.7

Si el escenario no cabe o una inserción falla, Unity detiene el caso durante la
preparación. Sin la aserción, el test ejecutaría producción con una cola
incompleta y el diagnóstico sería engañoso.

### Solución 4.8

Arrange: inicializar, fijar factor, preparar 20 lecturas y tarar; después resetear
solo el fake y configurar timeout en wait-ready. Act: llamar `scale_init()`.
Assert: false, dos llamadas acumuladas donde corresponda y offset/factor
anteriores intactos.

---

## 5. Inicialización y actualización transaccional

### Solución 5.1

Init del driver; retorno si falla; wait-ready con 2000 ms; retorno si falla;
poner offset a cero; poner factor a uno; devolver true.

### Solución 5.2

`LOADCELL_DOUT_PIN`, `LOADCELL_SCK_PIN` y
`SCALE_INITIAL_READY_TIMEOUT_MS = 2000U`.

### Solución 5.3

El dispositivo no quedó válido para esperar conversiones. Continuar puede
ocultar el error original, generar llamadas inválidas y desperdiciar hasta dos
segundos.

### Solución 5.4

Solo después de que init y wait-ready hayan devuelto OK. Ninguna ruta de error
alcanza esas asignaciones.

### Solución 5.5

El estado nuevo se publica únicamente tras completar todas las condiciones. Si
algo falla, se conserva íntegro el estado previo; no queda una mezcla parcial.

### Solución 5.6

`scale_init()` devuelve true, el offset pasa a 0 y el factor a `1.0F`.

### Solución 5.7

La función devuelve false y conserva offset 1234/factor 45.5, porque el reset se
encuentra después de la espera correcta.

### Solución 5.8

Comprobar false, una llamada a init y cero llamadas a wait-ready. El booleano
por sí solo no distingue el retorno inmediato de una espera innecesaria.

---

## 6. Factor de calibración y punto flotante

### Solución 6.1

`gramos = cuentas netas / factor`; el factor se expresa en cuentas por gramo.

### Solución 6.2

El signo de la lectura cambia con polaridad eléctrica y orientación mecánica.
Un factor negativo puede convertir correctamente una respuesta invertida.

### Solución 6.3

Ambos ceros, NaN, ambos infinitos y cualquier magnitud estrictamente inferior a
`0.000001F`, con signo positivo o negativo.

### Solución 6.4

Las comparaciones ordenadas con NaN son falsas. `fabsf(NaN)` sigue siendo NaN y
la comparación con el límite no lo clasifica como pequeño; hace falta
`isnan()`.

### Solución 6.5

Sí. `fabsf()` produce exactamente la magnitud límite y la condición usa `<`.
Solo se rechazan magnitudes menores, no iguales.

### Solución 6.6

El último factor válido debe permanecer sin cambios. La validación ocurre antes
de la asignación.

### Solución 6.7

Los decimales pueden no tener representación binaria exacta y una división
introduce redondeo. Una tolerancia controlada comprueba el valor útil sin exigir
identidad bit a bit.

### Solución 6.8

- Válidos: `46.0F`, `-46.0F`, `-0.000001F`.
- Inválidos: ambos ceros, `0.0000005F`, infinito y NaN.

---

## 7. Tara y fallos posicionales

### Solución 7.1

20, según `TARE_SAMPLES`.

### Solución 7.2

Cada pareja suma 400. Diez parejas suman 4000 y `4000 / 20 = 200`. El offset
nuevo es 200 cuentas.

### Solución 7.3

Evita publicar un offset parcial. La variable local solo se copia al estado
cuando las 20 lecturas y el promedio terminan correctamente.

### Solución 7.4

Una llamada a read-raw y una entrada consumida. El bucle retorna en el primer
error.

### Solución 7.5

Ocho: siete correctas más la octava que devuelve el error.

### Solución 7.6

La petición contractual era un promedio de 20. Con 19 no se cumple el tamaño de
muestra, aunque haya suficiente información para calcular otro promedio.

### Solución 7.7

Que una tara correcta posterior sustituye, no acumula ni ignora, el offset
anterior.

### Solución 7.8

El llamador no puede recibir el error directamente. El test debe inferirlo por
estado conservado y spies; la aplicación también tiene menos información para
señalizar fallos.

---

## 8. Promedios y cuentas netas

### Solución 8.1

`neto = (suma de lecturas / samples mediante división entera) - tare_offset`.

### Solución 8.2

`1250 - 1000 = 250 cuentas`.

### Solución 8.3

Devolver false, no llamar al driver y no intentar escribir en memoria.

### Solución 8.4

Devolver false, conservar la salida y realizar cero lecturas; dividir entre cero
sería inválido.

### Solución 8.5

La suma es `-30`. El valor exacto es `-7.5`, pero la división entera trunca
hacia cero y produce `-7`.

### Solución 8.6

`-7 - (-100) = 93 cuentas`.

### Solución 8.7

El llamador solo debe aceptar un valor cuando el retorno es true. Escribir un
promedio parcial antes de conocer el éxito expondría datos incompletos y
rompería la propiedad de preservación.

### Solución 8.8

Ejemplo: OK 100, OK 200, TIMEOUT, OK 300, OK 400; centinela 77.5. Deben existir
3 llamadas, 3 consumos, retorno false y salida todavía 77.5. El flag de
agotamiento queda false porque sí había una tercera entrada preparada.

---

## 9. Rango aritmético

### Solución 9.1

Mínimo `-8 388 608`; máximo `8 388 607`.

### Solución 9.2

Mínimo `-2 147 483 648`; máximo `2 147 483 647`.

### Solución 9.3

`8 388 607 × 255 = 2 139 094 785`.

### Solución 9.4

`-8 388 608 × 255 = -2 139 095 040`.

### Solución 9.5

Ambos caben. Hasta el máximo quedan `8 388 862`; desde el mínimo quedan
`8 388 608` de margen.

### Solución 9.6

Sí, por muy poco: `8 388 607 × 256 = 2 147 483 392`, que queda 255 por debajo
de `INT32_MAX`. El extremo negativo sería exactamente `INT32_MIN`.

### Solución 9.7

El máximo pasaría a 65 535 y el producto rondaría `5.5 × 10^11`, muy fuera de
`int32_t`. Haría falta un acumulador de 64 bits o limitar explícitamente el
número de muestras.

### Solución 9.8

El máximo de 25 bits con signo es `16 777 215`. Multiplicado por 255 da
`4 278 189 825`; el mínimo produce `-4 278 190 080`. No caben en `int32_t`, por
lo que se necesita `int64_t` o una estrategia de promedio incremental segura.

---

## 10. Peso, signos y parámetros de salida

### Solución 10.1

Validar puntero, consultar readiness, leer/promediar, restar tara, dividir por
el factor, escribir la salida y devolver true.

### Solución 10.2

Neto: `-100000 - (-170000) = 70000`. Masa:
`70000 / 46.5 ≈ 1505.376344`, aproximadamente `1505.376 g`.

### Solución 10.3

Da `-10 g`. Prueba que un factor negativo aceptado participa realmente en la
conversión e invierte el signo.

### Solución 10.4

Neto `545 - 1000 = -455`; `-455 / 45.5 = -10 g`. Prueba cuentas netas negativas
con factor positivo.

### Solución 10.5

No existe un destino válido. Consultar el ADC sería trabajo y efecto observable
innecesarios y podría consumir disponibilidad antes de rechazar el argumento.

### Solución 10.6

El centinela permanece intacto, is-ready recibe una llamada y read-raw recibe
cero.

### Solución 10.7

Una llamada a is-ready, una a read-raw, retorno false y salida sin modificar.
La entrada fallida cuenta como consumida.

### Solución 10.8

Preparar init correcto, factor `-45.5`, ready true, lectura `455` y centinela.
Llamar a peso; exigir true, `-10 g`, una consulta ready, una lectura y un
consumo, sin agotamiento.

---

## 11. C, C++ y diferencias de plataforma

### Solución 11.1

`scale.cpp` y `test_main.cpp` se compilan como C++; `fake_hx711_driver.c` se
compila como C.

### Solución 11.2

Hace que las declaraciones vistas por C++ usen linkage C, compatible con los
símbolos que exporta el fichero `.c`.

### Solución 11.3

La referencia C++ tendría un nombre decorado con información de tipos, mientras
la definición C exportaría un nombre simple. El enlazador no encontraría una
definición coincidente.

### Solución 11.4

No. Cambia el linkage de las funciones declaradas; no elimina características
del lenguaje usado en el cuerpo ni convierte tipos arbitrariamente.

### Solución 11.5

En AVR `long` es de 32 bits. En Linux x86-64 normalmente es de 64 bits. Por eso
no debe suponerse que todos los tipos fundamentales tienen el mismo ancho.

### Solución 11.6

`int32_t` garantiza exactamente 32 bits donde exista. El análisis de límites y
la representación de cuentas son iguales en host y AVR, en vez de depender de
`int` o `long`.

### Solución 11.7

Ejemplos: acceso atómico de 32 bits en CPU de 8 bits, configuración de registros
Timer/GPIO y temporización física de pulsos. También consumo real de SRAM y
comportamiento eléctrico.

### Solución 11.8

Ejecutar el build cruzado y leer el primer diagnóstico real. Revisar tipos,
cabeceras, linkage C/C++, disponibilidad de funciones matemáticas, filtros de
PlatformIO y backends AVR. No cambiar el test para ocultar un error target.

---

## 12. Cobertura, regresión y diagnóstico

### Solución 12.1

Inicialización 6, factor 6, tara 5, cuentas netas 9 y peso 6. Total 32.

### Solución 12.2

Botón 10, HX711 18, nivel 14, operaciones 14 y scale 32; total 88.

### Solución 12.3

La configuración nueva o los símbolos añadidos podrían interferir con otro
entorno. La regresión verifica que las capacidades anteriores permanecen
intactas.

### Solución 12.4

El número no indica qué particiones, límites o invariantes se cubren. Muchos
tests redundantes pueden dejar sin comprobar una única ruta crítica.

### Solución 12.5

Por ejemplo: montaje mecánico, ruido eléctrico, temporización HX711, registros
AVR, EEPROM, Serial, calibración interactiva o integración completa.

### Solución 12.6

Los tests verifican producción contra el comportamiento que el fake ofrece. Si
el fake modela mal el contrato real, ambos pueden concordar entre sí y diferir
del dispositivo físico.

### Solución 12.7

Cero bytes adicionales por la suite. Los tests pertenecen a otro ejecutable y
el firmware de producción no cambia; se conservan 748 bytes de SRAM estática y
12 620 bytes de flash documentados.

### Solución 12.8

Revisar el retorno inmediato tras un `status != OK` en el helper de promedio.
También verificar que el fake colocó el timeout en la posición prevista. El
resultado esperado es detenerse justo después de consumir la entrada fallida.

---

## 13. Diseño y razonamiento aplicado

### Solución 13.1

El enlazado no añade punteros ni cambia la API; selecciona una implementación
por ejecutable. Los callbacks permiten elegir en runtime y hacen explícita la
dependencia, pero amplían estado, inicialización y posibles errores de puntero.

### Solución 13.2

Facilitaría mocks y polimorfismo explícito. Costaría clases, herencia, llamadas
virtuales y una arquitectura menos alineada con el estilo procedural y los
recursos del firmware.

### Solución 13.3

Rompería encapsulación y expondría detalles a otras unidades. Los tests se
acoplarían a la representación interna en vez de al contrato público y al
comportamiento observable.

### Solución 13.4

El llamador podría distinguir éxito y error directamente y los tests tendrían
una aserción adicional clara. Pero cambiaría API y comportamiento de producción,
por lo que no pertenecería a la etapa histórica «solo pruebas».

### Solución 13.5

Elegir una suma con fracción mayor o menor que 0.5 y casos negativos, por
ejemplo `-30/4`. Definir primero la regla de empate y después exigir el entero
redondeado, no el truncado actual.

### Solución 13.6

Podría compilar `scale.cpp` y `hx711_driver.c` reales, sustituyendo solo
`hx711_platform.c` por el fake de pulsos. Cubriría la cadena conjunta, pero
duplicaría parte de ambas suites y produciría fallos menos localizables.

### Solución 13.7

Native: lógica; ejemplo, fórmula incorrecta. Build AVR: compatibilidad target;
ejemplo, símbolo o cabecera no disponible. Hardware: integración física;
ejemplo, ruido, cableado o temporización eléctrica.

### Solución 13.8

El test inserta una respuesta en la cola; el fake la devuelve al símbolo
`hx711_read_raw()`; `scale` la promedia y resta tara; divide el neto por el factor;
Unity compara el valor escrito por `scale_read_weight()` con la masa esperada.

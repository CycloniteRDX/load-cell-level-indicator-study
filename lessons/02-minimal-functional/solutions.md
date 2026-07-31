# Soluciones — Lección 02

Estas respuestas son modelos razonados. Una explicación equivalente y
técnicamente correcta también es válida.

---

## 1. Historia y propósito

### Solución 1.1

Orden:

| Orden | Commit | Capacidad |
| ---: | --- | --- |
| 1 | `24c0544` | Declarar Bogde |
| 2 | `9a88a45` | Leer cuentas brutas |
| 3 | `32e2abd` | Tara y cuentas netas |
| 4 | `09df97f` | Calibración interactiva |
| 5 | `3a9749a` | Medida normal en gramos |
| 6 | `25855fb` | Pulsador de tara con debounce |
| 7 | `ea5ddd6` | Tres niveles con histéresis |

### Solución 1.2

`e509f93` validaba entorno, placa, LED y serie. `v0.1` valida el recorrido desde
una carga física hasta un nivel visual, incluyendo cero, escala e interacción.

### Solución 1.3

Los commits pequeños aíslan preguntas. Si una lectura falla después de añadir
solo Bogde y el HX711, el espacio de búsqueda es reducido. Un cambio único con
todas las capacidades mezclaría fallos de comunicación, cálculo, entrada y
salida.

### Solución 1.4

Capacidad de producto:

- Leer HX711.
- Hacer tara física.
- Encender LED por nivel.
- Guardar calibración.

Mejora interna:

- Separar el módulo de botón.
- Introducir una HAL.

Una capacidad puede requerir mejoras internas, pero la clasificación pregunta
qué percibe directamente el usuario.

### Solución 1.5

Es mínima porque solo contiene lo necesario para medir, poner a cero, clasificar
y señalar. Es funcional porque ese recorrido completo ya puede utilizarse.

---

## 2. Dependencias y PlatformIO

### Solución 2.1

`lib_deps` es la opción. `=` introduce su valor. La línea indentada es un
elemento de la lista. `bogde` identifica al propietario y `HX711` al paquete.

### Solución 2.2

`platformio.ini` indica a PlatformIO dónde obtener y preparar el paquete.
`#include <HX711.h>` hace visible la interfaz necesaria en una unidad de
traducción C++.

### Solución 2.3

Declarar una biblioteca no obliga a llamar a su código. El `main.cpp` todavía es
el del blink.

### Solución 2.4

No sabemos con certeza qué versión exacta ni qué bytes instaló PlatformIO en una
construcción histórica concreta.

### Solución 2.5

Sería fabricar evidencia. Podemos proponer una versión para una práctica nueva,
pero no atribuirla retrospectivamente al commit.

### Solución 2.6

```text
main.cpp
→ interfaz HX711.h
→ implementación HX711.cpp
→ API Arduino
→ registros GPIO
→ ATmega328P
→ DOUT y PD_SCK
→ HX711
```

### Solución 2.7

Analiza inclusiones y manifiestos para determinar qué bibliotecas necesita
compilar y qué rutas de cabecera debe ofrecer al compilador.

---

## 3. Clase, objeto y métodos

### Solución 3.1

- Clase: `HX711`.
- Objeto: `scale`.
- Método: `begin()`.

### Solución 3.2

Solicita una operación o miembro perteneciente al objeto situado a la izquierda:

```text
ejecuta begin sobre scale
```

### Solución 3.3

El constructor crea e inicializa el objeto C++. `begin()` puede realizar una
inicialización dependiente de recursos disponibles más tarde, como números de
pin y GPIO.

### Solución 3.4

Pines DOUT y PD_SCK, ganancia, offset y factor de escala.

### Solución 3.5

La declaración informa de nombre, parámetros y retorno. La implementación
contiene las sentencias que realizan la operación.

### Solución 3.6

Debe persistir durante toda la ejecución y compartirse entre las funciones del
archivo. Un objeto local de `setup()` dejaría de estar en ámbito al terminar la
función.

### Solución 3.7

Canal A con ganancia 128, mediante el argumento predeterminado.

---

## 4. Lectura bruta y protocolo

### Solución 4.1

`HIGH` indica conversión no disponible. `LOW` indica datos preparados para
extraer.

### Solución 4.2

Devuelve un booleano de disponibilidad. No obtiene todavía los 24 bits ni
convierte a gramos.

### Solución 4.3

Esperar disponibilidad, proteger la secuencia, generar pulsos, recoger 24 bits,
generar pulsos de selección, extender signo y devolver un entero.

### Solución 4.4

Un entero firmado de 32 bits contiene todo el rango de uno firmado de 24 bits.
Los ocho bits superiores se rellenan de acuerdo con el signo.

### Solución 4.5

`0x7FFFFF` tiene bit de signo 0 y se extiende a `0x007FFFFF`: máximo positivo de
24 bits.

`0x800000` tiene bit de signo 1 y se extiende a `0xFF800000`: mínimo negativo de
24 bits.

### Solución 4.6

El HX711 interpreta un `PD_SCK` alto superior a 60 µs como solicitud de
power-down. Una interrupción puede estirar el pulso y alterar la secuencia.

### Solución 4.7

Sí. `read()` contiene una espera propia. Normalmente termina enseguida porque
acabamos de observar disponibilidad, pero la API sigue siendo bloqueante.

### Solución 4.8

Solo demuestra sensibilidad y comunicación aproximada. Faltan origen, escala,
caracterización mecánica y validación con referencias.

---

## 5. Tipos, ámbito y duración

### Solución 5.1

- `static`: linkage interno en ámbito de archivo.
- `const`: no reasignable mediante ese nombre.
- `uint8_t`: entero sin signo de 8 bits.
- `TARE_SAMPLES`: identificador.
- `20`: valor inicial.

### Solución 5.2

De 0 a 255.

### Solución 5.3

Ambos ocupan 32 bits en AVR. `long` es firmado; `unsigned long` representa solo
valores no negativos y tiene aritmética módulo $2^{32}$.

### Solución 5.4

Coincide con el retorno de `millis()` y permite utilizar correctamente la resta
temporal sin signo.

### Solución 5.5

El literal es de tipo `float`, no `double`.

### Solución 5.6

En esta toolchain AVR ambos son normalmente de 32 bits. En un PC, `double` suele
ser de 64 bits. El estándar y la implementación deben consultarse.

### Solución 5.7

No. `const` expresa una regla del lenguaje. La colocación depende de toolchain,
uso, memoria y optimización.

### Solución 5.8

Persisten entre iteraciones:

- `latest_weight_grams`.
- `current_level`.
- `last_print_ms`.

Locales de una ejecución:

- `now`.
- `raw_button_state`.

Los locales se vuelven a crear conceptualmente en cada llamada.

---

## 6. Tara y promedio

### Solución 6.1

```text
R = código bruto medio
O = código adoptado como cero
N = diferencia respecto al cero
```

$$N = R - O$$

### Solución 6.2

$$N = -104200 - (-172700) = 68500$$

### Solución 6.3

No. Son pequeñas variaciones alrededor de cero compatibles con ruido, deriva y
promedio finito.

### Solución 6.4

Obtiene 20 conversiones, calcula su promedio y lo guarda como `OFFSET`.

### Solución 6.5

Reduce parte del ruido aleatorio no correlacionado. No corrige roce, offset mal
tomado, no linealidad, saturación, mala referencia ni deriva sistemática.

### Solución 6.6

Aproximadamente:

$$20 / 10 = 2\ \text{s}$$

sin contar pequeñas sobrecargas.

### Solución 6.7

Si hay contenido presente, el firmware lo adopta como cero. Las medidas
posteriores quedan referidas a un estado incorrecto.

### Solución 6.8

`return` termina la llamada actual a `loop()`, pero Arduino vuelve a invocarla.
`while (true)` no termina y detiene deliberadamente el avance de esa ruta.

---

## 7. Calibración

### Solución 7.1

$$K = 68384 / 1500 = 45.589333\ldots\ \text{cuentas/g}$$

### Solución 7.2

Primero:

$$N = -104200 - (-172700) = 68500$$

Después:

$$M = 68500 / 45.589332 \approx 1502.54\ \text{g}$$

### Solución 7.3

$$K = -46000 / 1000 = -46\ \text{cuentas/g}$$

El factor debe ser negativo si mantenemos ese cableado y el convenio de
división.

### Solución 7.4

$$
\frac{\text{cuentas}}
     {\text{cuentas/g}}
= \text{g}
$$

Las cuentas se cancelan.

### Solución 7.5

Porque dividir entre uno no altera el valor:

$$N / 1 = N$$

### Solución 7.6

Solo guarda un factor numérico y divide. La unidad depende de cómo se obtuvo el
factor.

### Solución 7.7

No. Solo cambia la representación textual.

### Solución 7.8

El factor calculado, el offset y cualquier estado en SRAM. No se escriben en
EEPROM.

### Solución 7.9

Solo ajusta origen y pendiente alrededor de una referencia. Otros puntos pueden
revelar no linealidad, roces, carga excéntrica o saturación.

---

## 8. Comunicación serie

### Solución 8.1

`'t'` es un literal de carácter. `"t"` es una cadena que contiene `t` y un
terminador nulo.

### Solución 8.2

Número de bytes recibidos que esperan en el buffer.

### Solución 8.3

Extrae un byte y lo devuelve. El número de bytes disponibles disminuye.

### Solución 8.4

Según la configuración de final de línea puede enviar:

```text
't', '\r', '\n'
```

### Solución 8.5

Evita interpretar `\r` o `\n` como un comando nuevo y elimina residuos de la
línea.

### Solución 8.6

Se procesa la primera `t`; la segunda puede descartarse. El diseño no conserva
una cola completa de comandos.

### Solución 8.7

Si el carácter es `t` o `T`, el flujo cae en el mismo cuerpo, ejecuta tara y
`break` termina el `switch`.

### Solución 8.8

En el experimento, esperar es la tarea principal y sincroniza pasos físicos. En
un producto impediría atender medida, botón e indicadores.

---

## 9. Pulsador y antirrebote

### Solución 9.1

```text
D4 ─── pulsador normalmente abierto ─── GND
```

El pull-up interno conecta débilmente D4 a VCC.

### Solución 9.2

Con el contacto abierto, la resistencia interna lleva la entrada hacia VCC.

### Solución 9.3

Una entrada sin camino definido a HIGH o LOW puede captar ruido y adoptar
estados impredecibles.

### Solución 9.4

Ejemplo:

```text
HIGH, LOW, HIGH, LOW, LOW, HIGH, LOW, LOW, LOW
```

### Solución 9.5

`last_raw_button_state` sigue cambios instantáneos. `stable_button_state` solo
se actualiza después de que un valor permanezca quieto durante el intervalo.

### Solución 9.6

Se sustituye por `now`; empieza un periodo nuevo de estabilización.

### Solución 9.7

No permanece bajo durante los 40 ms exigidos.

### Solución 9.8

El evento se emite al aceptar HIGH → LOW. Mientras permanezca LOW ya no hay
cambio respecto al estado estable.

### Solución 9.9

Durante una operación bloqueante, como una tara de 20 conversiones. Si la
pulsación empieza y termina mientras no se consulta el pin, puede perderse.

### Solución 9.10

Ventaja: el bucle vuelve antes y atiende mejor entradas. Coste: menor promedio y
más ruido instantáneo.

---

## 10. Tiempo no bloqueante

### Solución 10.1

Calcula el tiempo transcurrido. Si es menor de 500 ms, termina sin imprimir. Las
otras tareas pueden seguir ejecutándose en otras partes del bucle.

### Solución 10.2

Transcurrieron 320 ms. No se imprime.

### Solución 10.3

Transcurrieron 500 ms. Se imprime porque la condición `< 500` es falsa.

### Solución 10.4

En módulo 256:

$$4 - 250 = -246 \equiv 10 \pmod{256}$$

Han pasado diez cuentas.

### Solución 10.5

La resta modular produce la distancia correcta a través de cero para intervalos
cortos.

### Solución 10.6

`delay()` impide que el flujo principal avance durante 500 ms. La comprobación
de `millis()` retorna y permite ejecutar otras tareas.

### Solución 10.7

No. `last_print_ms = now` programa desde el instante actual. Se pierde la
cadencia atrasada y aparece un único mensaje cuando vuelva a corresponder.

### Solución 10.8

Si no hay conversión, retorna inmediatamente en vez de esperar, permitiendo
atender otras tareas.

---

## 11. Estado, `enum` e histéresis

### Solución 11.1

Los nombres expresan significado, restringen el vocabulario conceptual y
reducen números mágicos.

### Solución 11.2

Distingue falta de medida de un nivel válido, especialmente de 0 g.

### Solución 11.3

| Masa | Estado inicial |
| ---: | --- |
| 499.9 g | LOW |
| 500.0 g | MEDIUM |
| 999.9 g | MEDIUM |
| 1000.0 g | HIGH |

### Solución 11.4

```text
500  → LOW
519  → LOW
520  → MEDIUM
1000 → MEDIUM
1019 → MEDIUM
1020 → HIGH
```

### Solución 11.5

```text
1000 → HIGH
981  → HIGH
980  → MEDIUM
500  → MEDIUM
481  → MEDIUM
480  → LOW
```

### Solución 11.6

Desde LOW no se sube hasta 520. Desde MEDIUM no se baja hasta 480. La banda
conserva historia.

### Solución 11.7

Salta directamente a HIGH porque cumple primero `>= 1020`.

### Solución 11.8

Salta directamente a LOW porque cumple `<= 480`.

### Solución 11.9

Lo define la existencia de estados, memoria y reglas de transición, no la
sintaxis concreta.

### Solución 11.10

Garantiza que no quede encendido un estado anterior. Después se activa como
máximo el seleccionado.

### Solución 11.11

Puntero a caracteres tratados como constantes. El puntero puede copiarse o
cambiar de dirección; los caracteres apuntados no deben modificarse.

### Solución 11.12

Una cadena literal tiene duración estática. Un array local automático deja de
existir al retornar y el puntero quedaría colgante.

---

## 12. Flujo y validez de datos

### Solución 12.1

Serie, botón, LED, estado apagado, HX711, timeout, factor, espera, tara y mensajes
de uso.

### Solución 12.2

Comando serie, debounce, posible tara, posible adquisición y posible impresión.

### Solución 12.3

`0.0F` puede ser una medida válida o el valor inicial. El booleano separa valor
de validez.

### Solución 12.4

La lectura y el estado se calcularon con el offset anterior. Reutilizarlos
mostraría información incoherente.

### Solución 12.5

Seguiría mostrándose temporalmente un nivel antiguo durante o después de cambiar
el cero.

### Solución 12.6

Solo después de consumir una conversión nueva.

### Solución 12.7

- `process_serial_commands`: puede bloquear si ejecuta `perform_tare`.
- `tare_button_pressed`: no bloquea deliberadamente.
- `perform_tare`: bloquea durante varias conversiones.
- `update_weight_measurement`: retorna si no está listo; la lectura interna es
  síncrona cuando consume el dato.
- `print_weight_periodically`: no bloquea deliberadamente, salvo el tiempo de
  transmisión/gestión serie que imponga la API.

---

## 13. Diagnóstico razonado

### Solución 13.1

Comprobar:

- `lib_deps`.
- Raíz del proyecto.
- Entorno.
- Instalación de la dependencia.
- Índice C/C++.
- Nombre y mayúsculas de la cabecera.
- Salida completa de compilación.

### Solución 13.2

Demuestra que el programa no observó disponibilidad en el periodo comprobado.
No demuestra por sí solo si fallan alimentación, cable, pin, módulo o tasa.

### Solución 13.3

El factor de calibración. Mostrar la mitad sugiere aproximadamente el doble de
cuentas por gramo almacenadas respecto al valor correcto, aunque debe revisarse
todo el procedimiento.

### Solución 13.4

No linealidad, carga excéntrica, roce, referencia incorrecta, deformación,
saturación o montaje diferente.

### Solución 13.5

Ese commit aún no contiene pulsador ni debounce. Si se añadió una lectura
ingenua por cuenta propia, el nivel mantenido y los rebotes pueden repetir la
acción.

### Solución 13.6

Sí. Una pulsación que no permanece estable 40 ms se filtra deliberadamente.

### Solución 13.7

No. Desde MEDIUM hay que llegar a 480 g o menos para bajar a LOW.

### Solución 13.8

La tara automática pudo adoptar el recipiente lleno como cero.

### Solución 13.9

Estado impreso, llamada a actualización, pin configurado, nivel lógico en el
pin, resistencia, polaridad del LED, continuidad y GND.

### Solución 13.10

No necesariamente. Puede existir solo una discordancia entre
`Serial.begin(115200)` y la velocidad del monitor. El LED demuestra que parte de
la lógica sigue funcionando.

---

## 14. Modificaciones razonadas

### Solución 14.1

Si el número declarado no coincide con la masa física, el factor queda escalado
incorrectamente y todas las medidas posteriores tienen un error multiplicativo.

### Solución 14.2

La tara termina antes, pero el promedio suele ser más sensible al ruido.

### Solución 14.3

Puede reducir ruido, pero cada actualización necesita diez conversiones
consecutivas. El botón y las demás tareas pueden atenderse con mayor latencia.

### Solución 14.4

El primer estado instantáneo diferente puede aceptarse sin filtrado temporal.
Los rebotes pueden generar transiciones adicionales.

### Solución 14.5

Hay que mantener el botón estable aproximadamente un segundo. Las pulsaciones
normales pueden ignorarse y la interfaz se vuelve lenta.

### Solución 14.6

Las fronteras de subida y bajada coinciden con 500 y 1000 g. El ruido cercano
puede alternar el nivel.

### Solución 14.7

```text
LOW → MEDIUM:    600 g
MEDIUM → LOW:    400 g
MEDIUM → HIGH:  1100 g
HIGH → MEDIUM:   900 g
```

### Solución 14.8

Desde LOW, cambiar de una lectura de 100 g a otra de 1200 g. Sin salto directo,
la implementación podría mostrar MEDIUM al menos durante una iteración.

### Solución 14.9

Ventaja: indica visualmente “sin medida” o error. Riesgo: el usuario puede
interpretar los tres LED como nivel o fallo diferente si no existe una leyenda.

### Solución 14.10

Sumar el periodo conserva mejor una rejilla temporal y reduce deriva. Después de
un bloqueo largo puede intentar recuperar periodos en iteraciones rápidas,
dependiendo de la estructura completa. Asignar `now` descarta el retraso.

---

## 15. Práctica física

### Solución 15.1

Debe documentarse con datos reales. La prueba demuestra comunicación,
variación, ruido aproximado y signo. No demuestra calibración ni exactitud.

### Solución 15.2

Offsets cercanos sugieren repetibilidad del cero. Diferencias grandes obligan a
revisar estabilidad, mecánica, temperatura y procedimiento.

### Solución 15.3

El cálculo manual debe cumplir:

$$K = N / M$$

Las pequeñas diferencias pueden proceder del redondeo de impresión.

### Solución 15.4

No existe una única tabla correcta. Debe observarse dispersión y posible
histéresis mecánica. Una tendencia creciente o decreciente puede indicar deriva.

### Solución 15.5

- Normal: un evento.
- Mantenida: un evento.
- Muy breve: puede filtrarse.
- Durante tara: puede detectarse después o perderse.

### Solución 15.6

Idealmente se observarán transiciones cerca de 520/480 g y 1020/980 g. La
precisión física de la prueba dependerá del ruido y las masas disponibles.

### Solución 15.7

Debe aparecer el diagnóstico de no disponibilidad. La prueba diferencia la ruta
de error de una medida normal.

---

## 16. Arquitectura y crítica

### Solución 16.1

Ejemplos:

- Configuración de pines.
- Parámetros de medida.
- Objeto HX711.
- Tara.
- Comandos serie.
- Antirrebote.
- Temporización.
- Adquisición.
- Conversión.
- Estado de validez.
- Clasificación.
- Histéresis.
- Control de LED.
- Formato de texto.
- Coordinación.

### Solución 16.2

Pin, periodo de debounce, última lectura bruta, estado estable y marca temporal
del último cambio.

### Solución 16.3

Pines LED, umbrales, histéresis, enumeración, estado actual, actualización,
conversión a texto y escritura física.

### Solución 16.4

Pines HX711, número de muestras, factor, objeto `scale`, última medida, validez,
tara y actualización de medida.

### Solución 16.5

Reduce acoplamiento, ámbito del estado, carga cognitiva y alcance de cambios.
También facilita pruebas y sustitución de implementaciones.

### Solución 16.6

La aplicación llama directamente a métodos de `HX711` y comparte el objeto
concreto `scale`.

### Solución 16.7

| Limitación | Hito |
| --- | --- |
| Archivo monolítico | `v0.2` |
| Factor no persistente | `v0.3` |
| Sin `VERY_LOW` | `v0.4` |
| Dependencia Bogde | `v0.5` |
| Dependencia Arduino | `v0.6` hasta `v0.16` |
| Sin pruebas nativas | `v0.7` y siguientes |
| Tara insegura al arrancar | `v1.1` |

### Solución 16.8

Las capas tendrían coste antes de validar la hipótesis física. Si la mecánica o
la señal no funcionasen, habríamos construido mucha infraestructura para un
problema todavía incierto.

---

## 17. Autoevaluación final

No existe una respuesta textual única para las casillas.

Una señal útil de comprensión es poder enlazar varias capas en una explicación:

```text
La célula modifica una tensión diferencial. El HX711 la convierte a un código
firmado. Bogde obtiene el código mediante DOUT y PD_SCK. La tara guarda un
promedio como offset. get_units resta el offset y divide por cuentas/g. El
indicador usa el estado anterior para aplicar histéresis y activa un LED.
```

Si una parte solo puede repetirse de memoria, conviene volver a:

- Sección 4 para matemáticas.
- Secciones 6–12 para evolución.
- Sección 13 para la biblioteca.
- Sección 16 para histéresis.
- [`annotated-source/main.cpp`](annotated-source/main.cpp) para el recorrido
  completo.

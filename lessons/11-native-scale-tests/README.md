# Lección 11 — Pruebas nativas del módulo `scale`

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.9-avr-timebase
```

y:

```text
v0.10-native-scale-tests
```

La referencia anterior exacta es:

```text
5e461a096f310acb4b7dae5636bfafa94428d3fa
```

La primera modificación de la etapa es:

```text
b5125f5742355cafd4c2bdfc0301c69b8c0e1db8
```

La referencia final exacta es:

```text
fdc26ce742dd694af09dc766077a66881b859dfb
```

El tag anotado `v0.10-native-scale-tests` tiene como objeto:

```text
35bc81b1b55866478f0da9ff1cce4db3fcb29f99
```

y apunta al commit final indicado arriba.

La etapa se construye en seis commits:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `b5125f5` | Define la estrategia y la frontera de prueba |
| 2 | `b71b1b9` | Crea el entorno native y el fake del HX711 |
| 3 | `f892f04` | Cubre inicialización y factores de calibración |
| 4 | `b73c2dd` | Cubre tara, promedios y cuentas netas |
| 5 | `3878ef2` | Cubre conversión a gramos y rutas de error |
| 6 | `fdc26ce` | Registra arquitectura, cobertura y resultados |

El dato histórico más importante es que ninguno de estos commits modifica
`src/scale.cpp`, `src/scale.h` ni otro módulo de producción. La etapa añade:

```text
docs/native-scale-test-notes.md
test/test_scale/fake_hx711_driver.c
test/test_scale/fake_hx711_driver.h
test/test_scale/test_main.cpp
un entorno nuevo en platformio.ini
```

El comportamiento del Nano permanece igual. Lo que cambia es nuestra capacidad
para comprobar automáticamente el comportamiento que ya existía.

## Archivos de la lección

- `README.md`: explicación histórica, numérica y arquitectónica.
- `annotated-source/`: firmware, configuración y cinco suites de `v0.10`.
- `exercises.md`: 104 ejercicios graduados.
- `solutions.md`: 104 soluciones razonadas.

La fuente anotada contiene 44 archivos de código o configuración. Conserva las
directivas, declaraciones, sentencias y valores efectivos del tag; los
comentarios educativos pertenecen únicamente al repositorio de estudio.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Qué responsabilidad posee el módulo `scale`.
2. Por qué probar `scale` no equivale a volver a probar el protocolo HX711.
3. Qué unidad de producción se compila realmente.
4. Qué implementaciones quedan deliberadamente fuera del ejecutable.
5. Cómo el enlazador sustituye el driver real por un fake.
6. Qué significa que el fake respete la interfaz pública real.
7. Qué diferencia hay entre programar un estímulo y observar una llamada.
8. Por qué el fake actúa a la vez como stub y como spy.
9. Cómo se representa una secuencia de lecturas y estados.
10. Por qué la cola contiene el estado junto al valor bruto.
11. Para qué sirven los contadores preparado y consumido.
12. Qué detecta `sequence_exhausted`.
13. Por qué la cola tiene 256 posiciones y sus índices son `uint16_t`.
14. Cómo se aísla el estado del fake entre tests.
15. Por qué el estado `static` de `scale.cpp` requiere otra estrategia.
16. Qué comprueba la suite durante `scale_init()`.
17. Por qué un fallo temprano debe impedir llamadas posteriores.
18. Cuándo se reinician offset y factor y cuándo deben conservarse.
19. Por qué un factor de calibración negativo es válido.
20. Cómo se tratan `+0.0`, `-0.0`, NaN e infinito.
21. Qué implica usar un límite estricto de `0.000001F`.
22. Cómo se prueba una tara de 20 muestras.
23. Por qué el nuevo offset solo se publica después de completar el promedio.
24. Cómo se verifican fallos en la primera, una intermedia y la última lectura.
25. Cómo se calcula una cuenta neta.
26. Cómo trunca C++ una división entera con resultado negativo.
27. Por qué `int32_t raw_sum` no desborda dentro del dominio permitido.
28. Cómo se convierte de cuentas netas a gramos.
29. Cómo interactúan el signo del factor y el signo de las cuentas.
30. Qué demuestra un valor centinela en un parámetro de salida.
31. Por qué los `float` se comparan con tolerancia.
32. Qué papel desempeñan `setUp()`, helpers y `RUN_TEST()`.
33. Cómo interoperan el test C++, el fake C y las cabeceras compartidas.
34. Qué demuestran los 88 tests y qué queda fuera de su alcance.

---

## 2. Qué se prueba exactamente

### 2.1 La capa de `scale`

`scale.cpp` no controla directamente GPIO ni genera pulsos. Su trabajo es dar
significado de balanza a las operaciones del driver:

```text
driver HX711                  scale
--------------------------    ------------------------------
inicializar dispositivo       preparar el sistema de medida
esperar disponibilidad        decidir si el arranque es válido
entregar cuentas brutas       promediar muestras
informar un error             conservar estado si algo falla
                               aplicar tara
                               validar factor
                               convertir cuentas a gramos
```

El módulo mantiene tres variables privadas:

```cpp
static hx711_t hx711_device;
static int32_t tare_offset = 0;
static float current_calibration_factor = 1.0F;
```

La primera representa el dispositivo utilizado para hablar con el driver. Las
otras dos forman el estado matemático de la balanza.

### 2.2 La pregunta de cada suite

La suite `native_hx711` de la Lección 08 pregunta:

```text
si DOUT y el reloj simulado se comportan así,
¿el driver reconstruye bien los 24 bits y los pulsos?
```

La nueva suite `native_scale` pregunta:

```text
si el driver entrega estas lecturas o este error,
¿scale calcula el resultado correcto y conserva su estado?
```

Son dos unidades y dos fronteras distintas. Repetir dentro de `native_scale`
la simulación de pulsos, signo de 24 bits o regiones críticas aumentaría el
acoplamiento sin mejorar la comprobación de la aritmética de la balanza.

---

## 3. La frontera de sustitución

El ejecutable de prueba contiene:

```text
test_main.cpp
    |
    v
scale.cpp real
    |
    v
hx711_driver.h real
    |
    v
fake_hx711_driver.c
```

Y excluye:

```text
hx711_driver.c
hx711_platform.c
hal_gpio_avr.c
hal_time_avr.c
aplicación Arduino
```

`scale.cpp` fue diseñado contra funciones públicas como:

```c
hx711_init()
hx711_wait_ready()
hx711_is_ready()
hx711_read_raw()
```

Al compilar, el fichero objeto de `scale.cpp` contiene referencias todavía no
resueltas a esos símbolos. El fake define símbolos con los mismos nombres,
tipos y linkage. El enlazador los conecta sin que `scale.cpp` sepa si debajo
hay un driver físico o memoria controlada por el test.

No se emplean:

```text
#ifdef UNIT_TEST
inyecciones dentro de scale.cpp
una API especial de pruebas
copias alternativas del algoritmo de producción
```

La misma costura que reduce el acoplamiento en producción permite sustituir la
dependencia durante las pruebas.

---

## 4. El entorno `native_scale`

La configuración añadida es:

```ini
[env:native_scale]
platform = native
test_framework = unity

test_filter = test_scale
test_build_src = yes

build_src_filter =
    -<*>
    +<scale.cpp>

build_flags =
    -Isrc
```

Cada línea resuelve una parte distinta:

| Opción | Función |
| --- | --- |
| `platform = native` | Genera un programa para el ordenador anfitrión |
| `test_framework = unity` | Incorpora el framework de aserciones |
| `test_filter = test_scale` | Selecciona solo este directorio de tests |
| `test_build_src = yes` | Autoriza a compilar una unidad de `src/` |
| `-<*>` | Excluye inicialmente todo el firmware |
| `+<scale.cpp>` | Recupera únicamente la unidad probada |
| `-Isrc` | Añade las cabeceras locales a la búsqueda |

El filtro no significa «compila `scale.cpp` sin dependencias». Significa
«compila `scale.cpp` y deja que los ficheros del test satisfagan las
dependencias de símbolos que necesita».

El entorno de producto sigue siendo `nanoatmega328new`. Añadir una sección al
INI no introduce el fake en el Nano porque cada entorno construye un producto
de enlazado independiente.

---

## 5. Anatomía del fake HX711

### 5.1 Respuestas simples

Tres variables controlan operaciones que no necesitan una secuencia:

```c
static hx711_status_t init_status = HX711_STATUS_OK;
static hx711_status_t wait_ready_status = HX711_STATUS_OK;
static bool ready_state = true;
```

El test puede preparar, por ejemplo:

```c
fake_hx711_driver_set_wait_ready_status(
    HX711_STATUS_TIMEOUT
);
```

La próxima llamada de producción a `hx711_wait_ready()` devolverá exactamente
ese estado, sin consumir tiempo real.

### 5.2 Respuestas secuenciales

Cada lectura preparada se representa con:

```c
typedef struct
{
    hx711_status_t status;
    int32_t raw_value;
} fake_hx711_reading_t;
```

Guardar juntos estado y valor permite describir:

```text
lectura 0 → OK, 1200
lectura 1 → OK, -800
lectura 2 → TIMEOUT, valor irrelevante
lectura 3 → OK, 9999
```

Eso es más expresivo que mantener una lista de valores y otra de errores cuyos
índices podrían desincronizarse.

### 5.3 Preparar frente a consumir

El fake mantiene:

```c
prepared_reading_count
consumed_reading_count
sequence_exhausted
```

`fake_hx711_driver_push_reading()` escribe en la posición preparada y aumenta
el primer contador. `hx711_read_raw()` lee la posición consumida y aumenta el
segundo.

Por tanto podemos distinguir:

```text
se prepararon 10 y se consumieron 8
→ el algoritmo se detuvo antes de terminar

se prepararon 8 y se intentó una novena
→ sequence_exhausted pasa a true
```

El número de valores consumidos y el número de llamadas coinciden en el fake
actual, pero representan conceptos diferentes: uno pertenece a la cola y otro
al registro de colaboración.

### 5.4 Capacidad de 256

La API de `scale_read_net_counts()` recibe un `uint8_t samples`. Su máximo es:

```text
UINT8_MAX = 255
```

El fake reserva 256 posiciones:

```c
#define FAKE_HX711_MAX_READINGS 256U
```

Los contadores son `uint16_t`, porque un `uint8_t` no puede representar el
valor 256 necesario para detectar que la cola está llena. El hueco adicional
no amplía la API de producción; simplifica el límite interno del fake.

---

## 6. Stub, fake y spy en una misma pieza

Las categorías de dobles describen papeles, no clases obligatoriamente
excluyentes.

El fichero cumple varios:

- Es un **stub** cuando `hx711_power_down()` devuelve siempre OK.
- Es un **fake** cuando mantiene una cola y estado suficiente para comportarse.
- Es un **spy** cuando registra llamadas, pines y timeout.

No verifica automáticamente expectativas como haría un mock estricto. El test
consulta después los datos:

```cpp
TEST_ASSERT_EQUAL_UINT32(
    1U,
    fake_hx711_driver_get_wait_ready_call_count()
);
```

Esta separación mantiene visible el patrón Arrange-Act-Assert:

```text
Arrange → configurar fake
Act     → llamar a scale
Assert  → comprobar salida, estado y colaboración
```

---

## 7. Estado compartido e aislamiento

### 7.1 El fake sí se reinicia desde `setUp()`

Unity llama antes de cada caso a:

```cpp
void setUp(void)
{
    fake_hx711_driver_reset();
}
```

Así vuelven a sus valores iniciales la cola, sus contadores, las respuestas
configuradas y los argumentos registrados.

### 7.2 `scale.cpp` conserva sus variables `static`

`setUp()` no puede acceder directamente a:

```cpp
tare_offset
current_calibration_factor
hx711_device
```

Su linkage interno es parte del encapsulamiento. Además, las variables viven
durante todo el proceso, no se recrean para cada función de test.

Por eso los casos llaman a `scale_init()` o a helpers que establecen un estado
conocido mediante la API pública. No se exponen setters de test ni se elimina
`static` solo para facilitar una aserción.

### 7.3 Dos resets con significados distintos

```text
fake_hx711_driver_reset()
→ limpia la dependencia simulada

scale_init() correcto
→ reinicia el estado real de scale a offset 0 y factor 1.0
```

No son intercambiables. De hecho, un test de inicialización fallida necesita
reiniciar y configurar el fake sin borrar el estado previo de `scale`.

---

## 8. Helpers de la suite

La suite introduce funciones privadas para expresar intenciones repetidas:

| Helper | Intención |
| --- | --- |
| `push_constant_readings()` | Preparar N lecturas correctas iguales |
| `establish_non_default_scale_state()` | Crear offset y factor no iniciales |
| `assert_calibration_factor_is()` | Comparar el factor con tolerancia |
| `establish_tare_offset()` | Inicializar y completar una tara conocida |
| `push_successful_readings_before_error()` | Situar un error tras N éxitos |
| `assert_net_count_output_unchanged_after_failure()` | Verificar un centinela |
| `assert_weight_is()` | Leer y comparar una masa correcta |

Un helper útil oculta repetición mecánica, pero no el comportamiento que el
nombre del test pretende demostrar. Por ejemplo, los casos de fallo siguen
mostrando dónde se coloca el error y cuántas lecturas deben consumirse.

Los helpers contienen aserciones propias. Si preparar 255 lecturas superase la
cola, el test fallaría durante Arrange en vez de continuar con un escenario
incompleto.

---

## 9. Inicialización del módulo

`scale_init()` ejecuta esta secuencia:

```text
1. hx711_init(device, DOUT, SCK)
2. si falla, devolver false
3. hx711_wait_ready(device, 2000 ms)
4. si falla, devolver false
5. tare_offset = 0
6. current_calibration_factor = 1.0F
7. devolver true
```

La suite comprueba tanto resultados como interacciones:

- Se usan `LOADCELL_DOUT_PIN` y `LOADCELL_SCK_PIN`.
- `hx711_init()` recibe una llamada.
- La espera recibe exactamente 2000 ms.
- Un fallo de init evita llamar a wait-ready.
- Un timeout devuelve `false`.
- Una reinicialización correcta borra offset y factor anteriores.
- Una inicialización incompleta conserva ambos valores anteriores.

El contador de llamadas distingue dos implementaciones que devolverían el
mismo booleano:

```text
correcta: init falla → retornar inmediatamente
incorrecta: init falla → esperar igualmente dos segundos
```

Solo la primera respeta la secuencia y evita una operación carente de sentido.

---

## 10. Actualización transaccional del estado

La palabra «transaccional» aquí no implica una base de datos. Describe una
política sencilla:

```text
o se completa la operación y se publica el nuevo estado,
o se conserva íntegramente el estado anterior
```

### 10.1 Inicialización

Offset y factor se reinician después de que `hx711_init()` y
`hx711_wait_ready()` hayan terminado correctamente. Un error anterior no
alcanza las asignaciones.

### 10.2 Factor

La función valida primero el parámetro y solo después asigna:

```cpp
if (invalid)
{
    return false;
}

current_calibration_factor = calibration_factor;
```

### 10.3 Tara

La tara calcula en una variable local:

```cpp
int32_t new_tare_offset = 0;
```

Solo si todas las muestras se leen y promedian se copia a `tare_offset`.

### 10.4 Parámetros de salida

`scale_read_net_counts()` y `scale_read_weight()` escriben en el puntero del
llamador únicamente en la ruta correcta. Un error no publica un promedio
parcial ni un valor construido con datos incompletos.

Las pruebas de preservación convierten esta intención en una propiedad
ejecutable.

---

## 11. Factores de calibración

El modelo utilizado por el firmware es:

```text
peso en gramos = cuentas netas / factor de calibración
```

El factor tiene unidades:

```text
cuentas / gramo
```

### 11.1 El signo puede ser negativo

Intercambiar `A+` y `A-`, cambiar la orientación mecánica o invertir la
dirección de la fuerza cambia el signo de las cuentas. Un factor negativo puede
compensarlo sin que la magnitud física calculada sea incorrecta.

Por eso se aceptan:

```text
45.5
-45.5
1.0
-1.0
```

Rechazar todos los factores negativos confundiría orientación con invalidez.

### 11.2 Valores rechazados

La condición real es:

```cpp
isnan(factor) ||
isinf(factor) ||
fabsf(factor) < 0.000001F
```

Esto rechaza:

- `+0.0F` y `-0.0F`.
- NaN.
- Infinito positivo y negativo.
- Magnitudes positivas o negativas inferiores a `0.000001F`.

Los valores exactamente iguales a `+0.000001F` y `-0.000001F` se aceptan,
porque el operador es `<`, no `<=`.

### 11.3 Por qué comprobar NaN explícitamente

NaN no se comporta como un número ordenado. Comparaciones como:

```text
NaN < límite
NaN > límite
NaN == límite
```

resultan falsas. Confiar solo en `fabsf(factor) < límite` dejaría escapar NaN.

### 11.4 Por qué no comparar `float` con igualdad

Unity usa:

```cpp
TEST_ASSERT_FLOAT_WITHIN(tolerance, expected, actual)
```

Muchos valores decimales no tienen representación binaria exacta. La tolerancia
expresa el error aceptable de la comparación, no una incertidumbre física de la
célula de carga.

---

## 12. Tara: veinte lecturas como una operación

`TARE_SAMPLES` vale 20. Una tara correcta debe:

1. Solicitar 20 lecturas.
2. Sumar valores con signo.
3. Dividir la suma entre 20 mediante aritmética entera.
4. Publicar el promedio como nuevo offset.

El caso con parejas `1200` y `-800` produce:

```text
10 × 1200 + 10 × (-800) = 4000
4000 / 20 = 200 cuentas
```

Además del resultado, el test comprueba:

```text
llamadas a read_raw = 20
lecturas consumidas = 20
secuencia agotada indebidamente = false
```

Una sola aserción sobre `scale_get_offset()` no descubriría que la
implementación leyó de más o ignoró parte de las muestras por casualidad.

### 12.1 El límite de una API `void`

`scale_tare()` no devuelve un estado. Si falla una lectura, el llamador no
recibe directamente `false` ni un código de error.

La suite histórica puede observar el fallo mediante:

- Conservación del offset anterior.
- Número de llamadas.
- Número de respuestas consumidas.

Eso prueba el comportamiento actual, pero también revela una limitación de
diseño: en una evolución futura podría ser útil que la tara comunicase éxito o
error explícitamente.

---

## 13. Fallos en primera, intermedia y última muestra

Una función que lee varias muestras puede contener errores de borde aunque
maneje bien un fallo genérico. Por eso se prueban tres posiciones.

### 13.1 Primera muestra

```text
TIMEOUT, OK, OK...
```

Debe realizar una sola llamada y conservar el estado. Demuestra que no continúa
después del primer fallo.

### 13.2 Muestra intermedia

```text
7 correctas, TIMEOUT, 3 correctas preparadas después
```

Debe consumir exactamente ocho entradas. Las tres posteriores permanecen en
la cola y prueban el cortocircuito.

### 13.3 Última muestra

```text
19 correctas, TIMEOUT
```

Debe rechazar toda la operación aunque casi todas las lecturas sean válidas. Un
promedio de 19 valores no cumple la petición de 20.

Probar las tres posiciones descubre errores de tipo:

```text
off-by-one
publicación antes de completar el bucle
continuación tras error
tratamiento especial incorrecto de la última iteración
```

---

## 14. Lectura de cuentas netas

La operación pública calcula:

```text
promedio bruto = suma de lecturas / número de muestras
cuentas netas  = promedio bruto - offset de tara
```

Ejemplo sencillo:

```text
offset = 1000
lectura bruta = 1250
promedio = 1250
neto = 250 cuentas
```

La función rechaza antes de leer:

```text
net_counts == NULL
samples == 0
```

Los tests comprueban que una entrada inválida produce cero llamadas al driver.
Esto importa porque validar tarde podría consumir una conversión aunque no
exista un lugar válido donde entregar el resultado.

---

## 15. División entera y truncamiento hacia cero

`raw_sum` y `samples` se convierten para realizar división entera:

```cpp
raw_sum / (int32_t)samples
```

En C++ moderno, la división entera con signo trunca hacia cero. Para:

```text
lecturas = -9, -8, -7, -6
suma = -30
-30 / 4 = -7
```

El resultado matemático exacto sería `-7.5`, pero el entero almacenado es `-7`,
no `-8`. Con una tara de `-100`:

```text
neto = -7 - (-100) = 93
```

Esta diferencia de una cuenta puede ser pequeña físicamente, pero el test debe
describir el algoritmo real. Si el diseño quisiera redondeo al entero más
cercano, tendría que implementarlo explícitamente.

---

## 16. Demostración del rango del acumulador

El HX711 entrega un valor con signo de 24 bits:

```text
mínimo = -8 388 608
máximo =  8 388 607
```

El mayor número de muestras aceptado es 255. Los extremos de la suma son:

```text
 8 388 607 × 255 =  2 139 094 785
-8 388 608 × 255 = -2 139 095 040
```

Un `int32_t` representa:

```text
INT32_MIN = -2 147 483 648
INT32_MAX =  2 147 483 647
```

Ambos productos caben, aunque con un margen pequeño:

```text
margen positivo = 8 388 862
margen negativo = 8 388 608
```

Por tanto `int32_t raw_sum` es suficiente para todas las combinaciones válidas
de esta API y de este ADC. No sería una conclusión universal si:

- `samples` pudiera superar 255.
- El ADC entregase más de 24 bits significativos.
- Se sumasen valores transformados de mayor rango.

La suite carga 255 copias de cada extremo y ejecuta el promedio real. El
razonamiento matemático demuestra por qué debe funcionar; el test comprueba que
la implementación concreta lo hace.

---

## 17. Conversión de cuentas a gramos

`scale_read_weight()` sigue esta secuencia:

```text
validar puntero de salida
→ consultar is_ready
→ promediar WEIGHT_SAMPLES
→ restar tara
→ dividir por el factor
→ escribir el resultado
```

El ejemplo principal de la suite usa:

```text
offset = -170 000 cuentas
bruto  = -100 000 cuentas
neto   = 70 000 cuentas
factor = 46.5 cuentas/g
masa   = 70 000 / 46.5 ≈ 1505.376 g
```

El test compara con tolerancia `0.001F`, suficiente para observar la conversión
sin exigir igualdad binaria exacta.

### 17.1 Dos fuentes de signo

Con neto positivo y factor negativo:

```text
+455 / -45.5 = -10 g
```

Con neto negativo y factor positivo:

```text
-455 / +45.5 = -10 g
```

Los dos casos producen la misma masa, pero ejercitan ramas conceptuales
distintas. Uno comprueba que el factor negativo aceptado se usa; el otro, que
la resta de tara conserva cuentas netas negativas.

---

## 18. Parámetros de salida y valores centinela

Las funciones usan punteros de salida porque el booleano comunica éxito o
fracaso:

```cpp
bool scale_read_weight(float *weight_grams);
```

Un test prepara:

```cpp
const float sentinel = 321.75F;
float weight_grams = sentinel;
```

Después fuerza un fallo y exige que `weight_grams` siga valiendo lo mismo. El
centinela permite detectar una escritura indebida que un valor inicial cero
podría ocultar.

Esta propiedad es importante para el llamador:

```text
true  → el dato de salida es nuevo y válido
false → el dato anterior no fue alterado
```

La interfaz no promete que todos los diseños con parámetros de salida deban
preservarlos al fallar; la suite convierte en contrato el comportamiento que
esta implementación sí mantiene.

---

## 19. Orden de validación y cortocircuitos

Varias pruebas no solo comprueban el resultado, sino el orden de las guardas.

### 19.1 Puntero nulo de peso

Debe devolver `false` antes de `hx711_is_ready()`. No tiene sentido consultar
el ADC si no puede entregar el valor.

### 19.2 ADC no disponible

Debe consultar readiness una vez y no llamar a `hx711_read_raw()`.

### 19.3 Error después de readiness

Debe registrar una consulta correcta y una lectura fallida, conservar el
centinela y devolver `false`.

### 19.4 Init fallida

Debe evitar `hx711_wait_ready()`. Esperar un dispositivo cuya inicialización no
fue válida mezclaría errores y podría bloquear innecesariamente.

Las aserciones de «cero llamadas» son pruebas positivas de una propiedad:
demuestran que se respetó un límite de trabajo y efectos laterales.

---

## 20. Getters sin romper encapsulación

La suite consulta:

```cpp
scale_get_offset()
scale_get_calibration_factor()
```

No accede a las variables privadas por trucos del preprocesador ni incluye
`scale.cpp` directamente dentro del test. Los getters ya pertenecen a la API de
producción y permiten observar el estado que la aplicación también utiliza.

Esto se mantiene más cerca de una prueba de caja negra:

```text
entrada por API pública
→ comportamiento interno desconocido para el test
→ observación por API pública y dependencia fake
```

Los contadores del fake sí revelan colaboración interna. Por eso la suite no es
una caja negra pura; verifica contrato externo y protocolo entre módulos.

---

## 21. C y C++ dentro del mismo ejecutable

Los archivos se compilan en lenguajes diferentes:

```text
scale.cpp          → C++
test_main.cpp      → C++
fake_hx711_driver.c → C
```

La cabecera de control del fake envuelve sus declaraciones:

```c
#ifdef __cplusplus
extern "C" {
#endif

/* declaraciones */

#ifdef __cplusplus
}
#endif
```

Cuando la incluye C++, `extern "C"` evita el name mangling C++ y hace que los
nombres enlazables coincidan con las definiciones compiladas como C.

`hx711_driver.h` ya aplica el mismo patrón a la API real. Por ello el fake puede
implementar `hx711_init()` y compañía en C y satisfacer las llamadas emitidas
por `scale.cpp`.

`extern "C"` no convierte C++ en C ni cambia la representación de todos los
tipos. Especifica principalmente el linkage de las funciones declaradas.

---

## 22. Diferencias entre PC y AVR

Un test native ejecuta la semántica del host. Debemos vigilar diferencias:

| Aspecto | ATmega328P | Host típico de 64 bits |
| --- | --- | --- |
| CPU | 8 bits | 64 bits |
| `long` | 32 bits | Frecuentemente 64 bits |
| `int` | 16 bits | Frecuentemente 32 bits |
| `int32_t` | 32 bits | 32 bits |
| `uint8_t` | 8 bits | 8 bits |
| Acceso a hardware | Registros reales | No existe |

La lógica crítica usa tipos de ancho fijo para lecturas y acumulador. El getter
convierte `int32_t` a `long`; todos los valores posibles caben tanto en AVR como
en el host utilizado.

Los tests no demuestran atomicidad AVR, tamaño de instrucciones ni uso de
registros. Esas propiedades requieren compilación cruzada, revisión del backend
o prueba física.

---

## 23. Los 32 casos de `native_scale`

La cobertura se agrupa así:

| Grupo | Casos | Propiedades principales |
| --- | ---: | --- |
| Inicialización | 6 | Pines, timeout, reset y preservación |
| Factor | 6 | Signo, cero, no finitos y límite |
| Tara | 5 | Promedio, fallos posicionales y repetición |
| Cuentas netas | 9 | Argumentos, resta, truncamiento, errores y rango |
| Peso | 6 | Guardas, readiness, conversión, signo y error |
| **Total** | **32** | **0 fallos en el hito** |

Los getters se ejercitan dentro de varios grupos en vez de tener únicamente
casos triviales aislados. La preservación de estado aparece repetida porque
cada operación puede fallar en una frontera distinta.

Una cuenta de tests no mide por sí sola la calidad. Los 32 son valiosos porque
cubren particiones y límites concretos, no porque 32 sea un número grande.

---

## 24. Regresión nativa completa

Al terminar `v0.10`, las suites son:

| Entorno | Tests |
| --- | ---: |
| `native_button` | 10 |
| `native_hx711` | 18 |
| `native_level_indicator` | 14 |
| `native_operation_indicator` | 14 |
| `native_scale` | 32 |
| **Total** | **88** |

El hito registra:

```text
88 ejecutados
88 superados
0 fallos
0 ignorados
```

Ejecutar también las 56 pruebas anteriores comprueba que la configuración
añadida y los nuevos ficheros no interfieren con los entornos existentes.

El build del Nano continúa siendo otra validación necesaria. Los tests native
pueden pasar aunque se haya introducido una incompatibilidad de AVR o una
selección incorrecta de backend en el entorno de producto.

---

## 25. Qué demuestra este hito

Los tests aportan evidencia reproducible de que, bajo la interfaz simulada:

- `scale` usa los pines y el timeout previstos.
- Los fallos de inicialización se propagan correctamente.
- El estado solo se reinicia tras inicialización completa.
- Los factores válidos e inválidos se clasifican como define el código.
- La tara usa 20 muestras y conserva el offset ante error.
- Las cuentas netas restan la tara después del promedio.
- El bucle se detiene en el primer error.
- El acumulador cubre todo el dominio HX711 × `uint8_t`.
- La conversión a gramos respeta magnitud y signo.
- Los parámetros de salida no se sobrescriben al fallar.

La palabra clave es «bajo la interfaz simulada». El fake permite controlar la
entrada perfectamente; no demuestra que el mundo físico produzca esas entradas
correctamente.

---

## 26. Qué no demuestra

La suite no valida:

- Exactitud de la célula de carga.
- Rigidez o alineación del montaje.
- Excitación del puente.
- Ruido, deriva térmica o EMI.
- Comunicación eléctrica con un HX711 real.
- Temporización de `PD_SCK`.
- Registros GPIO o Timer1.
- EEPROM y persistencia.
- Flujo interactivo completo de calibración.
- Serial y mensajes al usuario.
- Integración de todos los módulos en el Nano.

Tampoco prueba que el fake sea una reproducción perfecta del driver real. Si
la interfaz se interpreta de manera equivocada en ambos lados, los tests pueden
ser verdes y el sistema físico fallar.

Por eso el proyecto mantiene tres planos:

```text
tests native
→ lógica rápida y determinista

build AVR
→ compatibilidad de toolchain y target

validación física
→ electrónica, temporización e integración real
```

---

## 27. Coste de memoria en el Nano

La etapa añade bastante código de test en el repositorio, pero ese código no
forma parte del ejecutable `nanoatmega328new`.

El entorno del Nano no incluye `test/test_scale/`, y `scale.cpp` no cambia. Por
tanto se conservan los valores documentados para `v0.9`:

```text
SRAM estática: 748 bytes
Flash:         12 620 bytes
```

No debe confundirse:

```text
tamaño del repositorio
≠ tamaño del firmware
≠ memoria ocupada durante un test native
```

El fake reserva una cola de 256 estructuras en la RAM del PC. Esa reserva no
consume SRAM del ATmega328P.

---

## 28. Evolución commit a commit

### 28.1 `b5125f5` — Diseñar antes de implementar

Documenta responsabilidades, frontera, casos, no objetivos y definición de
terminado. La estrategia decide explícitamente no repetir el protocolo HX711.

### 28.2 `b71b1b9` — Crear la infraestructura mínima

Añade el entorno `native_scale`, el fake, su cabecera y la base de Unity. Desde
este punto existe un ejecutable separado que enlaza `scale.cpp` real.

### 28.3 `f892f04` — Inicialización y factor

Amplía la suite con éxito, fallos, preservación de estado, signos, cero, NaN,
infinito y frontera de magnitud.

### 28.4 `b73c2dd` — Tara y cuentas netas

Introduce los escenarios más extensos: 20 muestras, errores posicionales,
repetición, truncamiento entero, centinelas y extremos de 24 bits con 255
muestras.

### 28.5 `3878ef2` — Peso y errores

Cierra el recorrido público con readiness, conversión, signos, puntero nulo y
error de lectura posterior a disponibilidad.

### 28.6 `fdc26ce` — Registrar evidencia

Actualiza la documentación con arquitectura final, 32/32 casos, regresión
88/88 y build del Nano. La documentación distingue lo cubierto de lo que sigue
requiriendo hardware.

---

## 29. Errores frecuentes de comprensión

### 29.1 «Se prueba una copia de `scale.cpp`»

No. Se compila la unidad real del tag. La copia anotada sirve para estudiar y
validar equivalencia, pero la arquitectura histórica usa `src/scale.cpp`.

### 29.2 «El fake prueba el HX711»

El fake no se prueba como dispositivo. Es una herramienta para estimular
`scale`. El driver real tiene su propia suite.

### 29.3 «`setUp()` reinicia todo el programa»

No reinicia el proceso ni las variables privadas de `scale`. Solo llama al
reset explícito del fake.

### 29.4 «Un factor negativo siempre está mal»

El signo depende del cableado y la orientación. Lo inválido es un divisor cero,
no finito o de magnitud demasiado pequeña según la política actual.

### 29.5 «El promedio de -30/4 es -8»

Eso sería redondear hacia menos infinito. La división entera de C++ trunca hacia
cero y produce `-7`.

### 29.6 «Si 255 valores caben por separado, la suma también»

No es una regla general. Aquí se demuestra con los productos extremos y los
límites de `int32_t`.

### 29.7 «88 tests prueban el producto completo»

Prueban cinco unidades y sus contratos simulados. No prueban mecánica,
electrónica ni integración total.

### 29.8 «El código de test aumenta la flash del Nano»

No en esta configuración. Pertenece a ejecutables native separados.

---

## 30. Diagnóstico razonado de fallos

### 30.1 Falla el número de llamadas a wait-ready

Revisar:

1. Estado programado para `hx711_init()`.
2. Retorno temprano de `scale_init()`.
3. Reset del contador del fake.
4. Si el test preparó estado anterior mediante otra inicialización.

### 30.2 El offset cambia tras una tara fallida

Revisar si `tare_offset` se asigna dentro del bucle o antes de confirmar el
promedio completo. El nuevo valor debe permanecer local hasta el éxito.

### 30.3 Se consumen lecturas después del error

Revisar el `return false` de `scale_read_average_raw()`. También comprobar que
el fake coloca el error en el índice esperado y que el contador empieza en
cero.

### 30.4 Falla la frontera `0.000001F`

Revisar `<` frente a `<=`, el uso de `fabsf()` y el tipo del literal. La prueba
histórica exige aceptar exactamente la frontera.

### 30.5 Falla solo una comparación de peso

Recalcular primero neto y factor con unidades. Después revisar tolerancia y
posible truncamiento anterior. No aumentar la tolerancia sin entender la causa.

### 30.6 Falla el límite de 255 lecturas

Revisar capacidad de la cola, tipos de los contadores y desbordamiento del
índice. Un bucle `uint8_t` con condición inadecuada puede volver de 255 a cero.

### 30.7 Native pasa y Nano no compila

Buscar diferencias de tipos, cabeceras disponibles, C frente a C++, backend
seleccionado y recursos AVR. Un ejecutable host no sustituye al build cruzado.

---

## 31. Alternativas de diseño

### 31.1 Inyectar una tabla de punteros a función

`scale` podría recibir un objeto de dependencias con callbacks. Haría explícita
la sustitución en runtime, pero ampliaría el estado y la API para una necesidad
que el enlazado ya resuelve de forma sencilla.

### 31.2 Usar clases e interfaces virtuales

Una clase `IHx711` permitiría mocks orientados a objetos. También introduciría
herencia, virtual dispatch y una arquitectura ajena al estilo C/C++ procedural
elegido para este firmware pequeño.

### 31.3 Incluir `scale.cpp` directamente en el test

Permitirá acceder a detalles internos, pero dejaría de probar la misma frontera
de compilación y aumentaría el riesgo de definiciones duplicadas. No se usa.

### 31.4 Añadir getters solo para tests

Rompería encapsulación y ensancharía la API de producto. Los getters existentes
y el comportamiento observable son suficientes.

### 31.5 Simular el protocolo eléctrico otra vez

Duplicaría `native_hx711` y haría más frágil la suite de `scale`. Sustituir el
driver completo mantiene una responsabilidad por suite.

### 31.6 Hacer que `scale_tare()` devuelva `bool`

Mejoraría la comunicación de errores al llamador. Sería un cambio legítimo de
diseño futuro, pero queda fuera de esta etapa porque `v0.10` añade cobertura sin
cambiar comportamiento ni API.

---

## 32. Cómo estudiar la fuente anotada

Un orden útil es:

1. Leer `scale.h` para identificar el contrato público.
2. Leer `scale.cpp` y localizar estado privado y helper de promedio.
3. Leer el bloque `native_scale` de `platformio.ini`.
4. Leer `fake_hx711_driver.h` separando control y observación.
5. Leer `fake_hx711_driver.c` siguiendo prepare/consume.
6. Leer los helpers de `test_main.cpp`.
7. Recorrer los 32 casos por grupos, no solo en orden de archivo.
8. Comparar después con `native_hx711` para ver el cambio de frontera.

En cada test conviene escribir al margen:

```text
estado inicial de scale
estado programado del fake
operación ejecutada
salida esperada
estado que debe conservarse
llamadas que deben ocurrir
llamadas que no deben ocurrir
```

---

## 33. Prácticas recomendadas

### Práctica A — Reconstruir una tara

Sin ejecutar código, prepara 20 lecturas cuyo promedio entero sea `-250`.
Escribe la suma, el promedio, las entradas del fake y las aserciones mínimas.

### Práctica B — Insertar un error

Prepara cinco lecturas solicitadas con un timeout en la tercera. Predice:

```text
read_raw_call_count
consumed_reading_count
valor del parámetro de salida
sequence_exhausted
```

### Práctica C — Demostrar otro rango

Supón un ADC con signo de 25 bits y 255 muestras. Calcula si `int32_t` seguiría
siendo suficiente. No cambies el código hasta justificar el tipo necesario.

### Práctica D — Diseñar un caso que falta

Propón una prueba para una hipotética API `bool scale_tare(void)`. Separa qué
podría observarse directamente y qué spies seguirían siendo útiles.

### Práctica E — Cambiar de frontera

Dibuja los ejecutables `native_hx711` y `native_scale`. Marca en cada uno qué
fichero es real, qué pieza es fake y qué hardware desaparece.

---

## 34. Criterio de terminado histórico

La etapa se considera completada porque:

- Existe una estrategia escrita antes de implementar.
- `native_scale` compila únicamente `scale.cpp` como unidad de producción.
- El fake implementa la API pública del driver.
- Se pueden programar readiness, estados y secuencias.
- Se registran argumentos, llamadas y consumo.
- Inicialización y preservación de estado están cubiertas.
- Factores válidos, inválidos y límites están cubiertos.
- Tara, promedios, truncamiento y errores están cubiertos.
- El rango completo HX711 × `uint8_t` está justificado y probado.
- Conversión a gramos, signos y centinelas están cubiertos.
- Los 32 tests nuevos pasan.
- Los 56 tests anteriores siguen pasando.
- El total es 88/88.
- El firmware del Nano continúa compilando.
- No se modifica comportamiento de producción.

---

## 35. Relación con la siguiente lección

`v0.10` refuerza la capa de medida antes de continuar sustituyendo dependencias
de Arduino. La siguiente etapa comienza en:

```text
269c4d7 — docs: define calibration storage HAL strategy
```

y termina en:

```text
v0.11-calibration-storage-hal
```

La Lección 12 estudiará cómo separar dos problemas que en `v0.10` siguen
mezclados en `calibration_storage.cpp`:

```text
qué bytes forman un registro de calibración
```

y:

```text
cómo se leen y escriben esos bytes en una plataforma concreta
```

El patrón será familiar:

```text
crear una frontera estable
→ conservar comportamiento
→ añadir dobles y pruebas
→ preparar un backend AVR directo posterior
```

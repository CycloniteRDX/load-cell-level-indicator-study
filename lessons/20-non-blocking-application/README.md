# Lección 20 — Aplicación cooperativa no bloqueante

## 1. Objetivo

Esta lección estudia cómo `v1.2-non-blocking-application` transforma las
operaciones largas de `v1.1` en una máquina de estados cooperativa sin cambiar
la política segura de tara y persistencia que ya estaba validada.

La transformación esencial es:

```text
v1.1
una llamada → esperar y leer 20 conversiones → retornar unos 2 s después

v1.2
iniciar operación → guardar progreso → retornar
cada app_update() → procesar entradas → leer 0 o 1 conversión → retornar
```

Al terminar deberías poder:

- definir qué significa «no bloqueante» en un superloop bare-metal;
- distinguir latencia de respuesta, duración total y tiempo de CPU;
- explicar por qué una operación larga necesita conservar estado entre llamadas;
- seguir los once estados de `app_state_t` y sus transiciones;
- distinguir el estado global de `app` del estado local del recolector de `scale`;
- demostrar por qué cada actualización lee como máximo una conversión HX711;
- explicar los timeouts totales y su comportamiento ante rollover;
- reconstruir tara y calibración como transacciones persistentes;
- justificar la prioridad de cancelación sobre la siguiente muestra;
- explicar la política de UART y botones en cada estado ocupado;
- entender el fallo sutil de supresión durante debounce;
- interpretar la nueva suite integral de 48 tests de `app`;
- separar lo demostrado por tests nativos, builds y validación física.

---

## 2. Referencias históricas

Punto de partida estable:

```text
v1.1-safe-startup-tare
79e47a6 — Merge branch 'feature/safe-startup-tare'
```

Commit documental posterior en `main`:

```text
1c42e7e — docs: synchronize roadmap and validation status
```

Rama funcional:

```text
feature/non-blocking-application
```

Punta de la rama validada:

```text
f802bdf — docs: finalize v1.2 release documentation
```

Merge y tag final:

```text
a89ea34 — merge: integrate non-blocking application
v1.2-non-blocking-application
```

La release fue validada, integrada y etiquetada el 10 de agosto de 2026.

Después del tag se corrigió un registro documental que había conservado
marcas `PENDING` aunque las pruebas ya se habían realizado:

```text
1b91d9f — docs: correct v1.2 validation record
```

Ese commit no modifica firmware, configuración, tests ni el objeto etiquetado.
Tampoco se movió el tag. Esta distinción mantiene honesto el historial:

```text
tag v1.2 → código exacto liberado
main posterior → rectificación de su evidencia documental
```

La lección contiene:

- este `README.md` con explicación histórica y técnica;
- 79 fuentes, configuraciones, suites y tooling en `annotated-source/`;
- una guía adicional dentro de la fuente anotada;
- `exercises.md` con 104 ejercicios;
- `solutions.md` con 104 modelos de respuesta.

---

## 3. El problema que permanecía en `v1.1`

`v1.1` ya evitaba la tara automática peligrosa al reiniciar. Sin embargo,
algunas funciones todavía controlaban internamente varias conversiones:

| Camino | Comportamiento en `v1.1` | Consecuencia aproximada |
| --- | --- | --- |
| `scale_init()` | Espera la primera conversión con timeout | Hasta 2 s dentro de una llamada |
| `scale_tare()` | Lee `20` muestras en un bucle | Unos 2 s a 10 SPS |
| `scale_read_net_counts()` | Lee todas las muestras solicitadas | Unos 2 s en calibración |
| Fallo grave de arranque | Entra en un bucle permanente | `app_update()` no llega a ejecutarse |

El receptor USART ya usaba una interrupción y podía almacenar caracteres en el
ring buffer durante esos dos segundos. Eso no significa que la aplicación los
procesase. Solo la ISR continuaba ejecutándose; el superloop seguía detenido en
la operación de muestreo.

Durante la pausa no podían avanzar:

- la interpretación de comandos;
- el debounce y los eventos de botones;
- la cancelación entre dos muestras;
- la transición de una máquina de estados;
- futuras comunicaciones como LoRa;
- cualquier tarea periódica que dependiese de `app_update()`.

---

## 4. «No bloqueante» no significa «instantáneo»

En este proyecto, no bloqueante significa:

> Ninguna llamada de aplicación espera a que llegue una conversión futura ni
> recoge varias conversiones antes de devolver el control al superloop.

No significa que cada instrucción tarde cero tiempo. Siguen existiendo acciones
síncronas acotadas:

- leer una conversión HX711 que ya está preparada;
- generar los pulsos de reloj de sus 24 bits;
- ejecutar la sección crítica breve del driver;
- leer, escribir y verificar un registro EEPROM;
- formatear y transmitir mensajes cortos por UART;
- actualizar un estado y unas salidas.

La diferencia es de cota y composición:

```text
bloqueo eliminado:
esperar una conversión de 100 ms × 20 dentro de una llamada

trabajo síncrono aceptado:
transferir una conversión ya disponible y retornar
```

### 4.1 Tres tiempos diferentes

Conviene distinguir:

| Concepto | Pregunta |
| --- | --- |
| Duración total | ¿Cuánto tarda la tara en reunir 20 muestras? |
| Latencia de respuesta | ¿Cuánto tarda el programa en observar `q` o D4? |
| Tiempo de CPU por iteración | ¿Cuánto permanece una llamada antes de retornar? |

La tara sigue tardando aproximadamente dos segundos a 10 SPS. `v1.2` no puede
crear muestras que el HX711 aún no ha producido. Lo que cambia es que entre dos
conversiones el programa vuelve miles de veces al superloop y puede atender
otros eventos.

---

## 5. Cooperación sin RTOS

El punto de entrada bare-metal continúa siendo conceptualmente:

```cpp
while (true)
{
    app_update();
}
```

No existe un scheduler que suspenda y reactive automáticamente una función.
Cada módulo debe colaborar mediante dos decisiones:

1. conservar su progreso en variables con duración estática;
2. retornar cuando no puede o no debe seguir avanzando.

Una función bloqueante conserva el progreso en su pila mientras permanece
activa. Una operación cooperativa termina la llamada, por lo que necesita mover
el progreso que sobrevivirá a la siguiente iteración a estado persistente en
SRAM:

```text
solicitadas
recogidas
suma parcial
estado del recolector
timestamp de inicio
estado de aplicación al que regresar
```

Esto explica por qué el rediseño utiliza algo más de SRAM: la información antes
implícita en una llamada viva ahora forma parte explícita del sistema.

---

## 6. Operación split-phase

El recolector sigue el patrón denominado a menudo *split-phase*:

```text
start   → solicita e inicializa
update  → intenta avanzar una unidad
take    → publica el resultado completo
cancel  → abandona y vuelve al estado inicial
```

La operación queda dividida entre varias llamadas. Ninguna llamada individual
representa el proceso completo.

Este patrón aparece en firmware real para:

- conversiones ADC;
- transmisiones y recepciones;
- movimientos de motor;
- escrituras flash;
- protocolos con espera de respuesta;
- secuencias temporizadas de actuadores.

La ventaja no proviene del nombre, sino de su contrato verificable: sabemos qué
inicia, qué puede avanzar, cómo se observa la finalización y cómo se cancela.

---

## 7. Los once estados de aplicación

`v1.1` tenía principalmente un estado de calibración. `v1.2` representa todas
las condiciones duraderas mediante un único `app_state_t`:

```cpp
typedef enum
{
    APP_STATE_STARTUP_WAIT_FOR_SCALE,
    APP_STATE_STARTUP_LOAD_CONFIGURATION,
    APP_STATE_TARE_REQUIRED,
    APP_STATE_NORMAL_OPERATION,
    APP_STATE_TARE_SAMPLING,
    APP_STATE_CALIBRATION_WAITING_FOR_ZERO,
    APP_STATE_CALIBRATION_ZERO_SAMPLING,
    APP_STATE_CALIBRATION_WAITING_FOR_MASS,
    APP_STATE_CALIBRATION_MASS_SAMPLING,
    APP_STATE_RESULT_PATTERN,
    APP_STATE_FAULT
} app_state_t;
```

### 7.1 Responsabilidades

| Estado | Responsabilidad principal | Medición normal |
| --- | --- | --- |
| `STARTUP_WAIT_FOR_SCALE` | Sondear readiness hasta éxito o timeout | No |
| `STARTUP_LOAD_CONFIGURATION` | Cargar calibración y tara una vez | No |
| `TARE_REQUIRED` | Esperar una referencia de cero deliberada | No |
| `NORMAL_OPERATION` | Leer peso y actualizar nivel | Sí |
| `TARE_SAMPLING` | Reunir una tara incremental | No |
| `CALIBRATION_WAITING_FOR_ZERO` | Esperar confirmación de recipiente vacío | No |
| `CALIBRATION_ZERO_SAMPLING` | Reunir y persistir el cero | No |
| `CALIBRATION_WAITING_FOR_MASS` | Esperar la masa de referencia | No |
| `CALIBRATION_MASS_SAMPLING` | Reunir y persistir el factor | No |
| `RESULT_PATTERN` | Mantener un patrón finito y rechazar entradas | No |
| `FAULT` | Conservar un fallo seguro hasta reset | No |

### 7.2 Estado no equivale a fase visual

`app_state_t` expresa el contexto operacional completo. El modo de
`operation_indicator` expresa quién posee los LED y qué patrón muestra.

Por ejemplo:

```text
APP_STATE_CALIBRATION_ZERO_SAMPLING
→ OPERATION_INDICATOR_TARE
→ los tres LED encendidos
```

No deben fusionarse ambos `enum`: una misma representación visual puede servir
a varias operaciones, y un estado de aplicación también coordina entradas,
persistencia y medición.

---

## 8. Hechos ortogonales al estado

Aunque existe un estado global, siguen siendo necesarios algunos hechos
separados:

```cpp
bool tare_available;
bool measurement_available;
app_state_t tare_return_state;
app_state_t state_after_result;
```

`tare_available` sigue siendo válido mientras la calibración ocupa temporalmente
otro estado. `measurement_available` indica si existe una lectura reciente
publicable. `tare_return_state` recuerda si una tara cancelada debe volver a
`NORMAL_OPERATION` o a `TARE_REQUIRED`. `state_after_result` guarda la
continuación de un patrón finito.

Intentar codificar todos esos hechos multiplicando estados produciría
combinaciones como:

```text
RESULT_AFTER_ERROR_WITH_TARE
RESULT_AFTER_ERROR_WITHOUT_TARE
RESULT_AFTER_SUCCESS_TO_MASS_WAIT
...
```

Separar hechos ortogonales evita una explosión innecesaria del `enum`, siempre
que sus combinaciones se mantengan mediante invariantes claros.

---

## 9. Transiciones principales

| Estado actual | Evento | Estado siguiente |
| --- | --- | --- |
| `STARTUP_WAIT_FOR_SCALE` | HX711 listo | `STARTUP_LOAD_CONFIGURATION` |
| `STARTUP_WAIT_FOR_SCALE` | timeout | `FAULT` |
| `STARTUP_LOAD_CONFIGURATION` | tara válida | `NORMAL_OPERATION` |
| `STARTUP_LOAD_CONFIGURATION` | sin tara válida | `TARE_REQUIRED` |
| Estado idle | petición de tara | `TARE_SAMPLING` |
| Estado idle | petición de calibración | `CALIBRATION_WAITING_FOR_ZERO` |
| `TARE_SAMPLING` | éxito | `NORMAL_OPERATION` |
| `TARE_SAMPLING` | cancelación | idle anterior |
| Espera de cero | confirmación | `CALIBRATION_ZERO_SAMPLING` |
| Muestreo de cero | éxito | `CALIBRATION_WAITING_FOR_MASS` |
| Espera de masa | confirmación | `CALIBRATION_MASS_SAMPLING` |
| Muestreo de masa | éxito | `RESULT_PATTERN` → `NORMAL_OPERATION` |
| Muestreo | error recuperable | `RESULT_PATTERN` → estado de reintento |
| Estado inválido | detección defensiva | `FAULT` |

El patrón de resultado se incluye en la tabla porque durante sus destellos la
aplicación posee una política de entradas distinta. No es solo decoración.

---

## 10. Dos máquinas de estados, dos niveles

La aplicación no utiliza `app_state_t` para contar muestras. `scale` posee un
recolector local:

```cpp
typedef enum
{
    SCALE_SAMPLE_COLLECTION_IDLE,
    SCALE_SAMPLE_COLLECTION_IN_PROGRESS,
    SCALE_SAMPLE_COLLECTION_COMPLETE,
    SCALE_SAMPLE_COLLECTION_ERROR
} scale_sample_collection_status_t;
```

La relación es:

```text
app_state_t
decide por qué se muestrea, qué entradas se aceptan y qué hacer con el resultado

scale_sample_collection_status_t
decide si el conjunto de lecturas está idle, en progreso, completo o fallido
```

Una tara y una calibración de masa reutilizan el mismo mecanismo de colección,
pero su política posterior es distinta. Esa es precisamente la separación entre
mecanismo y política que ya apareció en la Lección 19.

---

## 11. Estado interno del recolector

`scale.cpp` conserva:

```cpp
static scale_sample_collection_status_t sample_collection_status;
static uint8_t requested_sample_count;
static uint8_t collected_sample_count;
static int32_t sample_sum;
static int32_t completed_sample_average;
```

Su invariante básico es:

```text
IDLE
→ no hay una operación pendiente

IN_PROGRESS
→ requested > 0 y collected <= requested

COMPLETE
→ existe un promedio final que take puede publicar

ERROR
→ la colección no puede continuar hasta cancel/reset
```

El estado es interno a la unidad de traducción gracias a `static`. El llamador
solo interactúa mediante la API pública de `scale.h`.

---

## 12. Inicio de una colección

`scale_start_sample_collection(sample_count)` rechaza:

- `sample_count == 0`;
- cualquier intento cuando el estado no es `IDLE`.

Si acepta la petición:

```text
requested = sample_count
collected = 0
sum = 0
completed_average = 0
status = IN_PROGRESS
```

No lee el HX711. Por tanto, iniciar una tara o una fase de calibración no puede
consumir una conversión de forma oculta.

Rechazar un segundo `start` evita sobrescribir a mitad de operación la suma, el
contador o el objetivo del recolector anterior.

---

## 13. Una actualización lee cero o una muestra

`scale_update_sample_collection()` sigue este orden:

1. Si no está `IN_PROGRESS`, devuelve el estado actual.
2. Si el HX711 no está listo, devuelve `IN_PROGRESS`.
3. Si está listo, llama una vez a `hx711_read_raw()`.
4. Si la lectura falla, pasa a `ERROR`.
5. Si funciona, acumula y aumenta el contador.
6. Si alcanza el objetivo, calcula el promedio y pasa a `COMPLETE`.
7. Devuelve el estado.

No existe un `while` que espere a `DOUT`, ni un `for` que recorra todas las
muestras. Esta propiedad puede expresarse y probarse así:

```text
lecturas HX711 por llamada a update <= 1
```

---

## 14. Estados terminales pegajosos

`COMPLETE` y `ERROR` son *sticky*: una llamada posterior a `update` devuelve el
mismo estado sin leer otra muestra.

Esto evita que un resultado se pierda porque la aplicación no lo consumió en la
misma iteración exacta en que terminó. El productor publica un hecho estable y
el consumidor decide cuándo recogerlo.

La salida se obtiene con:

```cpp
scale_take_sample_average(&average);
```

Solo funciona en `COMPLETE`, copia el promedio y devuelve el recolector a
`IDLE`. Si el puntero es nulo o el estado no es correcto, retorna `false` sin
alterar la salida.

`scale_cancel_sample_collection()` reinicia desde cualquier estado: parcial,
completo o fallido. Cancelar no modifica tara ni calibración activas.

---

## 15. Rango de la suma

El HX711 produce un valor firmado de 24 bits:

```text
mínimo = -8 388 608
máximo =  8 388 607
```

El número solicitado se guarda en `uint8_t`, por lo que su máximo es `255`.

Extremos acumulados:

```text
-8 388 608 × 255 = -2 139 095 040
 8 388 607 × 255 =  2 139 094 785
```

Ambos caben en `int32_t`:

```text
-2 147 483 648 ... 2 147 483 647
```

Por eso `sample_sum` puede seguir siendo `int32_t` para todo el dominio de la
API. La seguridad no depende únicamente de que hoy usemos 20 muestras; depende
también del límite de tipo impuesto a `sample_count`.

---

## 16. Interfaces bloqueantes eliminadas

Desaparecen:

```text
scale_tare()
scale_read_net_counts()
scale_read_weight()
```

Las dos primeras podían ocultar una colección múltiple. La medida normal se
renombra a:

```cpp
bool scale_try_read_weight(float *weight_grams);
```

`try` comunica que la ausencia de una conversión preparada no es un error: la
función retorna inmediatamente con `false`.

Además, `scale_try_read_weight()` lee exactamente una muestra. Ya no depende de
una constante `WEIGHT_SAMPLES` que alguien pudiera aumentar en el futuro y
reintroducir accidentalmente un bucle bloqueante.

---

## 17. Arranque cooperativo

`scale_init()` solo configura el HX711 y reinicia el estado de `scale`. Ya no
llama a `hx711_wait_ready()`.

`app_init()`:

1. inicializa tiempo, consola, botones e indicadores;
2. reinicia el estado de aplicación;
3. configura `scale`;
4. registra `operation_started_ms`;
5. entra en `APP_STATE_STARTUP_WAIT_FOR_SCALE`;
6. retorna.

Cada `app_update()` posterior consulta `scale_is_ready()` y retorna. Cuando la
primera conversión está disponible, cambia a
`APP_STATE_STARTUP_LOAD_CONFIGURATION`. La carga de EEPROM se realiza una sola
vez en otra iteración.

Separar readiness y configuración permite probar que los registros persistentes
no se cargan prematuramente ni varias veces.

---

## 18. Deadline de arranque

El timeout se evalúa mediante:

```cpp
(uint32_t)(now - operation_started_ms) >= SCALE_STARTUP_TIMEOUT_MS
```

La resta modular unsigned mantiene el tiempo transcurrido correcto aunque el
contador pase de `UINT32_MAX` a cero, siempre que el intervalo configurado sea
menor que la mitad práctica del rango que queremos interpretar.

El orden también fija una prioridad importante:

```text
1. comprobar readiness
2. comprobar timeout
```

Si la conversión está lista exactamente en el deadline, gana el progreso y no
se entra en fallo. Los tests llaman a esta regla «ready wins at deadline».

---

## 19. Estado de fallo

Si `scale_init()` falla inmediatamente, la primera conversión no aparece dentro
de 2000 ms o el factor que se intenta aplicar es inválido, `app` llama a
`enter_fault_state()`.

El estado de fallo:

- invalida la medida;
- cancela cualquier colección;
- resetea el nivel;
- hace parpadear persistentemente `HIGH`;
- procesa y rechaza entradas;
- responde por UART `FAULT: Reset required.`;
- no intenta una recuperación automática.

Esto es más cooperativo que el bucle permanente de `v1.1`, porque
`app_update()` continúa retornando. Aun así, es un fallo latched deliberadamente
mínimo. Clasificación detallada, reintentos y watchdog pertenecen a un hito
posterior.

---

## 20. Inicio de una tara

Una `t` desde un estado idle o un hold deliberado de D4 llama a `start_tare()`.

Antes de comenzar:

```text
tare_return_state = NORMAL_OPERATION o TARE_REQUIRED
measurement_available = false
resetear nivel
```

Después intenta iniciar `TARE_SAMPLES`, guarda el timestamp total, entrega los
LED al modo TARE y entra en `APP_STATE_TARE_SAMPLING`.

No guarda el offset anterior en una variable de rollback. Ya no es necesario:
el recolector solo calcula un candidato y no toca `scale_set_offset()` hasta que
la EEPROM ha aceptado y verificado ese candidato.

---

## 21. Cancelación antes de muestrear

`update_tare_sampling()` llama primero a
`process_tare_sampling_input()` y solo después a
`scale_update_sample_collection()`.

Por tanto:

```text
q o nueva pulsación D4 pendiente
→ cancelar colección
→ restaurar estado idle
→ retornar
→ no consumir la siguiente conversión preparada
```

La prioridad no es un detalle de estilo. Si se leyese primero, una cancelación
ya recibida todavía permitiría una muestra adicional y podría incluso completar
la colección antes de ser observada.

D8 y cualquier orden distinta de `q` se consumen y rechazan con un mensaje de
estado. No quedan almacenadas para convertirse en una acción al finalizar.

---

## 22. Timeout total de colección

`SCALE_SAMPLE_COLLECTION_TIMEOUT_MS` vale `5000 ms`. Es un timeout de la
operación completa:

```text
operation_started_ms = instante de start
elapsed = now - operation_started_ms
```

No se reinicia al recibir cada muestra. Esto detecta un ADC que avanza demasiado
lento o queda detenido a mitad del conjunto.

Con 20 muestras a 10 SPS se esperan unos dos segundos; cinco segundos dejan
margen sin aceptar una espera indefinida.

El orden de `update_tare_sampling()` es:

1. entradas y cancelación;
2. actualización del recolector;
3. tratamiento de `COMPLETE` o `ERROR`;
4. validación de estado inesperado;
5. timeout.

Así una colección que se completa exactamente en el deadline gana frente al
timeout. La misma regla se aplica al cero y a la masa de calibración.

---

## 23. Completar la tara: persistir antes de aplicar

Al obtener el promedio:

```text
candidate_tare_offset
→ tare_storage_save(candidate)
→ escritura + read-back + decode + comparación
→ scale_set_offset(candidate)
→ tare_available = true
```

Si `save` falla, el offset runtime nunca llegó a cambiar. La transacción tiene
una dirección segura:

```text
candidato privado
→ persistencia verificada
→ publicación runtime
```

En `v1.1`, `scale_tare()` aplicaba primero el candidato y `app` debía restaurar
el offset anterior si EEPROM fallaba. `v1.2` reduce el número de estados
intermedios peligrosos mediante publicación tardía.

El sistema de un solo slot todavía no es tolerante a perder alimentación en
mitad de la escritura. El read-back demuestra que una operación terminada se
leyó correctamente; no conserva automáticamente el registro anterior durante
un corte.

---

## 24. Error y retorno de tara

Una tara puede fallar por:

- rechazo de `start`;
- error de lectura;
- estado interno inesperado;
- timeout total;
- imposibilidad de tomar el promedio completo;
- fallo de almacenamiento o verificación.

`tare_return_state` permite volver al estado exacto desde el que se solicitó:

| Estado anterior | Después de cancelar o fallar |
| --- | --- |
| `NORMAL_OPERATION` | `NORMAL_OPERATION` con tara previa |
| `TARE_REQUIRED` | `TARE_REQUIRED` sin habilitar medida |

Los errores muestran un patrón temporal y después restauran el modo visual
apropiado. Una cancelación deliberada retorna directamente, sin presentar el
patrón de error.

---

## 25. Calibración descompuesta en cuatro estados

La calibración ya no se expresa como dos esperas con funciones de muestreo
bloqueantes. Se divide en:

```text
WAITING_FOR_ZERO
→ ZERO_SAMPLING
→ WAITING_FOR_MASS
→ MASS_SAMPLING
```

Los estados `WAITING` esperan una decisión humana. Los estados `SAMPLING`
recogen conversiones incrementalmente. Mezclarlos impediría distinguir:

- no hay muestras porque el usuario aún no confirmó;
- hay una operación activa pero DOUT todavía no está listo;
- la colección terminó y debe validarse/persistirse;
- apareció un error recuperable y se permite reintentar.

---

## 26. Confirmación física frente a entrada de calibración

Fuera de calibración, D8 exige un hold de tres segundos para iniciar el proceso.
Dentro de las fases de espera, una pulsación ordinaria confirma el paso actual.

El mismo botón posee así dos significados contextuales:

```text
idle + hold D8        → iniciar calibración
espera de cero + D8   → confirmar cero
espera de masa + D8   → confirmar masa
```

La consola usa `c` tanto para iniciar como para confirmar. La máquina de estados
decide la acción correcta; el carácter por sí solo no contiene todo su
significado.

D4 durante cualquier estado de calibración significa cancelar, no tarar.

---

## 27. Fase de cero como checkpoint persistente

El cero se recoge con el mismo recolector usado por la tara. Al completarse:

1. obtiene `candidate_tare_offset`;
2. guarda y verifica el registro de tara;
3. aplica el nuevo offset;
4. marca `tare_available = true`;
5. entra en `CALIBRATION_WAITING_FOR_MASS`.

Este es un punto de commit independiente. Si después se cancela la calibración
antes de completar la masa:

```text
tara nueva       → permanece activa y persistente
factor anterior  → permanece activo y persistente
```

No se trata de una transacción única «todo o nada» para tara y factor. El diseño
considera útil y válida la nueva referencia de cero aunque el segundo paso no
termine.

---

## 28. Cancelar durante un cero incompleto

Si `q` o D4 aparecen mientras todavía se recogen muestras de cero:

- se cancela el recolector;
- no existe promedio publicado;
- no se escribe tara;
- el offset anterior sigue activo;
- se restaura el estado idle determinado por `tare_available`;
- el factor activo no cambia.

Este escenario es distinto de cancelar después de completar el cero. La frontera
es la persistencia verificada, no el número de mensajes mostrados ni el cambio
visual de LED por sí solo.

---

## 29. Fase de masa

Después de colocar los `1500 g`, la fase de masa recoge un promedio bruto:

```text
average_raw_counts
```

Las cuentas netas son:

```cpp
net_counts = average_raw_counts - scale_get_offset();
```

El candidato de calibración es:

```cpp
candidate_factor = net_counts / CALIBRATION_MASS_GRAMS;
```

El signo puede ser positivo o negativo según la polaridad de `A+` y `A−`. Por
eso no se rechaza un factor negativo. Sí se rechazan cero práctico, NaN e
infinito mediante la validación de `scale_set_calibration_factor()`.

---

## 30. Señal mínima y reintento

Antes de calcular el factor se exige:

```text
abs(net_counts) >= 5000 cuentas
```

Si se confirma la masa sin haberla colocado, el valor neto debería permanecer
cerca de cero. Calibrar con una señal tan pequeña amplificaría enormemente ruido
y errores.

El fallo:

- conserva el factor anterior;
- muestra tres destellos rápidos de `HIGH`;
- entra temporalmente en `RESULT_PATTERN`;
- vuelve a `CALIBRATION_WAITING_FOR_MASS`;
- permite colocar la masa y reintentar.

El umbral es provisional para el montaje actual; no constituye todavía una
detección completa de estabilidad, ruido u outliers.

---

## 31. Publicación del factor y rollback excepcional

La fase de masa intenta primero aplicar temporalmente el candidato mediante
`scale_set_calibration_factor()`, porque esa API también valida NaN, infinito y
magnitud mínima. Después guarda el factor.

Si el almacenamiento falla, se restaura el factor anterior. Aquí sí existe un
rollback runtime porque la validación del candidato utiliza la misma API que lo
aplica.

La secuencia de éxito es:

```text
calcular candidato
→ validar/aplicar temporalmente
→ guardar y verificar EEPROM
→ patrón de éxito
→ NORMAL_OPERATION
```

Una alternativa futura podría separar explícitamente
`scale_validate_calibration_factor()` de `scale_set_calibration_factor()` para
obtener la misma publicación tardía utilizada por la tara.

---

## 32. Cancelación de masa

Cancelar durante `CALIBRATION_MASS_SAMPLING`:

- abandona la colección parcial;
- conserva el factor anterior;
- conserva la tara nueva si el cero ya había sido persistido;
- vuelve a funcionamiento normal si ya hay tara;
- no guarda un factor parcial.

La calibración se cancela por completo. Para probar después un escenario nuevo
que requiera repetir la fase de cero debe iniciarse otra calibración. Esta
precisión corrigió una ambigüedad del primer borrador del procedimiento físico.

---

## 33. `RESULT_PATTERN` como estado real

Los patrones de `operation_indicator` ya eran temporizados y no bloqueantes.
Sin embargo, en `v1.1` la política de aplicación durante ellos estaba expresada
mediante retornos tempranos.

`v1.2` introduce:

```text
APP_STATE_RESULT_PATTERN
state_after_result
```

Mientras el patrón sigue activo:

- UART se lee, responde y descarta;
- D4 y D8 se muestrean;
- sus holds quedan suprimidos hasta liberar;
- no hay medida normal;
- no comienza otra operación.

Cuando el indicador termina, se restaura `state_after_result`.

---

## 34. Reservar la iteración de salida

Al detectar que el patrón ya terminó, `process_result_pattern()` cambia el
estado y retorna. No ejecuta trabajo del estado restaurado en esa misma
iteración.

La iteración completa queda reservada para cruzar la frontera:

```text
iteración N:
consumir entradas como RESULT_PATTERN
detectar fin
cambiar estado
retornar

iteración N+1:
procesar entradas bajo el nuevo estado
```

Así una entrada nacida exactamente en el límite no puede muestrearse bajo una
política y ejecutarse bajo otra.

---

## 35. Política de entradas por estado

| Contexto | `q` / D4 | Otros UART | D8 | Hold futuro |
| --- | --- | --- | --- | --- |
| Startup | Rechazado | `Startup is not complete.` | Rechazado | Suprimido |
| Fault | Rechazado | `FAULT: Reset required.` | Rechazado | Suprimido |
| Tara sampling | Cancela | Informa y descarta | Rechazado | Suprimido |
| Calibración sampling | Cancela | Informa y descarta | Rechazado | Suprimido |
| Result pattern | Rechazado | `Result indication is active.` | Rechazado | Suprimido |
| Idle normal | `q` informa que no hay calibración | Comandos normales | Hold inicia calibración | Permitido |

La palabra «rechazado» no debe confundirse con «ignorado sin muestrear».
`v1.2` consume activamente la entrada para que no permanezca pendiente.

---

## 36. Dos niveles de descarte de UART

En un estado ocupado se usa el patrón:

```text
leer un carácter
descartar el resto del buffer
interpretar solo la orden admitida o responder busy
```

Esto evita ejecutar después finales de línea, caracteres repetidos u órdenes
introducidas durante una operación.

También se llama a `console_discard_input()` alrededor de pasos síncronos
acotados, como una escritura EEPROM, porque una ISR puede recibir caracteres
mientras el código realiza esa acción.

La política seleccionada prioriza previsibilidad sobre conservar todas las
órdenes. No implementa una cola de comandos transaccional.

---

## 37. El fallo sutil de supresión durante debounce

En `v1.1`, suprimir un hold dependía principalmente del estado estable. Aparece
una carrera:

```text
t0: botón estaba liberado estable
t1: usuario pulsa durante RESULT_PATTERN
t2: la señal raw ya es LOW, pero aún no terminó debounce
t3: se intenta suprimir usando solo stable_state, que aún dice released
t4: termina el patrón
t5: la pulsación se vuelve estable y empieza a contar como hold válido
```

Una acción nacida en el estado ocupado podría iniciar una tara o calibración
tres segundos después.

La corrección añade:

```cpp
bool hold_suppressed_until_release;
```

y considera tanto `last_raw_state` como `stable_state`.

---

## 38. Liberación estable como frontera

La supresión no se borra con el primer HIGH observado. Se borra después de que
la liberación haya permanecido estable durante el debounce completo.

Esto evita que un rebote de liberación vuelva a armar el hold prematuramente.

Los dos flags tienen significados diferentes:

| Flag | Significado |
| --- | --- |
| `hold_event_reported` | El hold actual ya produjo su evento una vez |
| `hold_suppressed_until_release` | Toda esta pulsación pertenece a otro contexto y nunca debe producir hold |

Un único flag no puede representar limpiamente ambas propiedades.

---

## 39. Propiedad de los LED

Los LED son un recurso compartido por:

- `level_indicator` durante operación normal;
- `operation_indicator` durante tara, espera, fallo y resultados.

`app_state_t` decide quién posee las salidas. `app_update()` solo llama a
`level_indicator_update_visual()` cuando ningún estado operacional las reclama.

Esto evita una carrera lógica como:

```text
operation_indicator enciende patrón de error
→ level_indicator escribe el nivel en la misma iteración
→ patrón queda parcialmente sobrescrito
```

La propiedad no se implementa mediante mutex porque no hay tareas preemptivas;
se implementa mediante flujo y estado explícitos.

---

## 40. Orden de `app_update()`

La actualización sigue conceptualmente:

1. avanzar el patrón visual actual;
2. procesar estados cooperativos base y retornar si poseen la iteración;
3. procesar un comando de consola permitido;
4. retornar si el comando inició muestreo o resultado;
5. procesar cancelación/confirmación de calibración;
6. procesar holds de inicio en estados idle;
7. impedir medida si no hay tara válida;
8. intentar una lectura normal;
9. actualizar el efecto visual de nivel;
10. imprimir periódicamente.

El orden forma parte del comportamiento. Reordenar líneas puede cambiar:

- qué evento gana en un deadline;
- si se toma una muestra después de cancelar;
- quién escribe los LED al final de una iteración;
- si una entrada cambia de significado durante la misma pasada.

---

## 41. Retorno temprano como herramienta de diseño

Los retornos tempranos no son por sí mismos un problema. En esta aplicación
delimitan qué estado posee la iteración.

Ejemplo:

```text
si STARTUP procesa su paso → return
si TARE procesa su paso    → return
si RESULT procesa su paso  → return
```

El error sería mantener una función activa esperando que una condición externa
cambie. Retornar pronto después de realizar una unidad acotada de trabajo es
precisamente la conducta cooperativa deseada.

---

## 42. No existe paralelismo de aplicación

Aunque UART RX usa una ISR, `app_update()` no ejecuta dos estados a la vez. El
superloop es secuencial.

La concurrencia relevante es limitada pero real:

```text
contexto principal → consume ring buffer
ISR USART_RX       → produce bytes
ISR Timer1         → actualiza contador temporal
```

Las secciones críticas y el diseño del ring buffer protegen esas fronteras. La
máquina de estados no convierte automáticamente código secuencial en código
multihilo.

---

## 43. Un fake integral para `app`

Hasta `v1.1`, las suites probaban módulos aislados. `v1.2` añade
`native_app`, que compila `app.cpp` con sustitutos de:

- `scale`;
- almacenamiento de tara y calibración;
- consola;
- botones;
- reloj;
- indicador de operación;
- indicador de nivel;
- acceso básico a LED.

El fake permite preparar eventos:

```text
scale ready / not ready
collection IN_PROGRESS / COMPLETE / ERROR
promedio candidato
save success / failure
comando UART pendiente
pulsación o hold pendiente
tiempo exacto o rollover
```

y observar colaboraciones:

```text
número de llamadas a update
orden save-before-set
offset/factor activo
modo visual
texto de consola
supresiones de botones
entrada pendiente o descartada
```

---

## 44. Probar comportamiento sin exponer `app_state`

La suite no añade un getter público de `app_state_t` solo para tests. Deduce el
estado a partir de conducta observable.

Por ejemplo, para demostrar `TARE_SAMPLING` comprueba:

- que se solicitó `TARE_SAMPLES`;
- que el modo visual es TARE;
- que una actualización llama una sola vez al recolector;
- que `q` cancela;
- que no se intenta medir peso normal.

Esta estrategia permite refactorizar la representación interna siempre que el
contrato externo se conserve. Aun así, los fakes sí conocen las interfaces de
colaboración, por lo que no eliminan todo acoplamiento.

---

## 45. Pruebas de frontera temporal

Los tests cubren explícitamente:

- instante anterior al timeout;
- instante exacto del timeout;
- progreso exacto en el deadline;
- rollover de `uint32_t`;
- entrada recibida durante load o save;
- botón pulsado antes de terminar debounce;
- fin de patrón con entrada en el límite.

Los casos exactos son importantes porque muchas implementaciones funcionan en
el centro del intervalo y fallan solo en la comparación `>` frente a `>=` o al
cambiar el orden de dos comprobaciones.

---

## 46. Inventario de tests de `v1.2`

| Suite | Tests |
| --- | ---: |
| `native_button` | 11 |
| `native_hx711` | 18 |
| `native_level_indicator` | 14 |
| `native_operation_indicator` | 16 |
| `native_scale` | 32 |
| `native_app` | 48 |
| `native_tare_record` | 20 |
| `native_tare_storage` | 21 |
| `native_calibration_storage` | 40 |
| `native_console` | 43 |
| `native_time_delay` | 6 |
| **Total** | **269** |

Resultado final:

```text
269/269 PASS
11/11 suites
0 fallos
```

`v1.1` tenía 225 tests. El aumento neto es 44, no 48, porque la suite de
`scale` cambia su inventario al retirar casos de APIs bloqueantes y añadir los
del recolector incremental.

---

## 47. Qué verifica el inventario del script

`run-native-tests.ps1` no se limita a ejecutar PlatformIO. También comprueba que
el total esperado sea 269.

Esto detecta un problema distinto a una aserción fallida:

```text
suite omitida o test eliminado accidentalmente
→ quizá todo lo ejecutado pasa
→ pero el inventario ya no coincide
```

El número no demuestra calidad por sí solo. Sirve como guardia contra una
reducción silenciosa de la regresión conocida.

---

## 48. Entornos de producción y referencia

La aplicación común se compila en:

```text
nanoatmega328new          → AVR directo
nanoatmega328new_arduino  → referencia con core Arduino
```

Resultados finales limpios:

| Entorno | SRAM estática | Flash |
| --- | ---: | ---: |
| AVR directo | 217 B / 2048 B | 16 898 B / 30 720 B |
| Arduino | 226 B / 2048 B | 17 194 B / 30 720 B |

Cambio respecto a `v1.1` en ambos:

```text
SRAM  +22 B
Flash +3332 B
```

El crecimiento corresponde principalmente a estado explícito, política de
transiciones, mensajes y tratamiento de errores. La suite nativa no ocupa flash
del firmware de producción.

---

## 49. Presupuesto dinámico de memoria

La cifra de PlatformIO para RAM describe datos estáticos/globales, no el máximo
de pila durante toda ejecución.

El rediseño cooperativo mueve parte del progreso desde la pila temporal de una
función bloqueante a variables `static`, por lo que aumenta la cifra estática y
puede reducir la profundidad viva de algunas llamadas largas.

Para conocer el margen completo aún harían falta técnicas como:

- inspección del mapa del enlazador;
- análisis de call graph;
- patrón de llenado y high-water mark de pila;
- consideración de anidación de ISR;
- medición bajo peores rutas de formato y error.

La aceptación actual comprueba que SRAM estática y flash siguen ampliamente
dentro del ATmega328P; no pretende demostrar formalmente el peor uso de pila.

---

## 50. Validación física: 10/10

La validación sobre Nano, HX711, célula, D4, D8 y tres LED cubrió:

1. arranque con tara almacenada;
2. fallo cooperativo al no aparecer readiness;
3. cancelación de tara por UART entre muestras;
4. cancelación física y supresión del hold de D4;
5. tara completa, corte de alimentación y recuperación;
6. cancelación durante el cero y después de su checkpoint;
7. cancelación y reintento de la fase de masa;
8. calibración completa y persistencia;
9. supresión de UART/D4/D8 durante patrones de resultado;
10. respuesta del sistema con el HX711 a 10 SPS.

Resultado:

```text
10/10 PASS
```

La prueba física aporta evidencias que los fakes no pueden proporcionar:

- que DOUT real entrega conversiones al ritmo esperado;
- que los pulsadores y LED están conectados a los pines correctos;
- que el offset y factor sobreviven a una pérdida real de alimentación;
- que la experiencia temporal y visual coincide con la política prevista.

---

## 51. Historial de commits

El tramo completo desde el tag anterior hasta el nuevo tag contiene 13 commits
si contamos el commit documental previo de `main` y el merge final:

| Orden | Commit | Papel |
| ---: | --- | --- |
| 1 | `1c42e7e` | Sincroniza roadmap y validación de `v1.1` |
| 2 | `25239f0` | Define el diseño no bloqueante |
| 3 | `98c3a2e` | Restaura el diseño tras una pérdida histórica |
| 4 | `f6d1aa6` | Añade el recolector incremental de `scale` |
| 5 | `4b3e107` | Hace cooperativos arranque y fallo; crea `native_app` |
| 6 | `2d3ff39` | Corrige supresión de hold a través del debounce |
| 7 | `ac0d1f3` | Retira un caso de enum fuera del contrato |
| 8 | `343b515` | Convierte la tara en muestreo cooperativo |
| 9 | `19fbb6c` | Convierte cero y masa de calibración |
| 10 | `d6e93c3` | Hace explícita la política de entradas en resultados |
| 11 | `823355d` | Registra la validación de la aplicación |
| 12 | `f802bdf` | Finaliza documentación de release |
| 13 | `a89ea34` | Integra la rama y sirve de objeto al tag |

`1b91d9f` es la corrección documental posterior y, por definición, no forma
parte del tramo contenido en el tag.

---

## 52. Restaurar un documento perdido también es historia

`25239f0` creó las notas de diseño. `98c3a2e` las restauró después de que el
archivo desapareciese de la línea de trabajo.

El segundo commit no introduce un concepto técnico nuevo, pero conserva una
lección de Git:

```text
un commit posterior puede reparar el árbol
sin reescribir ni ocultar el commit donde apareció la pérdida
```

La historia permite reconstruir qué ocurrió. Un repositorio educativo debe
explicar reverts, restauraciones y correcciones documentales, no presentar el
resultado final como si hubiese surgido de una secuencia perfecta.

---

## 53. El caso del enum fuera de dominio

Una prueba antigua convertía un entero arbitrario a
`operation_indicator_mode_t` para ejercitar el `default` del `switch`.

El problema es que la API pública acepta valores del `enum`, no cualquier patrón
entero inventado. Una prueba que fuerza una entrada fuera del contrato puede:

- depender de cómo el compilador representa el enum;
- atribuir una garantía que la interfaz no promete;
- introducir comportamiento dependiente de implementación;
- desviar la atención de estados realmente alcanzables.

`ac0d1f3` elimina ese caso. La cobertura disminuye en un punto, pero el contrato
queda más preciso. Más tests no siempre significan mejor evidencia.

---

## 54. Invariantes principales

1. Cada llamada a `app_update()` retorna sin esperar una conversión futura.
2. Cada actualización del recolector lee como máximo una muestra.
3. Solo existe una colección de `scale` activa.
4. Un promedio parcial nunca se publica como completo.
5. Cancelar ocurre antes de recoger otra muestra.
6. Tara y cero se aplican después de guardar y verificar.
7. Un factor fallido restaura el factor anterior.
8. Sin tara válida no existe medida ni nivel normal autorizados.
9. Un estado ocupado consume entradas rechazadas.
10. Una pulsación nacida en un estado ocupado se suprime hasta liberación estable.
11. Un patrón de resultado conserva su estado de continuación.
12. Progreso disponible en el deadline gana frente al timeout.
13. Los cálculos temporales usan resta unsigned y toleran rollover.
14. Solo el propietario actual escribe los LED compartidos.

Estos invariantes son más útiles que memorizar 2000 líneas: permiten revisar si
una modificación futura preserva la arquitectura.

---

## 55. Qué no demuestra `v1.2`

La release no demuestra todavía:

- recuperación automática de fallos;
- funcionamiento del watchdog;
- tolerancia a cortes en mitad de un registro EEPROM de un solo slot;
- estabilidad estadística de la carga;
- rechazo de outliers;
- compensación térmica;
- comunicación LoRa;
- ausencia absoluta de latencias síncronas de milisegundos;
- peor caso formal de pila;
- seguridad funcional certificada.

Definir estos límites evita convertir «no bloqueante» en una afirmación más
amplia de lo que la implementación y la evidencia soportan.

---

## 56. Alternativas de diseño

### RTOS

Podría ejecutarse una tarea de pesaje separada, pero no elimina por sí solo la
espera ni resuelve persistencia, cancelación o propiedad de LED. Para el alcance
actual añadiría scheduler, pilas por tarea y sincronización innecesaria.

### Interrupción por DOUT

Podría reaccionarse a un flanco del pin del HX711. El sondeo cooperativo es
suficiente a 10 SPS, más fácil de probar y evita ampliar la lógica de ISR.

### Callback del recolector

`scale` podría llamar a una función al terminar. La API start/update/take
mantiene el flujo explícito, no requiere punteros a función y facilita tests
deterministas.

### Un recolector por operación

Duplicar el mecanismo en tara y calibración reduciría estado compartido, pero
repetiría lectura, suma, timeout y errores. Un único recolector con propiedad
controlada por `app_state_t` resulta suficiente.

---

## 57. Método recomendado para leer `app.cpp`

No empieces de arriba abajo intentando memorizar cada mensaje.

1. Copia el `enum app_state_t` en una hoja.
2. Lee `app_init()` y `app_update()`.
3. Marca cada función `start_*`, `update_*`, `complete_*` y `cancel_*`.
4. Sigue una tara completa en ese orden.
5. Sigue una cancelación antes de la siguiente muestra.
6. Sigue el cero y localiza su checkpoint persistente.
7. Sigue una masa demasiado pequeña y su estado de reintento.
8. Estudia `consume_busy_buttons()` y `process_result_pattern()`.
9. Abre el test con el mismo nombre de escenario.
10. Vuelve al código y predice qué llamada observará el fake.

La estructura repetida es deliberada. Comparar caminos ayuda a detectar tanto
su patrón común como las diferencias de política.

---

## 58. Preguntas de repaso conceptual

Antes de realizar los ejercicios, intenta responder:

- ¿Por qué una tara puede durar dos segundos y aun así ser no bloqueante?
- ¿Dónde vive la suma parcial entre dos llamadas?
- ¿Qué diferencia existe entre `IN_PROGRESS` y `WAITING_FOR_MASS`?
- ¿Por qué `COMPLETE` debe permanecer observable?
- ¿Qué evento gana exactamente en el deadline?
- ¿Por qué una cancelación se procesa antes de `scale_update`?
- ¿Por qué D4 necesita supresión incluso antes de completar debounce?
- ¿Qué valor persiste al cancelar después de completar el cero?
- ¿Por qué los tests no necesitan leer directamente `app_state`?
- ¿Qué evidencia solo puede aportar el hardware?

---

## 59. Checklist de cierre

- [x] Se reconstruyeron los 13 commits incluidos entre tags.
- [x] Se registró por separado la corrección documental `1b91d9f`.
- [x] Se definió el significado acotado de no bloqueante.
- [x] Se diferenciaron duración, latencia y tiempo por iteración.
- [x] Se explicó el patrón start/update/take/cancel.
- [x] Se estudiaron los once estados de aplicación.
- [x] Se separó la FSM de app del recolector de scale.
- [x] Se demostró la cota de una lectura por update.
- [x] Se justificó el rango completo de `sample_sum`.
- [x] Se estudiaron startup, deadline y fault cooperativos.
- [x] Se reconstruyó la tara persist-before-apply.
- [x] Se diferenciaron los dos puntos de cancelación del cero.
- [x] Se estudió la masa, la señal mínima y el rollback del factor.
- [x] Se convirtió el resultado temporal en estado explícito.
- [x] Se documentó la matriz de entradas ocupadas.
- [x] Se explicó el fallo de supresión durante debounce.
- [x] Se estudió la propiedad compartida de los LED.
- [x] Se explicó la arquitectura del fake integral de app.
- [x] Se reconstruyeron `269/269` tests y `11/11` suites.
- [x] Se registraron memoria y diez pruebas físicas.
- [x] Se conservaron defectos, restauraciones y límites históricos.
- [x] Se incluyeron 79 artefactos técnicos anotados y su guía.
- [x] Se incluyeron 104 ejercicios y 104 soluciones.

---

## 60. Referencias del propio proyecto

Las fuentes históricas principales son:

- `docs/non-blocking-application-notes.md`;
- `docs/v1.2-non-blocking-application-validation.md`;
- `docs/v1.2-release-notes.md`;
- `docs/project-roadmap.md`;
- `docs/project-seed.md`;
- los commits `25239f0` a `f802bdf`;
- el merge `a89ea34`;
- el tag anotado `v1.2-non-blocking-application`;
- la corrección documental posterior `1b91d9f`.

Para reproducir firmware y cifras debe usarse el tag de producción. La carpeta
`annotated-source/` es educativa y añade comentarios.

---

## 61. Siguiente etapa

El roadmap de producción propone como siguiente hito:

```text
v1.3-fault-recovery-and-watchdog
```

La cuestión cambia de «¿retorna siempre el superloop?» a:

```text
¿cómo detecta, clasifica y recupera el sistema un fallo real,
y qué ocurre si el propio software deja de avanzar?
```

La Lección 21 no debe congelarse hasta que ese hito esté implementado,
validado, integrado y etiquetado. Mientras tanto, la Lección 20 cierra el
recorrido histórico estable actual.

---

## Recursos de la lección

- [Ejercicios](exercises.md)
- [Soluciones](solutions.md)
- [Guía y fuente anotada](annotated-source/README.md)


# Soluciones — Lección 21

Estas respuestas son modelos razonados. Una formulación diferente puede ser
correcta si conserva las fronteras de tiempo, estado, persistencia y evidencia.

---

## 1. Historia y alcance

### Solución 1.1

La base es `v1.2-non-blocking-application`; `1b91d9f` corrige después su
documentación; el merge de `v1.3` es `1c7f66b`; el tag final es
`v1.3-fault-recovery-and-watchdog`.

### Solución 1.2

El commit solo cambia documentación. La rama parte de una historia que ya lo
contiene, pero los bytes ejecutables del tag `v1.2` siguen siendo la referencia
técnica. Baseline de firmware y antecesor Git inmediato no tienen por qué ser
idénticos.

### Solución 1.3

Por ejemplo: causa de fallo genérica, ausencia de reintentos, falta de deadline
durante medida normal y falta de watchdog ante un flujo principal detenido.
También estaban pendientes la validación física repetida de power cycle y una
clasificación rica de la carga EEPROM.

### Solución 1.4

Cooperativo solo garantiza que el flujo devuelve el control entre pasos. Un
HX711 desconectado puede hacer que el superloop siga vivo sin producir medidas;
eso exige un deadline de dominio. Un bug puede detener el propio superloop;
eso exige watchdog. Son modos de fallo independientes.

### Solución 1.5

Cada commit representa un árbol e historial concretos y por eso tiene hash
propio. La corrección queda antes de la rama; el merge combina la feature con
`main` y crea otro objeto aunque el contenido de firmware se hubiese validado
previamente.

### Solución 1.6

Objetivos: códigos estables, reintentos HX711 y watchdog. No-objetivos: filtro
de mediana, LoRa y wear leveling. Estudiar wear leveling en esta lección no lo
convierte en funcionalidad del tag.

### Solución 1.7

Diseño: `232cd75`; contratos: `94c5539`, `868d493`; recuperación:
`028f18f`, `e644bde`, `0f75c3a`; persistencia: `96d0260`; watchdog:
`7edfb24`, `278f6f5`; cierre: `44a5e2c`, `1c7f66b`.

### Solución 1.8

No sería posible aislar fácilmente si un fallo procede del nuevo contrato, la
clasificación, una transición o el watchdog. También dificultaría revisar las
invariantes intermedias y revertir una pieza sin retirar todas las demás.

---

## 2. Códigos, detección y política

### Solución 2.1

Detección observa un hecho; clasificación le asigna código y política;
recuperación intenta restaurar el sensor conservando el último commit; fallo
terminal mantiene la salida segura y exige reset.

### Solución 2.2

`01` inicialización, `02` startup timeout, `03` runtime timeout, `04` lectura,
`05` colección timeout, `06` estado de colección, `07` calibración activa
inválida, `08` estado interno y `09` acceso persistente.

### Solución 2.3

Los números aparecen en diagnósticos externos. Si dependiesen del orden
implícito, insertar un enumerador podría hacer que un log antiguo `03`
significase otra cosa en una versión nueva.

### Solución 2.4

El código identifica la causa; la política decide la acción. Separarlos permite
varias causas con la misma política, una función pura de mapeo y cambios futuros
de tratamiento sin modificar el contrato numérico.

### Solución 2.5

DOUT 2 s: `FAULT 03`, recuperar. Puntero nulo: `SCALE_READ_ERROR`; en el uso de
app desemboca en `FAULT 04`, recuperar. Estado desconocido: `FAULT 08`, terminal.
Sin registro: `ABSENT`, fallback seguro. Inaccesible: `FAULT 09`, terminal.

### Solución 2.6

Convertirlo en `NONE` ocultaría una violación interna y permitiría continuar
sin una política definida. Normalizar a `08` produce diagnóstico estable y
comportamiento conservador.

### Solución 2.7

Se añade al final con valor explícito 10, se acepta en `normalize_code()` y se
añade un `case` en `get_policy()`. También se fijan mensaje y tests. No se mueve
ningún enumerador existente.

### Solución 2.8

La causa sigue siendo, por ejemplo, falta de conversiones. «Intentos agotados»
es estado del procedimiento, no una causa física nueva. Conservar ambos datos
evita perder el diagnóstico original.

---

## 3. Contrato de `scale`

### Solución 3.1

`NO_DATA`: DOUT no está listo ahora. `VALUE`: existe peso nuevo válido.
`ERROR`: no se pudo cumplir la lectura solicitada.

### Solución 3.2

La app no podía decidir entre seguir sondeando dentro de una ventana normal o
iniciar recovery inmediatamente por un fallo real del driver.

### Solución 3.3

Solo con `SCALE_READ_VALUE`. En los demás estados el output conserva su valor
anterior.

### Solución 3.4

A 10 SPS existen intervalos normales de unos 100 ms sin dato. Un sondeo
individual no prueba avería; el fallo aparece cuando muchos `NO_DATA` acumulan
el deadline de 2000 ms.

### Solución 3.5

Cancela el recolector, llama primero a `hx711_power_down()` y después a
`hx711_power_up()`. Preserva `tare_offset` y `current_calibration_factor`.

### Solución 3.6

Esperar haría bloqueante la función. `scale` ejecuta el ciclo acotado y `app`
sondea readiness entre iteraciones, donde puede aplicar timeout, entradas y
watchdog.

### Solución 3.7

El fake registra una secuencia de llamadas. Caso éxito espera `DOWN, UP`.
Fallo down espera solo `DOWN` y `false`. Fallo up espera `DOWN, UP` y `false`.
Los tres verifican además que el recolector quede cancelado.

### Solución 3.8

Podría romper la promesa de que `scale_recover()` retorna de forma acotada sin
esperar una conversión futura. Habría que rediseñar esa fase como otra operación
split-phase.

---

## 4. Supervisión y máquina de recuperación

### Solución 4.1

500 ms de backoff, 2000 ms de espera, tres intentos y 250 ms para alternar
LOW/HIGH.

### Solución 4.2

En `t0` se entra en BACKOFF. Antes de 500 ms no se cicla. En `t0+500` se ejecuta
el power cycle y se entra en WAIT. Se sondea una vez por update. En `t0+2500`
vence la espera y se programa el intento siguiente o el terminal.

### Solución 4.3

Cada intento consume nominalmente `500 + 2000 = 2500 ms`. Tres intentos
consumen `7500 ms`. El tiempo real puede añadir la granularidad de las
iteraciones y la salida serie.

### Solución 4.4

Porque ya existe el hecho útil que se estaba esperando. Evaluar primero el
tiempo produciría un falso timeout justo cuando la condición de éxito se
cumplió.

### Solución 4.5

La resta `uint32_t` se realiza módulo `2^32`. El tramo desde el valor alto hasta
el máximo y desde cero hasta `now` queda representado por el resultado pequeño
correcto, no por un tiempo negativo.

### Solución 4.6

`FAULT_RECOVERY_BACKOFF`, `FAULT_RECOVERY_WAIT_FOR_SCALE` y
`TERMINAL_FAULT`.

### Solución 4.7

BACKOFF antes del deadline permanece; al deadline llama recovery. Si falla,
consume intento y vuelve a backoff o terminal. Si funciona, pasa a WAIT. WAIT
antes del deadline permanece; ready termina con éxito; timeout consume intento;
el tercero pasa a terminal.

### Solución 4.8

El watchdog se alimenta tras cada iteración corta. Los 2,5 s son duración total
de muchas llamadas, no duración de una llamada. El deadline de sensor avanza
mientras el programa sigue demostrando vida.

---

## 5. Estado seguro y transacciones

### Solución 5.1

Guardar causa, deshabilitar medida, cancelar colección, resetear nivel,
suprimir botones, vaciar UART, preservar configuración, imprimir una vez y
seleccionar patrón/política.

### Solución 5.2

Ese peso describe el instante anterior. Durante una desconexión ya no puede
afirmarse que el nivel actual siga siendo el mismo; conservar el LED induciría
una representación congelada y engañosa.

### Solución 5.3

Startup vuelve a cargar configuración; normal con tara vuelve a normal; sin
tara vuelve a `TARE_REQUIRED`.

### Solución 5.4

Las muestras pertenecen a dos periodos separados por una pérdida de sensor y
un power cycle. No forman una observación coherente y el recolector pudo quedar
en cualquier progreso parcial.

### Solución 5.5

Se reúne sin modificar el offset activo; se guarda y verifica el candidato;
solo entonces se aplica. Si falla colección, se descarta. Si falla save o
verificación, se conserva el activo. Tras commit, RAM y EEPROM representan el
nuevo valor.

### Solución 5.6

Persiste la nueva tara del cero porque ya cruzó su commit. Se descarta el factor
parcial porque la masa no llegó a producir un candidato guardado y verificado.

### Solución 5.7

Iniciar tara, entregar menos muestras que las requeridas, forzar timeout,
permitir recovery y observar: cancel llamada, sin save, offset fake sin cambio,
retorno a idle y ausencia del mensaje de tara completada.

### Solución 5.8

La transacción de app es una disciplina de orden y publicación. La EEPROM
programa bytes individualmente; un struct completo no se vuelve atómico solo
porque app lo considere un registro.

---

## 6. Entradas e indicadores

### Solución 6.1

Para que el estado debounced siga la señal real. Si no se actualizase, al salir
podría interpretar como nueva una pulsación iniciada durante recovery.

### Solución 6.2

Todo candidato se invalida y no se vuelve a permitir un evento hasta observar
el botón liberado de forma estable durante el intervalo de debounce.

### Solución 6.3

Los bytes se consumen durante recovery; puede imprimirse el aviso inmediato,
pero `c`, `t` y `q` no se ejecutan después.

### Solución 6.4

Los demás caracteres quedarían pendientes. Al regresar a normal podrían
arrancar calibración, tara o cancelación fuera del contexto donde el usuario
los envió.

### Solución 6.5

Cambiar de estado no habilita en la misma llamada el procesamiento de entradas
del destino. La función retorna y el nuevo estado comienza limpio en la
siguiente iteración.

### Solución 6.6

VERY_LOW: solo LOW parpadea. Recovery: LOW y HIGH alternan. Terminal: solo HIGH
parpadea.

### Solución 6.7

Si comienza LOW: `0 LOW`, `249 LOW`, `250 HIGH`, `500 LOW`, `750 HIGH`,
`1000 LOW`.

### Solución 6.8

Dos módulos escribirían el mismo recurso con decisiones incompatibles. El
último llamado podría restaurar un nivel normal durante un fallo o distorsionar
el patrón de recovery.

---

## 7. Carga persistente rica

### Solución 7.1

`VALID`, `ABSENT`, `INVALID` y `ACCESS_ERROR`.

### Solución 7.2

Ausente significa borrado o limpiado deliberadamente. Inválido significa que
se leyeron bytes que no forman un registro válido. Error de acceso significa
que ni siquiera pudo completarse de forma segura la operación de almacenamiento.

### Solución 7.3

Solo para `STORAGE_LOAD_VALID`.

### Solución 7.4

`0xFF` completo es el estado normal de EEPROM borrada. Una magic parcial indica
escritura interrumpida o corrupción y contiene evidencia de que hubo un intento
de registro; tratarla como ausencia ocultaría el problema.

### Solución 7.5

Calibración ausente o inválida usa default, con mensajes distintos; access
error es terminal. Tara ausente o inválida exige tara, con mensajes distintos;
access error es terminal.

### Solución 7.6

El fallback puede coincidir sin que el diagnóstico coincida. Una instalación
nueva y una EEPROM corrupta requieren la misma salida segura pero acciones de
mantenimiento diferentes.

### Solución 7.7

Inicializar `output = 0x12345678`, preparar magic/CRC inválidos, llamar load,
esperar `INVALID` y afirmar que `output` conserva exactamente el centinela.

### Solución 7.8

La app no sabe si puede confiar en ningún byte necesario. Continuar podría
presentar un primer arranque falso o aplicar configuración parcial; el fallo
terminal evita esa ambigüedad.

---

## 8. Watchdog AVR y startup temprano

### Solución 8.1

Detecta que no se completan iteraciones antes del periodo. No detecta por sí
solo sensor desconectado con superloop vivo, peso incoherente, transición lógica
errónea ni CRC inválido.

### Solución 8.2

Capturar `MCUSR`, borrar flags/desactivar heredado, completar startup C/C++,
ejecutar `app_init`, habilitar watchdog y empezar `app_update` + kick.

### Solución 8.3

Para ejecutar el hook antes de la inicialización ordinaria y antes de
`main()`/`setup()`, evitando un segundo reset por watchdog heredado.

### Solución 8.4

`naked` elimina prólogo/epílogo, por lo que el compilador no conserva registros
ni genera retorno convencional. Debe contener una secuencia muy simple y dejar
que el linker continúe hacia la siguiente sección de init.

### Solución 8.5

Para que el runtime no borre a cero el valor capturado antes de que la
aplicación pueda consultarlo tras iniciar la consola.

### Solución 8.6

Porque el hardware puede dejar varios flags simultáneamente. Una máscara puede
representar `POWER_ON | BROWN_OUT`; un enum exclusivo perdería uno.

### Solución 8.7

Se publican los bits `HAL_RESET_CAUSE_POWER_ON` y
`HAL_RESET_CAUSE_BROWN_OUT`, y la app imprime una línea para ambas causas.

### Solución 8.8

Mientras `WDRF` esté activo, el AVR fuerza el bit de habilitación del watchdog.
Borrarlo es parte de la secuencia necesaria para que `wdt_disable()` tenga
efecto.

---

## 9. Alimentación y validación del watchdog

### Solución 9.1

Inmediatamente después de retornar una llamada completa a `app_update()` y
antes de comenzar la siguiente.

### Solución 9.2

Timer1 puede seguir interrumpiendo mientras `app_update()` está atrapado. La
ISR alimentaría el watchdog y ocultaría el bloqueo del flujo principal. La
regularidad de la ISR empeora, no mejora, esa capacidad diagnóstica.

### Solución 9.3

Porque es un estado vivo que actualiza salidas y retorna. Resetearlo
automáticamente mezclaría política de dominio con watchdog y podría provocar
un boot loop sin indicación persistente.

### Solución 9.4

`nanoatmega328new_watchdog_validation` y
`nanoatmega328new_arduino_watchdog_validation`.

### Solución 9.5

Impide que botones retenidos al arrancar o a través del reset activen de nuevo
el bloqueo antes de que el usuario haya realizado un ciclo consciente de
liberar y pulsar.

### Solución 9.6

`app_update()` retorna; el hook detecta ambos botones; imprime el aviso; entra
en bucle infinito; no se alcanza `kick`; transcurre el watchdog; hardware
resetea; `.init3` desactiva el heredado; comienza startup seguro.

### Solución 9.7

El timestamp nuevo aparece después del reset, ejecución de bootloader,
inicialización y transmisión del encabezado. Mide watchdog más todo ese camino,
no solo el contador interno de dos segundos.

### Solución 9.8

Pasa que el watchdog causó resets con el periodo esperado y el sistema se
restauró. No pasa que la aplicación pueda identificar la causa: ningún flag
soportado sobrevivió al bootloader hasta `.init3`.

---

## 10. Validación eléctrica y física

### Solución 10.1

Puede tomar niveles arbitrarios por ruido y simular readiness. Entonces se
leen bits sin sentido o se declara recovery por un LOW espurio; la inyección ya
no representa de forma determinista «sensor no listo».

### Solución 10.2

`I = V/R = 5/10000 = 0.0005 A = 0.5 mA`.

### Solución 10.3

Así, al separar el conductor del HX711 la resistencia sigue conectada a D2 y
mantiene la entrada HIGH. Si se quedase en el lado retirado, D2 volvería a
flotar.

### Solución 10.4

Demuestra una desconexión digital fail-high y permite un timeout reproducible.
No detecta todos los hilos del puente, saturación analógica ni coherencia del
peso recuperado.

### Solución 10.5

Supera el mínimo por unos `22.50 us`, aproximadamente un margen del 37.5%
respecto a 60 us. La condición especificada se cumple.

### Solución 10.6

El fake conoce llamadas lógicas, no tensiones, overshoot, anchura del pulso ni
el comportamiento eléctrico del módulo y cableado reales.

### Solución 10.7

`5 + 1 + 1 + 2 + 5 + 2 = 16`.

### Solución 10.8

Ready prueba que existe una nueva conversión digital, no que varias lecturas
sean mutuamente coherentes ni que el puente mecánico y analógico estén sanos.
Esa plausibilidad pertenece a robustness.

---

## 11. Tests, builds y evidencia

### Solución 11.1

13 suites, 307 tests y cero fallos.

### Solución 11.2

`native_app_fault`.

### Solución 11.3

Observan outputs y colaboraciones públicas. Así fijan conducta sin acoplarse a
la representación interna; el enum podría reorganizarse conservando el
contrato y los tests seguirían siendo pertinentes.

### Solución 11.4

230 bytes de SRAM estática y 17738 bytes de flash.

### Solución 11.5

`840 / 16898 * 100 ≈ 4.97%`. Es crecimiento respecto al binario anterior, no
porcentaje de la flash total.

### Solución 11.6

Que las configuraciones direct AVR, Arduino y dos builds deliberados son
compilables con sus filtros, tipos y dependencias; además permite medir tamaño.
No demuestra comportamiento físico.

### Solución 11.7

Rollover: test nativo. SRAM: build. Duración HIGH: osciloscopio. Ausencia de
UART replay: prueba física integrada, apoyada además por tests nativos.

### Solución 11.8

Los tests usan fakes y no contienen el periférico, el resistor ni los niveles
reales. Esas propiedades necesitan compilación de target y validación física.

---

## 12. EEPROM actual, `update` y CRC

### Solución 12.1

Lee el byte existente y evita el ciclo de programación cuando ya coincide con
el nuevo valor.

### Solución 12.2

Reduce el número de ciclos, pero cada byte cambiante sigue escrito en la misma
dirección física. Wear leveling cambia de slot para repartirlos.

### Solución 12.3

`100000/día`: 100000 días ≈ 274 años; 10000 días ≈ 27.4 años; 1000 días ≈
2.74 años; 100 días para 1000 escrituras diarias.

### Solución 12.4

La especificación se aplica por celda. Doce bytes se programan en paralelo
conceptual como doce celdas distintas; no consumen doce ciclos de una misma
celda por guardar un registro.

### Solución 12.5

Detecta que los campos protegidos no forman el mismo conjunto que se usó para
calcular el CRC, debido a corrupción, formato incorrecto o escritura parcial.

### Solución 12.6

Porque ya se estaba destruyendo el slot anterior. Al arrancar se sabe que el
nuevo conjunto es inválido, pero no existe otra copia de los bytes anteriores.

### Solución 12.7

La celda del LSB será la más caliente porque cambia en la mayoría de commits.
Magic y versión pueden permanecer iguales y `update` omitirlas; CRC también
cambiará con frecuencia. El struct no se desgasta uniformemente.

### Solución 12.8

Las escrituras son manuales y poco frecuentes, ya se evitan bytes idénticos y
la endurance supera ampliamente el uso previsto. Cambiar formato introduce
migración y nuevos fallos. Es mejor rediseñarlo cuando `v1.5` conozca todos los
nuevos parámetros.

---

## 13. Diseño A/B transaccional

### Solución 13.1

Magic/formato, versión, secuencia, payload, CRC y una marca de commit o estado
publicada al final.

### Solución 13.2

Se escribe el slot inactivo como no comprometido, después cuerpo y CRC, se
verifica y al final se publica. Antes del último paso el loader lo ignora y
conserva el slot anterior.

### Solución 13.3

En todos los cortes anteriores a publicar, el destino es inválido/no committed
y se carga el origen. Tras publicar y con CRC válido, se carga el destino. Si
la publicación se corrompe, se vuelve al origen.

### Solución 13.4

Un corte entre invalidar el anterior y publicar el nuevo dejaría ambos
inválidos. El anterior es la red de seguridad hasta que el sucesor es completo.

### Solución 13.5

A, secuencia 41. La secuencia 42 no puede competir porque B no es válido.

### Solución 13.6

Conservar el último commit. Duplicar slots reparte algo el desgaste, pero el
riesgo más cercano del slot único es perder la configuración anterior ante un
corte a mitad de reescritura.

### Solución 13.7

A/B consume 32 bytes. Ocho slots consumen 128 bytes, cuatro veces más.

### Solución 13.8

Usar magic y versión nuevos en una región distinta, intentar primero cargar el
formato nuevo y, si no existe, validar el antiguo y escribir una vez el nuevo.
No se reutiliza la misma magic para dos layouts.

---

## 14. Wear leveling circular

### Solución 14.1

Es rotar los registros válidos entre varias posiciones físicas para que las
actualizaciones no recaigan siempre sobre las mismas celdas.

### Solución 14.2

Idealmente `80000 / 8 = 10000` commits por slot.

### Solución 14.3

Una dirección global cambiaría en todos los commits y volvería a ser la celda
más caliente, anulando parte del reparto. Al viajar con el slot, su desgaste
también rota.

### Solución 14.4

En orden temporal: `0xFFFFFFFE`, `0xFFFFFFFF`, `0`, `1`. La resta modular
interpreta cero como posterior a `0xFFFFFFFF` cuando la distancia es pequeña.

### Solución 14.5

Escanear los ocho; descartar erased, marca no publicada, magic/version
incorrectos y CRC inválidos; entre los cinco válidos elegir el más reciente
mediante comparación modular; su sucesor físico será el próximo destino.

### Solución 14.6

Que dos candidatos válidos no estén separados por `2^31` o más actualizaciones.
En un anillo pequeño con pocos slots válidos simultáneos, esa hipótesis es
razonable y debe documentarse.

### Solución 14.7

El slot único concentra todos los cambios; A/B los reparte aproximadamente a
mitades; el anillo de ocho los distribuye aproximadamente en octavos. La
distribución exacta por byte depende de qué campos cambien y de la política
`update`.

### Solución 14.8

Elegiría A/B. Los cambios anuales no justifican un anillo completo, pero A/B
protege mejor el último valor frente a corte mientras se escriben varios
parámetros. La decisión se basa en atomicidad práctica, no en endurance.

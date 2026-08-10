# Soluciones — Lección 20

Estas respuestas son modelos razonados. Una formulación diferente puede ser
correcta si conserva el estado, el orden de eventos y los límites de evidencia.

## 1. Historia y problema

### Solución 1.1

Parte de `v1.1-safe-startup-tare`, termina en el merge `a89ea34` y el tag es
`v1.2-non-blocking-application`.

### Solución 1.2

Son 13: `1c42e7e`, once commits de la rama desde `25239f0` hasta `f802bdf` y el
merge `a89ea34`.

### Solución 1.3

El tag apunta inmutablemente a `a89ea34`. `1b91d9f` se creó después sobre
`main`; corrige la documentación que describe la release, pero sus bytes no
pueden aparecer dentro de un commit anterior sin mover el tag o reescribir
historia. Deliberadamente no se hizo ninguna de esas dos cosas.

### Solución 1.4

`scale_init()` esperaba readiness; `scale_tare()` reunía todas las muestras;
`scale_read_net_counts()` reunía todas las muestras de calibración.

### Solución 1.5

La ISR podía producir bytes en el ring buffer, pero el contexto principal no
retornaba a `app_update()` para interpretarlos. La recepción de bajo nivel
continuaba; la política de aplicación, los botones y las transiciones seguían
detenidos.

### Solución 1.6

Restaurar añade un commit visible que reintroduce el archivo y conserva la
secuencia real. Reescribir modifica commits ya creados para presentar otra
historia, cambia hashes y puede afectar ramas compartidas.

### Solución 1.7

La duración ideal es `20 / 10 = 2 s`. Entre conversiones hay unos `100 ms`,
por lo que llamadas acotadas de hasta 2 ms dejan oportunidades repetidas para
observar la orden. No se garantiza una frecuencia exacta porque otras acciones
síncronas e interrupciones también consumen tiempo, pero ya no existe la espera
continua de dos segundos.

### Solución 1.8

El valor inventado no pertenecía al contrato del enum y podía depender de la
representación del compilador. Eliminarlo reduce una cifra, pero evita afirmar
una garantía ilegítima y concentra la suite en estados alcanzables.

---

## 2. Modelo cooperativo

### Solución 2.1

Ninguna función de aplicación espera una conversión futura ni recoge varias
conversiones en una llamada. Cada pasada conserva progreso, realiza una unidad
acotada y retorna. No promete asincronía total de EEPROM, UART TX o de una
transferencia HX711 ya lista.

### Solución 2.2

Duración total es el tiempo hasta completar las 20 muestras; latencia es el
tiempo hasta observar y responder a una entrada; tiempo de CPU por iteración es
cuánto permanece una llamada antes de devolver el control.

### Solución 2.3

El `while (true)` de `main_avr.cpp` sigue llamando repetidamente a
`app_update()`.

### Solución 2.4

Una función bloqueante mantiene contadores, suma y punto de ejecución en su
pila mientras sigue activa. Al retornar entre pasos, esa pila desaparece; el
progreso debe guardarse en variables estáticas y un estado explícito.

### Solución 2.5

Esperar DOUT y el `for` de 20 son bloqueos eliminados. Leer una transferencia
ya lista y una escritura EEPROM acotada son operaciones síncronas aceptadas en
el alcance actual.

### Solución 2.6

`start`, `update`, `take` y `cancel`.

### Solución 2.7

Guardar `state = ON` y `started = millis()` al iniciar. En cada update mantener
la salida activa y, si `now - started >= 5000`, apagarla y pasar a `IDLE`.
Cada llamada retorna inmediatamente.

### Solución 2.8

La duración depende de la tasa del sensor. Es no bloqueante si entre muestras
retorna y atiende el superloop. Puede tardar dos segundos sin retener una sola
llamada durante esos dos segundos.

---

## 3. Estados de aplicación

### Solución 3.1

Startup: `STARTUP_WAIT_FOR_SCALE`, `STARTUP_LOAD_CONFIGURATION`. Idle:
`TARE_REQUIRED`, `NORMAL_OPERATION`. Muestreo: `TARE_SAMPLING`. Calibración:
`CALIBRATION_WAITING_FOR_ZERO`, `ZERO_SAMPLING`, `WAITING_FOR_MASS`,
`MASS_SAMPLING`. Resultado: `RESULT_PATTERN`. Fallo: `FAULT`.

### Solución 3.2

En espera no hay operación de sensor activa y se acepta confirmación. En
sampling ya existe una colección, solo se admite cancelación y se avanza una
muestra preparada. Comparten propósito general, pero tienen contratos de
entrada y progreso distintos.

### Solución 3.3

`TARE_REQUIRED` y `NORMAL_OPERATION` son los estados idle, pero solo
`NORMAL_OPERATION` autoriza lectura y nivel normal.

### Solución 3.4

Durante calibración o resultado el estado global deja de ser `NORMAL`, aunque
la tara puede seguir siendo válida. Ese hecho decide el estado idle al que se
regresa y no puede deducirse siempre del estado temporal actual.

### Solución 3.5

`tare_return_state` recuerda el idle previo a una tara. `state_after_result`
recuerda la continuación concreta cuando finaliza un patrón temporal.

### Solución 3.6

Obligaría a duplicar combinaciones de contexto y representación. Varios estados
usan el mismo modo TARE, y un modo visual no expresa persistencia, entradas o
medición. Se produciría una explosión de estados acoplados a los LED.

### Solución 3.7

`STARTUP_WAIT` → `STARTUP_LOAD` → `NORMAL` → orden `t` → `TARE_SAMPLING` → `q`
antes de otra muestra → cancelar recolector → `NORMAL` con el offset previo.

### Solución 3.8

Una formulación válida: el nivel normal solo puede actualizarse cuando
`tare_available` es verdadero y `app_state == NORMAL_OPERATION`; si la tara no
está disponible, la medida se invalida y `level_indicator` no posee los LED.

---

## 4. Recolector incremental

### Solución 4.1

`IDLE`, `IN_PROGRESS`, `COMPLETE` y `ERROR`.

### Solución 4.2

La FSM de `scale` cuenta y promedia lecturas sin saber su finalidad. La de
`app` decide si son tara, cero o masa, qué entradas aceptar y cuándo persistir o
aplicar el resultado.

### Solución 4.3

Rechaza cero muestras y un start cuando el recolector no está `IDLE`.

### Solución 4.4

Si no está en progreso retorna. Si DOUT no está listo retorna. Solo existe una
llamada a `hx711_read_raw` en el camino restante y después la función termina;
no hay bucle que vuelva a ese punto.

### Solución 4.5

Permiten que el consumidor observe el resultado en una iteración posterior. Si
volvieran automáticamente a IDLE, la finalización o el error podría perderse.

### Solución 4.6

Solo escribe la salida si el puntero es válido y el estado es COMPLETE. Copia
el promedio y después resetea. Ante precondición fallida no publica nada ni
consume el estado completo.

### Solución 4.7

Tras 100: sum 100, collected 1, IN_PROGRESS. Tras 103: 203, 2,
IN_PROGRESS. Tras 98: 301, 3, IN_PROGRESS. Tras 101: 402, 4, COMPLETE.
Promedio entero `402 / 4 = 100`.

### Solución 4.8

No sabe si las muestras representan cero, masa de referencia u otra función;
tampoco conoce EEPROM ni el checkpoint requerido. Aplicar el offset mezclaría
mecanismo de adquisición con política transaccional.

---

## 5. Tipos, suma y tiempo

### Solución 5.1

HX711: `-8 388 608` a `8 388 607`. `uint8_t`: `0` a `255`.

### Solución 5.2

Mínimo acumulado `-8 388 608 × 255 = -2 139 095 040`, mayor que
`INT32_MIN`. Máximo `8 388 607 × 255 = 2 139 094 785`, menor que
`INT32_MAX`.

### Solución 5.3

Podrían solicitarse hasta 65 535 extremos; la suma superaría ampliamente 32
bits y el overflow signed sería comportamiento indefinido. Habría que limitar
el count o ampliar el acumulador, por ejemplo a `int64_t`.

### Solución 5.4

`SCALE_STARTUP_TIMEOUT_MS = 2000` y
`SCALE_SAMPLE_COLLECTION_TIMEOUT_MS = 5000`.

### Solución 5.5

La resta modular es `0x00000100 - 0xFFFFFF00 = 0x00000200`, es decir 512 ms.

### Solución 5.6

Se quiere limitar el tiempo total. Reiniciarlo permitiría que una secuencia
intermitente extremadamente lenta continuase indefinidamente mientras cada
muestra individual apareciese antes de su plazo.

### Solución 5.7

Gana COMPLETE: se procesa el estado del recolector y retorna antes de evaluar
timeout. Solo si continúa IN_PROGRESS se compara el elapsed.

### Solución 5.8

Con `>` el error ocurriría una iteración después del instante exacto; `>=`
define el deadline como el primer instante no inferior al límite. Los tests
fijan esta semántica.

---

## 6. Startup y fault

### Solución 6.1

Configura el HX711 y reinicia el estado de `scale`; ya no espera la primera
conversión mediante `hx711_wait_ready()`.

### Solución 6.2

`app_init` entra en `STARTUP_WAIT`. Un update observa readiness y cambia a
`STARTUP_LOAD`, retornando. El update siguiente carga y aplica registros una
vez y termina en `NORMAL` si la tara valida.

### Solución 6.3

Para que una conversión disponible exactamente en el deadline cuente como
éxito. Si se comprobase tiempo primero, el mismo estado físico sería declarado
fallo por el orden interno del software.

### Solución 6.4

Fallo inmediato de `scale_init`, timeout de la primera conversión o factor
activo inválido durante carga.

### Solución 6.5

Se invalida `measurement_available`, se cancela colección, se resetea nivel y
el indicador pasa a FAULT con HIGH intermitente.

### Solución 6.6

Mejora porque el superloop sigue retornando, actualiza el patrón y responde a
UART. Continúa siendo latched: no diagnostica categorías detalladas ni intenta
recuperación; exige reset.

### Solución 6.7

Preparar storage con valores válidos; ejecutar varios updates no ready y
comprobar cero loads; activar ready; ejecutar un update y aún comprobar cero;
ejecutar el siguiente y comprobar un load de cada registro; ejecutar más y
comprobar que los contadores permanecen en uno.

### Solución 6.8

Su significado nació cuando el producto todavía no estaba operativo. Conservar
`t` o `c` podría iniciar una operación inesperada justo al entrar en normal,
quizá segundos después de la intención del usuario.

---

## 7. Tara cooperativa

### Solución 7.1

`NORMAL_OPERATION` y `TARE_REQUIRED`. El valor recuerda cuál debe restaurarse
si la operación se cancela o falla.

### Solución 7.2

Invalidar medida y recordar retorno; start del recolector; timestamp y modo
TARE; updates de cero/una muestra; take del promedio; save con verificación;
set del offset; marcar tara válida; volver a normal.

### Solución 7.3

Una cancelación ya pendiente debe impedir cualquier efecto adicional. Leer
primero consumiría una muestra después de la intención de cancelar y podría
completar/publicar la operación en la frontera.

### Solución 7.4

`q`/`Q` por UART o una nueva pulsación debounced de D4.

### Solución 7.5

Se consumen, se rechazan con el mensaje de tara en progreso y no se ejecutan al
terminar. D8 se muestrea y su hold queda suprimido.

### Solución 7.6

`v1.1` aplicaba el candidato en `scale_tare()` y guardaba después, por lo que un
save fallido requería restaurar. `v1.2` mantiene el candidato privado, guarda y
solo entonces aplica; un fallo deja runtime intacto.

### Solución 7.7

Desde NORMAL, cancel/error vuelven a NORMAL con offset previo; success guarda y
aplica candidato y termina NORMAL. Desde TARE_REQUIRED, cancel/error vuelven a
TARE_REQUIRED sin habilitar medida; success guarda/aplica y termina NORMAL.

### Solución 7.8

El único slot puede quedar parcialmente escrito e inválido si se corta la
alimentación. Read-back verifica una operación completada con alimentación, no
mantiene una copia atómica anterior.

---

## 8. Calibración cooperativa

### Solución 8.1

`WAITING_FOR_ZERO` → `ZERO_SAMPLING` → `WAITING_FOR_MASS` → `MASS_SAMPLING`.

### Solución 8.2

Fuera exige hold de 3 s para iniciar. En espera de cero, una pulsación confirma
el vacío; en espera de masa confirma la referencia. Durante sampling D8 no
confirma nada y se suprime.

### Solución 8.3

El candidato de cero se guarda y verifica antes de avanzar. Desde ese punto es
una tara válida independiente; cancelar la masa no debe borrar un cero correcto
ya persistido.

### Solución 8.4

Durante cero incompleto no hay nuevo registro ni offset aplicado. Después del
checkpoint, la nueva tara permanece y solo se conserva el factor antiguo al
cancelar la segunda fase.

### Solución 8.5

`net = -104318 - (-172702) = 68384`. Factor `68384 / 1500 =
45.589333... counts/g`, aproximadamente `45.589333`.

### Solución 8.6

`fabsf(net_counts) < MINIMUM_CALIBRATION_SIGNAL_COUNTS`, actualmente 5000.

### Solución 8.7

El signo depende del cableado y un negativo convierte correctamente. Cero o
magnitud casi cero sería divisor inválido/inestable; NaN e infinito no
representan un factor físico utilizable.

### Solución 8.8

La API usada para validar también aplica el factor. Si el save posterior falla,
runtime ya cambió y debe restaurarse el valor anterior. Separar validate de set
permitiría publicar tarde.

---

## 9. Entradas, debounce y resultados

### Solución 9.1

`Result indication is active.`

### Solución 9.2

Para conocer que una pulsación nació en ese contexto y marcar toda ella como
suprimida. Si no se muestrease, podría aparecer después como una pulsación larga
válida.

### Solución 9.3

Raw pasa a LOW durante resultado, pero stable sigue HIGH mientras corre
debounce. Una supresión basada solo en stable cree que no hay pulsación. Tras
salir del resultado, LOW se vuelve estable y el hold empieza como si fuese
nuevo.

### Solución 9.4

El primero evita emitir dos veces un hold válido. El segundo declara inválida
toda la pulsación actual porque comenzó o fue consumida en otro estado.

### Solución 9.5

Un HIGH instantáneo puede ser rebote. Rehabilitar antes permitiría que la misma
pulsación física se rearmase y generase un evento posterior.

### Solución 9.6

La entrada del límite debe consumirse íntegramente con la política de resultado.
Si se ejecutase el nuevo estado en la misma pasada podría reinterpretarse como
orden idle.

### Solución 9.7

Una respuesta válida debe reflejar: startup rechaza todo; tara y masa aceptan
q/D4 como cancelación y rechazan el resto; result rechaza y suprime todo; normal
acepta comandos, hold D4 para tara y hold D8 para calibración.

### Solución 9.8

Órdenes obsoletas podrían ejecutar segundos después, cambiar de significado al
cambiar el estado o encadenar operaciones no confirmadas. También se acumularían
finales de línea/repeticiones y se dificultaría establecer prioridad y rollback.

---

## 10. Orden, LED y concurrencia

### Solución 10.1

`operation_indicator_update()`.

### Solución 10.2

Normal: `level_indicator`. Tara: `operation_indicator` en modo TARE. Error:
`operation_indicator` con patrón temporal ERROR.

### Solución 10.3

La escritura normal sobrescribiría parte o toda la combinación de LED del
patrón, haciendo que destellos, colores o conteo visible no correspondiesen al
estado operacional.

### Solución 10.4

El contexto principal, ISR de recepción USART y la ISR de Timer1; además las
secciones críticas controlan breves exclusiones de interrupciones.

### Solución 10.5

Solo un estado se procesa secuencialmente en cada llamada. No hay tareas con
pilas separadas ni ejecución simultánea; la FSM decide qué código corre en el
mismo hilo principal.

### Solución 10.6

El mismo update podría tratar botones o medida normal bajo un estado que acaba
de cambiar, consumir una muestra prematuramente o disputar LED. El retorno hace
que el nuevo estado comience limpiamente en otra iteración.

### Solución 10.7

Primero indicador; luego busy states con retorno; consola; retorno si inició
busy; calibración/botones; validar tara; medida; nivel; impresión. Cada retorno
evita que dos propietarios o políticas actúen en la misma pasada.

### Solución 10.8

Bloqueo es permanecer esperando una condición externa. Retornar después de una
unidad acotada libera el superloop; los retornos tempranos son el mecanismo que
mantiene la cooperación.

---

## 11. Tests y fakes

### Solución 11.1

269 tests en 11 suites, todos pasan.

### Solución 11.2

La nueva suite añade 48, pero `native_scale` elimina/reemplaza casos de APIs
bloqueantes y su inventario neto baja en cuatro respecto a la suma previa.
Resultado global: `225 + 44 = 269`.

### Solución 11.3

Por ejemplo scale, reloj, consola, botones, tare storage, calibration storage,
operation indicator y level indicator.

### Solución 11.4

Observando efectos: modo LED, llamadas a start/update/cancel, texto UART,
permiso de lectura normal, valores guardados y transiciones que admiten o
rechazan eventos.

### Solución 11.5

Permite probar que una iteración llama cero o una vez al mecanismo y que no hay
un bucle oculto en app que intente completar varias muestras.

### Solución 11.6

Iniciar tara; fijar tiempo exactamente a 5000; hacer que el fake devuelva
COMPLETE y un promedio; ejecutar update; verificar save y set del candidato,
ausencia de cancel/error y estado normal.

### Solución 11.7

El hook encola `t` durante save. Tras completar, comprobar que save y set
ocurrieron una vez, el buffer quedó vacío, no comenzó una segunda colección, no
apareció otro `Taring...` y el siguiente update sigue normal.

### Solución 11.8

Detecta que una suite o tests conocidos desaparecieron. Todas las aserciones de
un subconjunto restante podrían pasar mientras se hubiese omitido cobertura
entera del comando de ejecución.

---

## 12. Builds, memoria y evidencia física

### Solución 12.1

AVR directo: 217 B SRAM y 16 898 B flash. Arduino: 226 B SRAM y 17 194 B
flash.

### Solución 12.2

Arduino usa 9 B más de SRAM y 296 B más de flash.

### Solución 12.3

La cifra no incluye máximo de pila. El rediseño cambia globals, locales vivos,
profundidad de llamadas e interacción con ISR. Hace falta medir o analizar esas
partes antes de concluir el peor caso total.

### Solución 12.4

Diez de diez.

### Solución 12.5

Readiness y tasa del HX711 real, conexión de D4/D8/LED, persistencia tras corte
real, fuerza/carga física y experiencia temporal visible.

### Solución 12.6

Los fakes controlan valores digitales y llamadas. No modelan soldaduras,
alimentación, ruido, mecánica, cableado ni deriva. Esas propiedades requieren
hardware y otras mediciones.

### Solución 12.7

Llenar SRAM libre con un patrón antes del escenario, ejecutar peores rutas y
buscar hasta dónde fue sobrescrito. Añade una medida dinámica de pila para los
escenarios ejecutados, aunque no prueba rutas que no se hayan ejercitado.

### Solución 12.8

Los comentarios educativos cambian bytes de flash, números de línea y quizá
optimización. Las cifras oficiales corresponden al árbol exacto del tag sin
anotaciones.

---

## 13. Diseño, invariantes y diagnóstico

### Solución 13.1

Ejemplos: una lectura por update; cancelar antes de muestrear; aplicar tara tras
save; no medir sin tara; estados terminales sticky; entrada busy descartada;
hold suprimido hasta liberar; progreso gana en deadline.

### Solución 13.2

`scale` implementa el mecanismo de reunir y promediar. `app` decide cuándo
iniciar, qué cancela, qué timeout usa, qué significa el promedio y cuándo
persistir/aplicar.

### Solución 13.3

Polling es simple, determinista y suficiente a 10 SPS; consume algunas
consultas baratas. Una interrupción reduce polling pero añade configuración de
pin, concurrencia, flags compartidos y pruebas de ISR, sin eliminar la máquina
de estados superior.

### Solución 13.4

Ganaría planificación y separación temporal de tareas futuras. Costaría flash,
RAM de pilas, sincronización, prioridades y complejidad. No resolvería por sí
solo la transacción ni una función que bloquea dentro de su propia tarea.

### Solución 13.5

Por ejemplo `bool scale_calibration_factor_is_valid(float)` pura y
`void scale_set_validated_calibration_factor(float)`, o un `set` solo después de
validar mediante una función separada. App valida candidato, guarda, verifica y
entonces aplica.

### Solución 13.6

La cooperación funciona porque UART responde entre muestras. Sin embargo, el
timeout total de 5000 ms debería terminar la colección con error antes de seis
segundos; si no ocurre, revisar timestamp, comparación y estado de update.

### Solución 13.7

Watchdog, recuperación detallada, doble slot EEPROM, filtrado/estabilidad,
outliers, compensación térmica, LoRa y análisis formal de pila, entre otros.

### Solución 13.8

Comprobar API start/update/take/cancel, ausencia de bucles de espera, una lectura
máxima por update, acumulador sin overflow para 30, timeout total, cancelación
antes de sample, candidato privado, persistencia verificada antes de publicar,
política busy y tests de deadline/error/rollover/hardware.


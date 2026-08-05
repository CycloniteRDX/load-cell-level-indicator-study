# Soluciones — Lección 19

Estas respuestas son modelos razonados. Una formulación equivalente puede ser
correcta si conserva los estados, las condiciones de fallo y los límites de la
evidencia.

## 1. Historia y problema físico

### Solución 1.1

Parte de `v1.0-functional-prototype`, comienza con `5028d3f` y termina en
`v1.1-safe-startup-tare`, cuyo merge es `79e47a6`.

### Solución 1.2

Son 17: commit y merge del roadmap, catorce commits de la rama funcional y el
merge final.

### Solución 1.3

`5028d3f` añade documentación de continuidad; `28b4b40` la integra mediante un
merge. Ninguno modifica el firmware funcional.

### Solución 1.4

Inicializaba, esperaba tres segundos, medía automáticamente la carga actual como
tara y empezaba a medir. Si ya había producto, ese producto se convertía en
cero.

### Solución 1.5

La lectura cumple `raw = offset + carga`. Tras el reset se conocen el total y el
factor, pero siguen desconocidos offset y carga. Una ecuación no determina dos
incógnitas sin una referencia previa o una condición física confirmada.

### Solución 1.6

El retardo puede permitir que la señal deje de oscilar, pero no demuestra que
la carga sea cero. Una carga presente y estable sigue produciendo una tara
incorrecta.

### Solución 1.7

Cuentas netas correctas: `238000 - 170000 = 68000`. Peso:
`68000 / 45.5 ≈ 1494.51 g`. Con tara errónea: `238000 - 238000 = 0`, por tanto
`0 g`.

### Solución 1.8

La aplicación solo publica peso y nivel cuando una tara fue restaurada desde un
registro válido o medida, guardada y verificada deliberadamente.

---

## 2. Conceptos y estado de arranque

### Solución 2.1

La lectura bruta es la salida del ADC; la tara es la lectura correspondiente al
cero operacional; la calibración es el factor que convierte cuentas netas en
gramos.

### Solución 2.2

Describen propiedades distintas. Cambiar el cero no cambia la sensibilidad del
puente, y cambiar cuentas/gramo no redefine qué montaje vacío constituye cero.
También deben poder validarse, guardar y borrar de forma independiente.

### Solución 2.3

Si load devuelve `true`, se aplica el offset y se permite medir. Si devuelve
`false`, se entra en `TARE_REQUIRED`, se deshabilita nivel normal y se espera
una tara deliberada o la etapa de cero de calibración.

### Solución 2.4

Cero es un offset válido. Además, un valor no nulo puede seguir en RAM después
de invalidar el registro. La validez es un estado lógico, no una propiedad del
número.

### Solución 2.5

`tare_available` autoriza a usar una referencia de cero. `measurement_available`
indica que ya existe al menos una lectura de peso reciente bajo el estado
actual. Puede haber tara válida antes de la primera lectura.

### Solución 2.6

Desaparecen `hal_time_delay_ms(3000UL)` y la llamada automática a
`perform_tare()` durante el arranque.

### Solución 2.7

Inicializar; cargar calibración; intentar cargar tara; si valida, aplicarla y
habilitar medida; si no, resetear nivel, activar `TARE_REQUIRED` y retornar al
superloop sin llamar a la actualización de peso.

### Solución 2.8

El offset puede ser antiguo, estar invalidado o no haber sido persistido. Solo
`tare_available`, reconstruido mediante validación o éxito transaccional,
autoriza su uso.

---

## 3. Formato del registro

### Solución 3.1

Magic de 4 bytes, versión de 2, offset firmado de 4 y CRC de 2: 12 bytes.

### Solución 3.2

`54 41 52 45`, que corresponde a `T A R E`.

### Solución 3.3

Magic identifica el tipo de registro y versión selecciona el contrato binario.
No prueban integridad completa, actualidad del dato, intención del operador ni
autenticidad criptográfica.

### Solución 3.4

Una `struct` puede contener padding, tener otra alineación y depender de la
representación y endianness del compilador. El formato explícito fija offsets y
bytes independientemente del layout en RAM.

### Solución 3.5

El offset solo participa en una resta y el ADC puede producir cero o signos
según cableado y referencia. No es un divisor y no necesita rechazo por
magnitud, NaN o infinito porque es entero.

### Solución 3.6

`static_assert` exige que `int32_t` y `uint32_t` tengan cuatro bytes. El
preprocesador exige que el firmado use el rango de complemento a dos esperado
por el formato.

### Solución 3.7

`78 56 34 12`.

### Solución 3.8

`memcpy` copia la representación de objeto a un unsigned del mismo tamaño sin
recalcular el valor. Así conserva exactamente bits de signo y magnitud bajo las
precondiciones declaradas.

---

## 4. CRC y decode transaccional

### Solución 4.1

Inicial `0xFFFF`, polinomio `0x1021`, diez bytes protegidos: magic, versión y
offset.

### Solución 4.2

El CRC almacenado es el resultado que se compara. Incluirlo en el mismo cálculo
cambiaría el contrato y requeriría una técnica de residuo distinta; este formato
define explícitamente CRC sobre los campos de datos.

### Solución 4.3

No existe clave secreta. Cualquiera que modifique datos puede recalcular el CRC.
Sirve para corrupción accidental, no para autenticación adversarial.

### Solución 4.4

Puntero de bytes, puntero de salida, tamaño, magic, versión, CRC y finalmente
reconstrucción/publicación del offset.

### Solución 4.5

Permite validar todo antes de alterar el estado del llamador. Si falla un campo,
la salida conserva su valor previo.

### Solución 4.6

Continúa valiendo `123`; decode devuelve `false` antes de la asignación final.

### Solución 4.7

Por ejemplo, cambiar un bit de cualquiera de los cuatro bytes del offset y
dejar sin modificar el CRC. Magic y versión siguen siendo correctos, pero el
checksum calculado ya no coincide.

### Solución 4.8

Demuestra que encode y decode son compatibles entre sí para ese valor. No
demuestra que ambos implementen el layout externo correcto; podrían compartir
el mismo error. Hace falta comparar bytes con un vector conocido.

---

## 5. Layout y capacidad EEPROM

### Solución 5.1

Calibración usa 0–11 y tara 12–23.

### Solución 5.2

Evita duplicar el número 12 y expresa que tara comienza exactamente después del
registro anterior. El compilador mantiene la frontera interna coherente.

### Solución 5.3

24 bytes, direcciones 0 a 23.

### Solución 5.4

`size_t` es unsigned. Si `address` es mayor, la resta envuelve a un número muy
grande y la comparación de tamaño podría aprobar erróneamente una región fuera
de capacidad.

### Solución 5.5

Primero `address <= capacity`; después `record_size <= capacity - address`.
La primera hace segura la resta de la segunda.

### Solución 5.6

No. La dirección compilada se movería, pero los bytes ya almacenados seguirían
en su posición antigua. Harían falta versión, migración o invalidación
deliberada.

### Solución 5.7

`12 > 20` es falso, por lo que la resta es segura. Quedan `20 - 12 = 8` bytes;
`12 <= 8` es falso. Se rechaza la capacidad.

### Solución 5.8

Llenar la región de calibración y bytes vecinos con sentinelas, guardar y borrar
tara y verificar byte a byte que solo cambian 12–23 o, para clear, 12–15.

---

## 6. Load, save y clear

### Solución 6.1

Validar puntero y capacidad, leer 12 bytes desde la dirección de tara, decodificar
a una variable local y publicar la salida.

### Solución 6.2

Conserva el valor anterior del llamador ante lectura fallida, magic, versión o
CRC inválidos. La capa mantiene la misma semántica de publicación tardía que el
codec.

### Solución 6.3

Write, read-back, decode de lo leído y comparación del offset verificado con el
solicitado.

### Solución 6.4

Detecta que se haya escrito otro registro válido con un offset distinto, por
ejemplo por un fake corruptor, error de dirección o interferencia coherente que
casualmente conserva un CRC válido.

### Solución 6.5

Un corte puede dejar el único slot parcialmente escrito e inválido. Read-back
solo verifica una operación que llegó a completarse mientras el equipo seguía
alimentado; no conserva automáticamente la versión anterior.

### Solución 6.6

Los cuatro bytes del magic, direcciones 12–15.

### Solución 6.7

Decode compara el magic antes de usar versión, offset o CRC. Con magic cero el
registro completo es inválido aunque sobrevivan bytes antiguos.

### Solución 6.8

Dos slots contienen magic, versión, generación, payload y CRC. Se escribe el
slot inactivo, se verifica y en arranque se elige el registro válido con la
generación más reciente usando una comparación preparada para rollover.

---

## 7. API y semántica de `scale`

### Solución 7.1

`void scale_set_offset(int32_t)`, `bool scale_tare(void)` e
`int32_t scale_get_offset(void)`.

### Solución 7.2

Set restaura un valor conocido sin sensor. Tare recopila `TARE_SAMPLES`, calcula
un candidato y lo aplica solo si termina correctamente.

### Solución 7.3

`long` cambia de tamaño según plataforma. `int32_t` fija el mismo ancho y signo
que el ADC, el codec y la API persistente.

### Solución 7.4

Las lecturas se acumulan en `new_tare_offset`. La variable miembro no se asigna
hasta que el promedio completo devuelve éxito, por lo que un fallo intermedio
no publica el candidato parcial.

### Solución 7.5

`false`, conservando exactamente el offset anterior.

### Solución 7.6

Restaurar debe ser una asignación de estado persistido. Si leyese el HX711,
volvería a depender de la carga actual y podría reintroducir el fallo de
arranque.

### Solución 7.7

Cuentas netas: `1250 - 1000 = 250`. Peso: `250 / 50 = 5 g`.

### Solución 7.8

`scale` no conoce si el valor vino de EEPROM validada, si el operador confirmó
recipiente vacío o si save funcionó. Esa política coordina varias capas y
pertenece a `app`.

---

## 8. Transacción de aplicación

### Solución 8.1

Offset anterior, validez anterior y modo operacional al que debe regresar el
indicador.

### Solución 8.2

Guardar estado previo, mostrar TARE, medir promedio, obtener candidato, escribir
y verificar EEPROM, marcar tara válida, invalidar medida antigua, resetear nivel,
mostrar éxito y descartar entrada acumulada.

### Solución 8.3

`scale_tare()` solo asigna al completar todas las muestras. Si devuelve `false`,
el miembro nunca cambió y ya contiene el valor anterior.

### Solución 8.4

En ese punto `scale_tare()` sí terminó y aplicó el candidato en SRAM. Si no se
deshace, el runtime mediría con un cero que no sobrevivirá al reset.

### Solución 8.5

Se pone a `false` porque cualquier medida previa fue calculada con un contexto
anterior o porque la operación falló durante una transición. Debe obtenerse una
lectura nueva antes de publicar.

### Solución 8.6

Permite que el patrón temporal de error termine volviendo a NONE si había tara
o a TARE_REQUIRED si todavía faltaba.

### Solución 8.7

Con muestreo fallido, siempre se conserva offset y validez previos y no hay
save. Con muestreo correcto y save correcto se adopta candidato y validez true.
Con save fallido se restauran ambos valores previos, tanto si antes eran válidos
como si no.

### Solución 8.8

Se aplica en SRAM el candidato 200000, falla EEPROM y no se restaura. El equipo
mide con 200000 hasta reiniciar; después carga el antiguo 170000. El mismo estado
físico produciría dos pesos distintos antes y después del reset.

---

## 9. TARE_REQUIRED e indicadores

### Solución 9.1

TARE_REQUIRED es ausencia de cero válido; TARE es una operación en curso con
los LED encendidos; VERY_LOW es un nivel válido pequeño mostrado por el LED
bajo.

### Solución 9.2

Los tres LED parpadean juntos y lentamente, con una transición cada 1000 ms.

### Solución 9.3

Necesita alternancia visual indefinida, pero no debe bloquear el superloop como
un resultado finito. El usuario debe poder enviar `t`, iniciar calibración o
usar botones mientras el aviso continúa.

### Solución 9.4

Ambos módulos escriben los mismos LED. Si se activa TARE_REQUIRED y después se
resetea nivel, el reset sobrescribe el patrón. La secuencia correcta retira
primero la salida de nivel y aplica después el propietario operativo.

### Solución 9.5

El indicador debe recuperar `OPERATION_INDICATOR_TARE_REQUIRED`, no quedar
apagado ni volver a nivel normal.

### Solución 9.6

En `0` encendidos; `999` encendidos; `1000` apagados; `1999` apagados; `2000`
encendidos, suponiendo updates en esos instantes.

### Solución 9.7

Podría confundirse con equipo apagado, fallo de cableado o estado normal sin
salida. El patrón activo comunica que el firmware funciona pero requiere acción.

### Solución 9.8

En cada estado debe existir un único propietario lógico de la salida. Antes de
cederla se limpia el propietario anterior y después se aplica el nuevo; el orden
y las transiciones deben probarse integradamente.

---

## 10. Botones, consola y comandos

### Solución 10.1

La pulsación corta se ignora. Un hold debounced de al menos 3000 ms inicia una
única tara persistente.

### Solución 10.2

Es una operación de servicio desde una consola técnica y ya constituye una
acción explícita. También permite recuperar rápidamente TARE_REQUIRED sin
simular un hold físico.

### Solución 10.3

Invalida y verifica el magic del registro de tara, bloquea medición normal y
entra en TARE_REQUIRED. No modifica el registro de calibración.

### Solución 10.4

`x` borra la copia persistente de calibración, pero conserva el factor activo
hasta reset. `z` invalida inmediatamente la autoridad de tara aunque el número
permanezca en `scale`.

### Solución 10.5

D4 cancela calibración al presionarse. Sin supresión, seguir manteniendo la misma
pulsación después de volver a idle podría alcanzar tres segundos y disparar una
tara no solicitada.

### Solución 10.6

La máquina de debounce limpia `hold_event_reported` cuando comienza una nueva
pulsación estable después de liberar. La marca solo consume el ciclo actual.

### Solución 10.7

Un ejemplo válido: `t=0` flanco; `t=40` press confirmado y cancelación con
supresión; `t=3040` no hay hold; liberar; `t=3080` release estable; nueva presión;
tras nuevo debounce y 3000 ms aparece un hold.

### Solución 10.8

Cambiaría validez y propiedad de LED en mitad de una máquina de estados que está
estableciendo su propia tara. Rechazarlo evita transiciones ambiguas y mantiene
la calibración como única propietaria del proceso.

---

## 11. Calibración e interacción de estados

### Solución 11.1

Sí. La primera confirmación establece precisamente el cero físico, por lo que
puede crear una tara válida antes de solicitar la masa de referencia.

### Solución 11.2

Promedio de tara completo, save EEPROM, read-back, decode, comparación y
actualización de `tare_available`. Solo entonces cambia a WAITING_FOR_MASS.

### Solución 11.3

Se restaura el offset anterior y la validez anterior. La calibración permanece
esperando confirmación de cero y el indicador vuelve a ese modo tras el error.

### Solución 11.4

Persiste la tara nueva ya verificada. El factor de calibración anterior continúa
activo porque la etapa de masa no se completó.

### Solución 11.5

No se ha establecido tara, por lo que al cancelar se recupera TARE_REQUIRED y
la medición normal sigue bloqueada.

### Solución 11.6

Son propiedades independientes y la observación de recipiente vacío ya terminó
correctamente. Cancelar el cálculo de sensibilidad no invalida ese cero.

### Solución 11.7

Antes del cero: tara y factor previos, o TARE_REQUIRED si no había tara. Después
del cero: tara nueva persistente y factor previo. Tras completar: tara nueva y
factor nuevo persistentes.

### Solución 11.8

USART puede recibir mientras el superloop bloquea. Sin descarte, un segundo `c`
tecleado durante muestreo podría ejecutarse al terminar y avanzar a la masa
antes de que el operador la coloque.

---

## 12. Tests, build y evidencia

### Solución 12.1

Diez suites y 225 tests.

### Solución 12.2

`native_tare_record` tiene 20 y `native_tare_storage` 21.

### Solución 12.3

Button pasa a 11, operation indicator a 16 y scale a 36. Calibration storage
mantiene 40, pero se recompila y verifica bajo el layout compartido.

### Solución 12.4

Es un codec puro: recibe y produce arrays de bytes. Puede probarse llamando a
encode/decode directamente sin ninguna función `hal_storage_*`.

### Solución 12.5

Capacidad, conteos de read/write, direcciones, tamaños, contenido solicitado,
orden observable, fallos inyectados y preservación de bytes vecinos.

### Solución 12.6

No demuestran comportamiento eléctrico de EEPROM bajo pérdida real de tensión,
arranque por bootloader, alimentación, señal HX711 ni conservación del peso tras
un corte físico.

### Solución 12.7

`11 + 18 + 14 + 16 + 36 + 20 + 21 + 40 + 43 + 6 = 225`.

### Solución 12.8

El test nativo verifica lógica aislada host; el build AVR verifica compilación,
link y objetivo; memoria cuantifica secciones estáticas/Flash; el corte con
carga valida integración física y la propiedad operacional original.

---

## 13. Release, límites y diagnóstico

### Solución 13.1

195 bytes de SRAM estática y 13.566 bytes de Flash.

### Solución 13.2

Respecto a 194 y 11.356: `+1` byte de SRAM y `+2210` bytes de Flash.

### Solución 13.3

Son válidos: arranque sin tara, tara serie, hold físico, corte con carga,
calibración desde TARE_REQUIRED, calibración completa, cancelación manteniendo
D4 e independencia de clear.

### Solución 13.4

Demuestra que el arranque aplica el cero persistente en vez de redefinir como
cero la lectura actual. Es la validación directa del fallo que motivó el hito.

### Solución 13.5

La calibración antigua permanece en 0–11. La región de tara 12–23 estará vacía,
por lo que se entra en TARE_REQUIRED; se establece una tara una vez y se verifica
su restauración. No hace falta cambiar el factor si la mecánica y sensibilidad
siguen siendo las mismas.

### Solución 13.6

Las notas congelan la intención inicial: `z` no era imprescindible. Durante el
desarrollo se vio útil para mantenimiento y pruebas y la release final lo
incluye. La historia no debe reescribirse; se explica la evolución de la decisión.

### Solución 13.7

Es un defecto editorial sin tokens ejecutables, pero forma parte de los bytes
del tag. Corregirlo dentro de la copia supuestamente equivalente rompería la
trazabilidad; puede señalarse en la explicación.

### Solución 13.8

Un checklist correcto separa: vectores y rechazo del codec; direcciones,
read-back y fallos del storage; rollback/estados/LED/controles de integración;
build directo y referencia con memoria; y escenarios físicos de reset, corte,
hold y calibración.

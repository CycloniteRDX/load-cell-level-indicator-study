# Lección 19 — Tara segura al arrancar

## 1. Objetivo

Esta lección estudia cómo `v1.1-safe-startup-tare` corrige el riesgo operativo
más importante que permanecía en el prototipo `v1.0`.

El cambio puede resumirse así:

```text
v1.0
reset → esperar 3 s → medir tara automáticamente → medir nivel

v1.1
reset → restaurar tara validada
      ├─ válida   → medir nivel
      └─ ausente → TARE_REQUIRED → esperar una acción deliberada
```

La meta no es únicamente aprender a guardar un `int32_t` en EEPROM. Vamos a
estudiar cómo mantener coherentes:

- el cero físico del sistema;
- el offset activo en SRAM;
- el registro persistente;
- el estado de validez de la aplicación;
- los LED y mensajes que ve el operador;
- la calibración y sus errores;
- los botones y la consola durante cambios de contexto.

Al terminar deberías poder explicar por qué una tara aparentemente cómoda puede
ser peligrosa tras un corte de alimentación y cómo convertirla en una operación
transaccional y verificable.

---

## 2. Referencias históricas

Punto de partida estable:

```text
v1.0-functional-prototype
58ccfea — Merge branch 'release/v1.0-functional-prototype'
```

Preludio de continuidad:

```text
5028d3f — docs: add post-v1 continuation roadmap
28b4b40 — Merge branch 'docs/post-v1-roadmap'
```

Rama funcional:

```text
feature/safe-startup-tare
```

Tag final:

```text
v1.1-safe-startup-tare
79e47a6 — Merge branch 'feature/safe-startup-tare'
```

El tag anotado se creó el 28 de julio de 2026. El tramo completo posterior a
`v1.0` contiene 17 commits contando los dos merges.

Esta lección contiene:

- `README.md`: explicación histórica y técnica;
- `annotated-source/`: 76 fuentes, configuraciones, suites y tooling;
- `exercises.md`: 104 ejercicios graduados;
- `solutions.md`: 104 modelos de respuesta.

---

## 3. El fallo de `v1.0`

La masa mostrada se calcula conceptualmente como:

```text
peso = (lectura_bruta - offset_tara) / factor_calibracion
```

En `v1.0`, `app_init()` esperaba tres segundos y llamaba siempre a
`perform_tare()`. Esto era cómodo en el banco si cada reset se hacía con la
plataforma preparada, pero no era una precondición segura para campo.

Supongamos:

```text
offset de recipiente vacío = 170000 cuentas
carga presente             =  68000 cuentas netas
lectura bruta antes corte   = 238000 cuentas
```

Si el equipo reinicia con la carga todavía presente y establece `238000` como
nuevo cero, inmediatamente obtiene:

```text
238000 - 238000 = 0 cuentas netas
```

El problema no está en el HX711 ni en la fórmula. El firmware ha redefinido
incorrectamente el estado físico actual como referencia de cero.

---

## 4. Una lectura no permite reconstruir dos incógnitas

Tras un reinicio solo conocemos la lectura bruta actual:

```text
lectura_bruta = offset_real + señal_de_carga
```

Hay dos términos desconocidos. Una única ecuación no permite deducir ambos sin
información adicional.

El microcontrolador no puede distinguir por sí solo entre:

- una plataforma vacía cuyo cero se desplazó;
- una plataforma estable con carga;
- una combinación de deriva y carga;
- un montaje que el operador acaba de modificar.

Por eso `v1.1` no intenta adivinar. Restaura una referencia previamente
confirmada o se niega a publicar un nivel como si fuese válido.

---

## 5. Tara, calibración y lectura bruta

Son tres conceptos diferentes:

| Magnitud | Significado | Ejemplo |
| --- | --- | ---: |
| Lectura bruta | Salida del ADC | `238000` cuentas |
| Tara | Cuentas correspondientes al cero operativo | `170000` cuentas |
| Calibración | Cuentas por unidad de masa | `45.589332` cuentas/g |

La calibración convierte una diferencia de cuentas en gramos. La tara decide
de qué lectura debe restarse esa diferencia.

Por eso los dos valores tienen registros EEPROM independientes. Borrar la
calibración no significa que el recipiente deje de tener un cero conocido, y
borrar la tara no cambia el factor físico cuentas/gramo.

---

## 6. Política de arranque seleccionada

El algoritmo final de `app_init()` es:

```text
inicializar hardware y scale
        ↓
cargar calibración o usar el factor por defecto
        ↓
intentar cargar el registro de tara
        ├─ válido
        │    ├─ scale_set_offset(offset)
        │    ├─ tare_available = true
        │    └─ permitir medición normal
        │
        └─ ausente, corrupto o ilegible
             ├─ tare_available = false
             ├─ invalidar medida anterior
             ├─ resetear indicador de nivel
             ├─ activar TARE_REQUIRED
             └─ esperar tara o calibración
```

Desaparecen tanto la tara automática como su espera inicial de tres segundos.
El retardo no era una función de seguridad autónoma: existía para preparar una
operación que ahora ya no debe ejecutarse automáticamente.

---

## 7. Invariante de seguridad

La propiedad central puede expresarse así:

> La aplicación solo publica peso y nivel cuando posee una tara que ha sido
> restaurada desde un registro válido o medida y persistida correctamente.

Esto requiere dos variables separadas:

```cpp
int32_t offset;       // valor numérico que posee scale
bool tare_available; // autorización operacional para utilizarlo
```

No se puede inferir la validez observando el número:

- cero es un offset perfectamente representable;
- un valor no nulo puede ser antiguo o haber sido invalidado;
- `scale` conoce la aritmética, no la política de producto.

---

## 8. Historial de commits

| Orden | Commit | Papel |
| ---: | --- | --- |
| 1 | `5028d3f` | Roadmap posterior a `v1.0` |
| 2 | `28b4b40` | Merge del roadmap |
| 3 | `4b8deee` | Estrategia de tara segura |
| 4 | `187f71a` | Codec del registro de tara |
| 5 | `a265204` | Tests del codec |
| 6 | `2e4d7a6` | Layout y almacenamiento persistente |
| 7 | `001a698` | Tests de almacenamiento |
| 8 | `5bc9271` | Restauración explícita en `scale` |
| 9 | `7c6f1cb` | Indicador `TARE_REQUIRED` |
| 10 | `3be1bff` | Restauración durante el arranque |
| 11 | `0990446` | Comando `z` |
| 12 | `29da198` | Persistencia de tara durante calibración |
| 13 | `d52ce4f` | Hold físico y supresión contextual |
| 14 | `aa10b05` | Evidencia de validación |
| 15 | `5ca7568` | Ajuste de estilo sin conducta nueva |
| 16 | `4794c62` | Documentación final de release |
| 17 | `79e47a6` | Merge y base del tag `v1.1` |

El orden muestra una práctica importante: primero se define la política, luego
se construyen piezas pequeñas y comprobables y finalmente se integran en la
aplicación y se validan físicamente.

---

## 9. El registro persistente de tara

`tare_record` es un codec puro. No sabe qué es EEPROM y no conoce la HAL.

Formato final:

| Offset | Tamaño | Campo |
| ---: | ---: | --- |
| 0 | 4 bytes | Magic `TARE` |
| 4 | 2 bytes | Versión `1` |
| 6 | 4 bytes | Offset firmado |
| 10 | 2 bytes | CRC-16/CCITT |
| | **12 bytes** | Total |

La representación se construye byte a byte. No se guarda una `struct` C++
completa porque su padding, alineación y representación no son un contrato de
almacenamiento portable.

---

## 10. Magic y versión

El magic se declara como:

```cpp
static const uint32_t TARE_MAGIC = 0x45524154UL;
```

Al escribirse little-endian produce:

```text
54 41 52 45 → T A R E
```

Su función no es criptográfica. Permite rechazar EEPROM vacía, datos de otro
módulo o un registro invalidado.

La versión `1` describe el formato binario. Si en el futuro cambia el layout,
una versión distinta evita interpretar bytes antiguos bajo reglas nuevas.

---

## 11. El offset `int32_t`

Todo patrón válido de `int32_t` es aceptable para una tara:

```text
0
positivo
negativo
INT32_MIN
INT32_MAX
```

No se aplica una validación equivalente a la del factor de calibración. Un
factor debe ser finito y suficientemente distinto de cero porque se usa como
divisor. Un offset solo se resta.

El código exige explícitamente:

```cpp
static_assert(sizeof(int32_t) == sizeof(uint32_t), ...);
```

y una comprobación de complemento a dos mediante `INT32_MIN`.

---

## 12. Por qué se usa `memcpy`

El codec copia el patrón de bits firmado a un `uint32_t`:

```cpp
uint32_t tare_offset_bits = 0UL;
memcpy(&tare_offset_bits, &tare_offset, sizeof(tare_offset_bits));
```

No pretende copiar memoria a otra ubicación del registro. Obtiene una vista
sin signo del mismo patrón para desplazarlo y extraer bytes.

En decode se realiza la operación inversa solo después de validar el registro.
Esto evita depender de que una conversión aritmética fuera de rango reconstruya
los patrones negativos como queremos.

---

## 13. Little-endian explícito

`write_uint32_le()` escribe:

```text
byte 0 = bits 7..0
byte 1 = bits 15..8
byte 2 = bits 23..16
byte 3 = bits 31..24
```

`read_uint32_le()` recompone el valor mediante OR y desplazamientos.

El ATmega328P también es little-endian, pero el formato no depende de copiar
directamente la representación nativa. El test ejecutado en el host puede
comparar el vector exacto y el contrato sigue visible en el código.

---

## 14. CRC-16/CCITT

El checksum comienza en `0xFFFF`, usa el polinomio `0x1021` y procesa los diez
bytes anteriores al campo CRC.

El bucle por byte:

1. coloca el byte en la parte alta del CRC;
2. realiza ocho iteraciones;
3. desplaza a la izquierda;
4. aplica XOR con el polinomio cuando sale un uno por el bit 15.

El CRC detecta corrupción accidental con mucha más fuerza que un magic y una
versión, pero no autentica datos frente a un atacante. No debe describirse como
cifrado ni firma.

---

## 15. Decode transaccional

`tare_record_decode()` comprueba, en orden:

1. puntero de entrada;
2. puntero de salida;
3. tamaño mínimo;
4. magic;
5. versión;
6. CRC;
7. patrón del offset.

La salida proporcionada por el llamador se modifica al final:

```cpp
*tare_offset = decoded_tare_offset;
```

Si cualquier validación falla, el valor anterior del llamador permanece
intacto. Este pequeño detalle permite componer el codec con capas superiores
sin publicar parcialmente datos no confiables.

---

## 16. Layout EEPROM compartido

`storage_layout.h` declara:

```text
CALIBRATION_STORAGE_ADDRESS = 0
TARE_STORAGE_ADDRESS        = 0 + CALIBRATION_RECORD_SIZE
REQUIRED_CAPACITY            = 12 + TARE_RECORD_SIZE
```

Resultado:

```text
0  ───────── 11  calibración
12 ───────── 23  tara
24 ────────────  libre
```

La dirección de tara deriva del tamaño de calibración. Si el formato anterior
cambia deliberadamente, el compilador recalcula la siguiente frontera. Aun así,
cambiar un formato persistente exigiría una política de migración y versión.

---

## 17. Comprobación segura de capacidad

Antes de calcular `capacity - address`, el almacenamiento verifica:

```cpp
if (TARE_STORAGE_ADDRESS > capacity)
{
    return false;
}
```

Solo entonces compara:

```cpp
TARE_RECORD_SIZE <= capacity - TARE_STORAGE_ADDRESS
```

Como `size_t` es unsigned, restar primero con una dirección mayor produciría
underflow y un número enorme. El orden de las condiciones forma parte de la
corrección.

---

## 18. `tare_storage_load()`

La carga realiza:

```text
validar salida y capacidad
    → leer 12 bytes desde dirección 12
    → decode a una variable local
    → publicar el offset al llamador
```

No distingue externamente entre EEPROM vacía, magic erróneo, CRC corrupto o
fallo físico de lectura. Todos significan que no existe una tara confiable para
la aplicación. El detalle puede diagnosticarse en una versión futura si se
necesita telemetría más fina.

---

## 19. `tare_storage_save()`

Guardar no termina al ejecutar `hal_storage_write()`:

```text
encode
  → write
  → read-back
  → decode completo
  → comparar offset verificado con offset solicitado
```

Solo después devuelve `true`.

Esta verificación no hace atómica una interrupción de energía durante los doce
bytes. Sí evita afirmar éxito cuando la HAL reporta error, el contenido leído
no valida o el valor recuperado no coincide.

---

## 20. `tare_storage_clear()`

Para invalidar un registro basta con destruir su identidad:

```text
escribir 00 00 00 00 en el magic
leer esos cuatro bytes
comprobar que todos son cero
```

El resto de los bytes puede conservar valores antiguos, pero decode rechazará
el registro antes de utilizarlos. Escribir cuatro bytes reduce trabajo y
desgaste frente a borrar los doce.

La función no modifica `scale`. Esa coordinación pertenece a `app.cpp`.

---

## 21. Independencia entre registros

El fake EEPROM inicializa vecinos con patrones conocidos y comprueba que:

- guardar tara no toca calibración;
- borrar tara solo toca su magic;
- las direcciones enviadas a la HAL son las esperadas;
- el tamaño de cada operación coincide con su contrato.

Esta evidencia es más precisa que comprobar únicamente que después “todavía
parece funcionar”. Los tests observan los bytes y las llamadas.

---

## 22. Cambios en la API de `scale`

La interfaz pasa a exponer:

```cpp
void scale_set_offset(int32_t tare_offset);
bool scale_tare(void);
int32_t scale_get_offset(void);
```

Las responsabilidades quedan separadas:

- `scale_set_offset()`: restaurar un valor ya establecido;
- `scale_tare()`: medir un candidato nuevo mediante HX711;
- `scale_get_offset()`: consultar el valor activo.

`scale` no guarda EEPROM ni decide si el operador actuó deliberadamente.

---

## 23. `scale_tare()` devuelve `bool`

En `v1.0`, la función era `void`. Si faltaba una muestra, el offset anterior se
conservaba, pero la aplicación no podía saber si la operación había tenido
éxito y podía imprimir un mensaje engañoso.

En `v1.1`:

```cpp
if (!scale_read_average_raw(&candidate, TARE_SAMPLES))
{
    return false;
}

tare_offset = candidate;
return true;
```

El candidato es local. La asignación ocurre solo al final del promedio
completo.

---

## 24. `scale_set_offset()` no lee el HX711

Restaurar no equivale a tarar. La función asigna el offset persistente sin
generar pulsos, esperar disponibilidad ni consumir muestras.

Los tests reinician el spy del HX711 y comprueban que el contador de lecturas
sigue siendo cero. Después demuestran que las lecturas netas y de peso sí usan
ese offset.

---

## 25. `tare_available`

Esta variable estática de `app.cpp` representa un estado de aplicación:

```text
true  → se permite actualizar peso y nivel
false → se bloquea la publicación normal
```

No se guarda como byte adicional en EEPROM. Se reconstruye al arrancar a partir
del resultado de `tare_storage_load()` y se actualiza cuando una operación de
tara o clear termina.

---

## 26. Modo inactivo derivado

`get_idle_operation_mode()` traduce la validez de tara a propiedad visual:

```text
tare_available = true  → OPERATION_INDICATOR_NONE
tare_available = false → OPERATION_INDICATOR_TARE_REQUIRED
```

`restore_idle_operation_mode()` se usa al cancelar o salir de contextos
temporales. Así la aplicación no apaga siempre los LED: recupera el estado que
corresponde a su invariante actual.

---

## 27. `TARE_REQUIRED` no es `VERY_LOW`

`VERY_LOW` significa que existe una medida calibrada válida inferior a 100 g.
`TARE_REQUIRED` significa que no conocemos un cero operativo confiable.

| Estado | ¿Hay medida válida? | Patrón |
| --- | --- | --- |
| `VERY_LOW` | Sí | LED bajo parpadeando |
| `TARE_REQUIRED` | No | Los tres LED parpadean lentamente |

Mezclarlos produciría una interfaz ambigua y permitiría que código de nivel
publicase una conclusión que no puede sostener.

---

## 28. Propiedad de los LED

`level_indicator` y `operation_indicator` comparten los tres LED físicos. Por
eso el orden de llamadas importa.

Durante validación apareció un fallo: activar `TARE_REQUIRED` y después llamar
a `level_indicator_reset()` apagaba el patrón operativo. La secuencia final es:

```cpp
level_indicator_reset();
operation_indicator_set_mode(OPERATION_INDICATOR_TARE_REQUIRED);
```

Primero se retira la salida normal y después el propietario operativo aplica su
patrón. Es una dependencia de integración que no queda demostrada probando los
dos módulos de forma completamente aislada.

---

## 29. Parpadeo lento persistente

El nuevo modo usa `TARE_REQUIRED_BLINK_PERIOD_MS = 1000`.

Los tres LED comparten `blink_led_on`, por lo que están en fase. El modo se
incluye entre los modos que parpadean, pero no entre los modos temporales.

Por tanto:

```text
operation_indicator_is_temporary_active() = false
```

Esto permite que la aplicación atienda consola y botones mientras sigue
mostrando la advertencia.

---

## 30. Transacción de tara manual

`perform_tare()` conserva antes de empezar:

```cpp
previous_tare_offset
previous_tare_available
return_mode
```

Después:

```text
mostrar TARE
    → scale_tare()
    → obtener candidato
    → tare_storage_save(candidato)
    → marcar válido
    → invalidar medida anterior
    → resetear nivel
```

El orden evita anunciar o usar como permanente una tara cuya verificación aún
no ha terminado.

---

## 31. Fallo de muestreo

Si `scale_tare()` devuelve `false`:

- `scale` conserva el offset anterior;
- no se llama a `tare_storage_save()`;
- `tare_available` conserva su estado;
- se invalida cualquier peso previo;
- aparece un patrón de error;
- después se vuelve al modo que correspondía;
- se descarta la entrada serie acumulada.

El mensaje “previous tare remains active” describe el offset, no autoriza
medición si antes ya estábamos en `TARE_REQUIRED`.

---

## 32. Fallo de persistencia

Si el muestreo funciona, `scale_tare()` ya ha aplicado el candidato en SRAM.
Si después falla el save, la aplicación debe deshacerlo:

```cpp
scale_set_offset(previous_tare_offset);
tare_available = previous_tare_available;
```

Este rollback es esencial. Sin él, el equipo mediría temporalmente con un cero
nuevo que desaparecería tras el siguiente reset.

El diseño sigue sin ser completamente tolerante a un corte en mitad de la
escritura porque solo existe un slot. Esa limitación se declara, no se oculta.

---

## 33. Tara serie inmediata

La orden `t` conserva su semántica de servicio:

```text
t → perform_tare() inmediatamente
```

No exige mantener una tecla durante tres segundos. Una consola ya supone un
operador técnico con acceso deliberado y permite recuperar el sistema desde
`TARE_REQUIRED` con rapidez.

Durante calibración se rechaza para no competir con la tara propia del estado
de cero.

---

## 34. Tara física mediante hold

Fuera de calibración:

```text
pulsación corta D4 → ignorada
hold ≥ 3000 ms     → una tara
mantener pulsado   → no repite el evento
soltar y repetir   → puede producir otra tara
```

`button_was_held()` ya implementaba el evento de una sola vez por pulsación.
`v1.1` utiliza esa capacidad para exigir intención y evitar que un contacto
accidental redefine el cero.

---

## 35. Supresión hasta liberar

Durante calibración D4 significa cancelar inmediatamente. Si el usuario sigue
presionándolo más de tres segundos, al volver al contexto normal esa misma
pulsación no debe convertirse en tara.

La aplicación llama:

```cpp
button_suppress_hold_until_release(&tare_button);
```

La función marca el evento hold como ya reportado. El debounce lo habilitará de
nuevo cuando una liberación estable y una pulsación nueva inicien otro ciclo.

---

## 36. Comando `z`

`z` invalida únicamente el registro de tara y entra inmediatamente en
`TARE_REQUIRED`:

```text
clear y verificar magic
    → tare_available = false
    → measurement_available = false
    → reset nivel
    → activar TARE_REQUIRED
```

El número del offset puede seguir dentro de `scale`, pero la aplicación deja de
usarlo. Esto separa valor retenido y autoridad operacional.

---

## 37. Independencia de `x` y `z`

| Orden | Registro afectado | Estado en RAM inmediato |
| --- | --- | --- |
| `x` | Calibración | El factor activo sigue hasta reinicio |
| `z` | Tara | Se bloquea inmediatamente la medición normal |

La diferencia es deliberada. Un factor activo conocido todavía puede usarse
en la sesión actual después de borrar su copia persistente. Sin una tara
autorizada, en cambio, publicar nivel ya no es confiable.

---

## 38. Calibración desde `TARE_REQUIRED`

La calibración puede comenzar sin tara válida porque su primera etapa consiste
precisamente en confirmar el cero físico.

```text
TARE_REQUIRED
    → iniciar calibración
    → confirmar recipiente vacío
    → medir tara
    → guardar y verificar tara
    → tare_available = true
    → esperar masa de referencia
```

Si se cancela antes de confirmar el cero, sigue faltando tara. Si se cancela
después, la tara nueva permanece válida aunque el factor no haya cambiado.

---

## 39. Persistencia antes de avanzar

`confirm_calibration_zero()` no cambia a
`CALIBRATION_WAITING_FOR_MASS` hasta que:

1. el promedio de tara termina;
2. el registro se escribe;
3. el registro se lee de vuelta;
4. el decode y la comparación tienen éxito.

Ante fallo, restaura el estado anterior, muestra error y mantiene al usuario en
la etapa de cero para que pueda reintentar.

---

## 40. Cancelación después del cero

Una calibración contiene dos propiedades independientes:

- tara confirmada en la etapa de cero;
- factor calculado en la etapa de masa.

Cancelar tras completar la primera no debe deshacerla. La tara fue una
observación válida y persistida. El factor anterior sigue activo porque aún no
se completó una alternativa.

Este comportamiento se validó físicamente reiniciando después de cancelar.

---

## 41. Operaciones bloqueantes

`v1.1` no convierte la tara ni la calibración en procesos no bloqueantes.
Durante el promedio HX711 y la verificación EEPROM, el superloop no muestrea
botones.

Las interrupciones de Timer1 y USART sí pueden ejecutarse. Por eso los bytes
recibidos durante una operación se descartan al terminar: no deben convertirse
en comandos inesperados en un estado posterior.

La eliminación de estos bloqueos queda prevista para `v1.2`.

---

## 42. Arquitectura de pruebas

`v1.1` añade dos entornos:

```text
native_tare_record
native_tare_storage
```

y amplía cuatro existentes:

```text
native_button
native_operation_indicator
native_scale
native_calibration_storage (regresión de layout)
```

No se añade una suite de `app.cpp`. La integración completa se respalda con
revisión, builds y ocho escenarios físicos documentados.

---

## 43. Tests de `tare_record`

Los 20 casos cubren:

- vector exacto positivo;
- cero, negativos y límites firmados;
- encode/decode con buffer mayor;
- punteros nulos;
- buffers pequeños;
- magic incorrecto;
- versión incorrecta;
- corrupción en campos protegidos;
- CRC incorrecto;
- salida sin modificar ante rechazo.

El codec se prueba sin fake de EEPROM porque su entrada y salida ya son bytes.

---

## 44. Fake de almacenamiento

El fake implementa las mismas funciones `hal_storage_*` que producción, pero
usa un array en el proceso host.

También expone controles de test para:

- cambiar capacidad;
- preparar bytes;
- inyectar fallos de lectura o escritura;
- corromper el read-back;
- contar llamadas;
- consultar dirección y tamaño;
- inspeccionar vecinos.

Enlazar el fake sustituye al backend AVR completo; no hay una selección en
tiempo de ejecución.

---

## 45. Tests de `tare_storage`

Los 21 casos verifican:

- argumentos y capacidad;
- EEPROM vacía;
- carga positiva, negativa y límites;
- errores de HAL;
- registros corruptos;
- bytes y dirección de save;
- write seguido de read-back;
- fallo de verificación;
- clear limitado al magic;
- preservación de vecinos;
- ausencia de solapamiento con calibración.

Estas pruebas verifican política y colaboración. No miden tiempos eléctricos ni
desgaste de la EEPROM real.

---

## 46. Tests de `scale`

La suite pasa de 32 a 36 casos. Los nuevos demuestran que:

- `scale_set_offset()` acepta cero, signos y límites;
- restaurar no lee el HX711;
- las cuentas netas usan el offset restaurado;
- el peso usa el offset restaurado;
- `scale_tare()` devuelve éxito o fallo;
- cualquier fallo de muestra conserva el offset anterior.

---

## 47. Tests de botón e indicador

`native_button` pasa de 10 a 11 tests. El caso nuevo recorre una pulsación
suprimida hasta la liberación y confirma que la siguiente sí puede generar un
hold.

`native_operation_indicator` pasa de 14 a 16. Comprueba:

- frontera de 1000 ms;
- los tres LED en fase;
- modo no temporal;
- retorno a `TARE_REQUIRED` después de error.

---

## 48. Inventario completo

| Entorno | Tests |
| --- | ---: |
| `native_button` | 11 |
| `native_hx711` | 18 |
| `native_level_indicator` | 14 |
| `native_operation_indicator` | 16 |
| `native_scale` | 36 |
| `native_tare_record` | 20 |
| `native_tare_storage` | 21 |
| `native_calibration_storage` | 40 |
| `native_console` | 43 |
| `native_time_delay` | 6 |
| **Total** | **225** |

El runner enumera diez entornos y mantiene política secuencial y fail-fast. El
texto `225` sigue siendo un inventario esperado, no un recuento automático de
la salida de Unity.

---

## 49. Build y memoria

| Entorno | SRAM | Flash |
| --- | ---: | ---: |
| `v1.0` directo AVR | 194 bytes | 11.356 bytes |
| `v1.1` directo AVR | 195 bytes | 13.566 bytes |
| `v1.1` referencia Arduino | 204 bytes | 13.862 bytes |

Cambio directo AVR:

```text
SRAM:  +1 byte
Flash: +2210 bytes
```

La mayor parte del coste está en nuevas rutas de código y literales; el estado
estático adicional es mínimo. Las cifras no incluyen stack máximo ni desgaste
EEPROM.

---

## 50. Validación física

El registro histórico documenta ocho escenarios:

1. Arranque sin tara.
2. Tara serie desde `TARE_REQUIRED`.
3. Pulsación corta frente a hold físico.
4. Corte total con carga presente.
5. Calibración desde `TARE_REQUIRED`.
6. Calibración completa.
7. Cancelación manteniendo D4.
8. Independencia entre `x` y `z`.

Todos se marcaron `PASS` sobre el Nano físico el 28 de julio de 2026.

---

## 51. Escenario decisivo: corte con carga

La comprobación que resuelve el fallo original es:

```text
establecer tara con recipiente vacío
    → añadir carga conocida
    → anotar peso
    → cortar alimentación sin mover la carga
    → restaurar alimentación
```

El peso debe reaparecer respecto al offset persistente. Si el resultado fuese
cero, el firmware seguiría tarando al arranque o no estaría aplicando el valor
restaurado.

---

## 52. Actualización desde `v1.0`

La calibración existente se conserva en direcciones 0–11. `v1.1` encuentra
normalmente vacía la región 12–23 y entra en `TARE_REQUIRED` en el primer
arranque.

Procedimiento:

1. colocar el recipiente permanente vacío;
2. mantener D4 tres segundos o enviar `t`;
3. esperar verificación;
4. reiniciar;
5. confirmar que se restaura el mismo offset.

No es necesario recalibrar si el factor anterior sigue siendo válido.

---

## 53. Desviaciones respecto al diseño inicial

Las notas de estrategia decían que un comando público para borrar tara no era
necesario para resolver el problema. La implementación terminó añadiendo `z`
porque mejoraba pruebas, mantenimiento y recuperación controlada.

Esto no invalida las notas: muestran la decisión en un momento del historial.
La documentación final y el tag describen la política realmente entregada.

El orden planificado de commits tampoco coincide literalmente con el real. La
historia efectiva es la que debe reconstruirse mediante Git.

---

## 54. Detalles editoriales históricos

El tag conserva en un comentario de `clear_stored_tare()` una frase duplicada:

```text
but it is deliberately ignored until a new tare is
but it is deliberately ignored until a new tare is
```

No afecta al ejecutable. La copia anotada equivalente lo conserva para no
alterar silenciosamente el estado histórico.

El commit `5ca7568` elimina únicamente una línea en blanco final de
`button.cpp`; su papel es estilo, no conducta.

---

## 55. Alternativas consideradas

### Tarar siempre al arrancar

Simple, pero convierte una carga presente en cero.

### No medir hasta que se pulse siempre

Seguro, pero obliga a intervención en cada reset aunque exista una referencia
válida.

### Persistir la lectura bruta actual

Es precisamente persistir la tara si esa lectura fue obtenida bajo la condición
de cero correcta. Sin confirmación física no resuelve la ambigüedad.

### Dos slots con generaciones

Mejoraría recuperación frente a corte durante escritura, pero aumenta formato,
lógica y tests. Se difiere.

### Detector de estabilidad

Puede evitar tarar mientras la señal cambia, pero una carga estable sigue sin
ser necesariamente un recipiente vacío.

---

## 56. Limitaciones deliberadas

`v1.1` conserva:

- tara y calibración bloqueantes;
- un slot EEPROM por registro;
- ausencia de wear levelling;
- ausencia de detector de peso estable;
- ausencia de watchdog;
- ausencia de diagnóstico de brown-out;
- comandos serie de servicio sin confirmación;
- umbrales y masa de referencia en compilación;
- HX711 como único backend de medida;
- Nano ATmega328P como único objetivo de producción.

Una release segura frente al fallo definido no equivale a un producto
industrial completamente tolerante a fallos.

---

## 57. Orden recomendado de lectura

1. `storage_layout.h` para situar los registros.
2. `tare_record.h/.cpp` para estudiar el formato puro.
3. `tare_storage.h/.cpp` para la persistencia verificada.
4. `scale.h/.cpp` para restauración y tara transaccional local.
5. `operation_indicator.h/.cpp` para `TARE_REQUIRED`.
6. `button.h/.cpp` para la supresión contextual.
7. `app.cpp` para unir estado, rollback y experiencia del operador.
8. Las dos suites nuevas y después las cuatro ampliadas.
9. `platformio.ini` y el runner para reconstruir la regresión.

Los 52 archivos heredados se conservan para poder seguir cualquier dependencia,
pero no es necesario releerlos linealmente.

---

## 58. Errores conceptuales frecuentes

### “Offset cero significa tara no válida”

No. La validez es `tare_available`; todo `int32_t` es representable.

### “CRC hace la escritura atómica”

No. Permite detectar corrupción al leer; un solo slot sigue siendo vulnerable a
quedar inválido tras un corte durante escritura.

### “`scale_set_offset()` realiza una tara”

No. Restaura un valor sin leer el sensor.

### “Si falla EEPROM, basta con devolver `false`”

No. `scale_tare()` ya aplicó el candidato en RAM y la aplicación debe restaurar
el anterior.

### “`TARE_REQUIRED` significa recipiente vacío”

Significa que falta una referencia confiable; no afirma nada sobre la carga.

### “Los 225 tests prueban el corte de alimentación”

Ese escenario pertenece a la validación física documentada.

---

## 59. Checklist de comprensión

- [ ] Puedo explicar por qué el arranque de `v1.0` era peligroso con carga.
- [ ] Distingo lectura bruta, tara y calibración.
- [ ] Puedo dibujar los 12 bytes del registro de tara.
- [ ] Entiendo magic, versión, little-endian y CRC.
- [ ] Sé por qué decode publica la salida al final.
- [ ] Puedo justificar el orden seguro de la comprobación de capacidad.
- [ ] Sé qué verifica el read-back de `save()` y qué no verifica.
- [ ] Distingo `scale_set_offset()` de `scale_tare()`.
- [ ] Entiendo por qué `tare_available` no se deduce del número.
- [ ] Puedo seguir el rollback tras un fallo EEPROM.
- [ ] Distingo `TARE_REQUIRED` de `VERY_LOW`.
- [ ] Entiendo el problema de propiedad compartida de los LED.
- [ ] Puedo explicar por qué D4 se suprime hasta soltarlo.
- [ ] Entiendo la independencia de `x` y `z`.
- [ ] Puedo explicar qué persiste al cancelar calibración tras el cero.
- [ ] Sé qué cubren los 225 tests y qué exige hardware.

---

## 60. Checklist de cierre de la lección

- [x] Se reconstruyeron los 17 commits reales.
- [x] Se explicó el problema físico de la tara automática.
- [x] Se documentó la política de arranque seleccionada.
- [x] Se estudió el formato de 12 bytes.
- [x] Se analizaron complemento a dos, `memcpy` y endianness.
- [x] Se explicó CRC-16/CCITT sin atribuirle atomicidad.
- [x] Se explicó load/save/clear y la verificación posterior.
- [x] Se demostró el layout no solapado 0–11 y 12–23.
- [x] Se estudió la nueva API de `scale`.
- [x] Se reconstruyó la transacción y el rollback de aplicación.
- [x] Se estudió `TARE_REQUIRED` y la propiedad de los LED.
- [x] Se explicó la tara física deliberada y la serie inmediata.
- [x] Se explicó la supresión de D4 hasta liberación.
- [x] Se integró la tara en la calibración.
- [x] Se documentaron los comandos `x` y `z` independientes.
- [x] Se reconstruyó el inventario de 225 tests.
- [x] Se registraron memoria y validación física.
- [x] Se conservaron las desviaciones y defectos históricos.
- [x] Se incluyeron 76 fuentes, configuraciones, suites y tooling anotados.
- [x] Se incluyeron 104 ejercicios y 104 soluciones.

---

## 61. Referencias del propio proyecto

Las fuentes históricas principales son:

- `docs/project-roadmap.md`;
- `docs/safe-startup-tare-notes.md`;
- `docs/v1.1-safe-startup-tare-validation.md`;
- `docs/v1.1-release-notes.md`;
- `docs/project-seed.md`;
- el tag anotado `v1.1-safe-startup-tare`.

Para los detalles de hardware y runtime siguen siendo pertinentes el datasheet
del ATmega328P, la documentación de AVR-LibC y la documentación de tests de
PlatformIO enlazadas en las lecciones anteriores.

---

## 62. Siguiente etapa

El roadmap final de `v1.1` propone:

```text
v1.2-non-blocking-application
```

Su objetivo es convertir tara, calibración y patrones bloqueantes en estados
explícitos no bloqueantes sin cambiar el comportamiento externo ya validado.

Antes de avanzar conviene dominar esta lección: una máquina de estados no
elimina la necesidad de invariantes, rollback, persistencia verificada ni
propiedad clara de las salidas.

---

## Recursos de la lección

- [Ejercicios](exercises.md)
- [Soluciones](solutions.md)
- [Fuente anotada](annotated-source/)

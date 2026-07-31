# Soluciones — Lección 04

## 1. Historia y propósito

### Solución 1.1

Inicial: `v0.2-structured-bogde`. Final: `v0.3-persistent-calibration`.

### Solución 1.2

`6a966f0`. Convierte el factor fijo en un valor activo que `scale` puede validar
y cambiar durante la ejecución.

### Solución 1.3

```text
factor en runtime
→ almacenamiento EEPROM
→ flujo por Serial
→ pulsador de calibración
→ señalización LED
```

### Solución 1.4

El dispositivo calcula un factor mediante un procedimiento de calibración y lo
guarda en memoria no volátil para recuperarlo tras perder alimentación.

### Solución 1.5

Se puede iniciar, confirmar y cancelar una calibración; guardar/borrar el factor;
recibir instrucciones por Serial y ver estados mediante botones y LED. El factor
persiste tras reiniciar.

### Solución 1.6

Registra arquitectura, controles, validación y siguiente etapa. Esa información
permite reproducir y continuar el hito, aunque no altere instrucciones del
microcontrolador.

### Solución 1.7

`operaton_indicator.cpp` pasa a `operation_indicator.cpp`. PlatformIO ya
compilaba el `.cpp` por estar en `src/`; el enlazador usa símbolos, no exige que
el nombre coincida con la cabecera.

### Solución 1.8

Revela dependencias causales: primero debe existir un factor mutable, después
puede cargarse, luego calcularse mediante una FSM y finalmente comunicarse con
hardware. El resultado final oculta por qué apareció cada frontera.

---

## 2. Medida, tara y calibración

### Solución 2.1

Lectura bruta: cuenta directa del ADC. Offset: cuenta considerada cero. Cuentas
netas: lectura bruta menos offset.

### Solución 2.2

```text
masa = (lectura bruta - offset) / factor
```

### Solución 2.3

```text
68384 / 1500 = 45.589333... cuentas/g
```

### Solución 2.4

```text
22794.666 / 45.589332 = 500 g
```

### Solución 2.5

La tara cambia el offset o referencia de cero. La calibración cambia el factor
que relaciona cuentas netas con unidad física.

### Solución 2.6

`get_value()` entrega cuentas netas antes de aplicar el factor. `get_units()` ya
divide por el factor antiguo; usarlo para calcular uno nuevo sería circular.

### Solución 2.7

La polaridad del puente puede hacer que la cuenta disminuya con la carga. Un
factor negativo conserva esa relación y produce masa positiva al dividir dos
valores negativos.

### Solución 2.8

El offset contaminaría la pendiente. El factor dependería de la precarga/cero y
la masa calculada tendría un error sistemático, especialmente cerca de cero.

---

## 3. Factor en tiempo de ejecución

### Solución 3.1

Porque deja de ser el único factor. Es el respaldo compilado cuando no existe
un registro EEPROM válido.

### Solución 3.2

`scale.cpp`, mediante una variable `static` con linkage interno.

### Solución 3.3

Un `extern` permitiría saltarse validación y sincronización con Bogde. El setter
protege la invariantes del módulo.

### Solución 3.4

`NaN`, infinito y magnitud inferior a `0.000001F`.

### Solución 3.5

`isnan()` detecta no-número; `isinf()` infinito; `fabsf()` devuelve el valor
absoluto de un `float`.

### Solución 3.6

Bogde necesita el factor para convertir. El proyecto conserva una copia para
consultarlo y persistirlo. Ambas representaciones deben coincidir.

### Solución 3.7

Validaría primero, intentaría `hx711.set_scale()`, comprobaría su éxito y solo
entonces actualizaría `current_calibration_factor`. Si fallase, conservaría la
copia anterior.

### Solución 3.8

La EEPROM solo entrega datos. Sin una API que los aplique a `scale`, cargar el
factor no cambiaría la conversión real.

---

## 4. Flash, SRAM y EEPROM

### Solución 4.1

La SRAM pierde contenido. Flash y EEPROM son no volátiles.

### Solución 4.2

ATmega328P: `32 KiB` de flash, `2 KiB` de SRAM y `1 KiB` de EEPROM. El entorno
del Nano deja `30720` bytes de flash para la aplicación por el bootloader.

### Solución 4.3

```text
instrucciones → flash
factor activo → SRAM
factor guardado → EEPROM
pila → SRAM
literales F() → flash
offset del objeto HX711 → SRAM
```

### Solución 4.4

Usaría la misma posición unas 172800 veces al día. El límite de 100000 ciclos
se alcanzaría en unas 13.9 horas si todos los bytes cambiasen cada vez.

### Solución 4.5

Que conserva datos cuando desaparece la alimentación.

### Solución 4.6

Son memorias y operaciones de programación diferentes. Una carga por bootloader
suele escribir flash; la EEPROM puede conservarse salvo que la herramienta o
fuses indiquen lo contrario.

### Solución 4.7

Faltan el máximo de pila, buffers, variables automáticas, llamadas anidadas y
posibles reservas internas. El build solo resume datos estáticos conocidos.

### Solución 4.8

El valor de referencia histórico es `723/2048` bytes de SRAM y
`11208/30720` bytes de flash. Variaciones indican una toolchain/dependencia
distinta, porque el historial no fija sus versiones.

---

## 5. Registro persistente

### Solución 5.1

`magic`, `version`, `calibration_factor` y `checksum`.

### Solución 5.2

`magic` detecta bytes ajenos; `version`, formatos incompatibles; `checksum`,
cambios en los campos protegidos.

### Solución 5.3

12 bytes: `4 + 2 + 4 + 2`.

### Solución 5.4

El compilador puede insertar padding por alineación y otra plataforma puede
usar tamaños/ABI distintos.

### Solución 5.5

Usa `0..11`; la primera dirección libre es `12`.

### Solución 5.6

`final_address` es la primera posición posterior. Un registro que termina
exactamente en `length()` cabe, porque su último byte está en `length()-1`.

### Solución 5.7

El tag versiona todo el firmware. `CALIBRATION_FORMAT_VERSION` versiona solo la
interpretación de los bytes EEPROM.

### Solución 5.8

Un contador de secuencia monotónico. Permitiría elegir el slot válido más
reciente después de un reinicio, junto con CRC y una marca de commit.

---

## 6. CRC y representación binaria

### Solución 6.1

16 bits, polinomio `0x1021`, inicial `0xFFFF`.

### Solución 6.2

`0x78`, `0x56`, `0x34`, `0x12`: menos significativo primero.

### Solución 6.3

Magic, versión y los bits del factor.

### Solución 6.4

El checksum depende de los datos que protege. Incluirse a sí mismo crearía una
dependencia circular sin el esquema especial correspondiente.

### Solución 6.5

El cast convierte el valor matemático: `45.5F` se convertiría en el entero `45`.
No copia la codificación IEEE 754.

### Solución 6.6

Evita acceder al objeto mediante un tipo incompatible, lo que violaría strict
aliasing y podría causar comportamiento indefinido/optimizaciones incorrectas.

### Solución 6.7

Solo garantiza en compilación que `sizeof(float) == sizeof(uint32_t)`.

### Solución 6.8

Por ejemplo: IEEE 754, endianness, padding de la estructura, alineación,
compatibilidad entre compiladores o atomicidad de escritura.

---

## 7. API de almacenamiento

### Solución 7.1

Devuelve `bool`. Si tiene éxito, escribe el factor a través de `float *`.

### Solución 7.2

Así la variable ya contiene un fallback. `load()` solo la sobrescribe tras
validar completamente el registro.

### Solución 7.3

Espacio, factor, construir registro, CRC, `put`, `get`, validar copia, comparar
factor, `true`.

### Solución 7.4

`get()` copia bytes EEPROM hacia un objeto SRAM. `put()` recorre un objeto y
actualiza sus bytes en EEPROM.

### Solución 7.5

Actualiza físicamente solo los bytes cuyo valor cambia.

### Solución 7.6

Para verificar que la representación escrita puede recuperarse y pasa todas las
comprobaciones.

### Solución 7.7

Escribe un `uint32_t` cero sobre magic. No modifica el factor activo en `scale`.

### Solución 7.8

Puede quedar una mezcla del registro viejo y nuevo. El CRC hará probable su
rechazo, pero el único slot anterior puede perderse.

---

## 8. Máquina de estados de calibración

### Solución 8.1

`CALIBRATION_IDLE`, `CALIBRATION_WAITING_FOR_ZERO` y
`CALIBRATION_WAITING_FOR_MASS`.

### Solución 8.2

No hay un procedimiento de calibración activo; la aplicación puede medir y
aceptar operaciones normales.

### Solución 8.3

| Estado | `c` |
| --- | --- |
| `IDLE` | Inicia |
| `WAITING_FOR_ZERO` | Tara y pasa a esperar masa |
| `WAITING_FOR_MASS` | Calcula y guarda |

### Solución 8.4

El estado se conserva en una variable estática. La función retorna y cada nueva
iteración busca un evento, sin monopolizar CPU.

### Solución 8.5

Permanece en `WAITING_FOR_MASS`. Es recuperable: se puede estabilizar/reconectar
y confirmar otra vez sin repetir el cero.

### Solución 8.6

Estado: espera de masa. Evento: confirmar. Guardas: lectura disponible, señal
suficiente, factor válido y guardado verificado. Acción: calcular, aplicar,
guardar, invalidar medida, pasar a `IDLE` y mostrar éxito.

### Solución 8.7

Recupera `IDLE`, invalida medida, libera indicador, reinicia nivel y notifica
estado inválido.

### Solución 8.8

Evita duplicar transiciones y divergencias. Ambas entradas son eventos que
alimentan una única política de calibración.

---

## 9. Flujo de calibración y rollback

### Solución 9.1

Retirar la carga medida y dejar solo plataforma/recipiente vacío y estable.

### Solución 9.2

El offset o factor puede cambiar. La última masa y nivel se calcularon con una
configuración anterior y ya no son fiables.

### Solución 9.3

20 muestras y `1500.0 g`.

### Solución 9.4

Evita calibrar sin señal significativa. No verifica masa correcta, estabilidad,
ruido, linealidad ni ausencia de saturación.

### Solución 9.5

Guardar factor anterior → calcular/validar/aplicar nuevo → guardar nuevo en
EEPROM → restaurar anterior si el guardado falla.

### Solución 9.6

Mantiene coherencia entre ejecución actual y reinicios. Una operación no
persistida se considera no completada.

### Solución 9.7

No. `cancel_calibration()` conserva el factor, pero no llama a `set_offset()` ni
restaura el offset anterior. La tara ya ejecutada sigue activa hasta otra tara o
reinicio.

### Solución 9.8

Timeout, señal pequeña y factor inválido: recuperables en espera de masa. Fallo
de guardado: rollback y cancelación a `IDLE`.

---

## 10. Botones y comandos

### Solución 10.1

D8 y `3000 ms`.

### Solución 10.2

`pressed_since_ms` y `hold_event_reported`.

### Solución 10.3

`LOW`.

### Solución 10.4

Los enteros sin signo usan aritmética módulo `2^32`; la diferencia produce el
tiempo transcurrido correcto para intervalos menores que el rango.

### Solución 10.5

En normal solicita tara. Durante calibración cancela.

### Solución 10.6

`t`, `c`, `q`, `s`, `x` (también mayúsculas).

### Solución 10.7

Elimina finales de línea y caracteres sobrantes para no interpretarlos como
órdenes posteriores.

### Solución 10.8

Solo se procesa el primer carácter; las órdenes adicionales se pierden. No es
adecuado para ráfagas ni protocolos con argumentos.

---

## 11. Indicadores y tiempo no bloqueante

### Solución 11.1

`level_indicator` u `operation_indicator` deciden significado;
`indicator_leds` escribe los pines.

### Solución 11.2

Su responsabilidad es física: tres booleanos a tres pines. Conocer estados de
aplicación aumentaría acoplamiento y duplicaría política.

### Solución 11.3

Tara: tres fijos; cero: LOW lento; masa: MEDIUM lento; éxito: tres LED dos
flashes rápidos; error: HIGH tres flashes rápidos; none: apagados.

### Solución 11.4

Persistente: continúa hasta que otro código lo cambie/limpie. Temporal: cuenta
destellos y termina automáticamente.

### Solución 11.5

Recuerda qué modo persistente debe restaurarse al terminar un error temporal.

### Solución 11.6

Al cambiar de fase encendida a apagada. Ya existió una fase visible completa,
por lo que puede contarse un flash.

### Solución 11.7

El módulo no espera en un bucle; cada update cuesta poco y retorna. `app` pausa
otras tareas por una decisión de estado, pero la CPU sigue iterando y avanzando
el temporizador.

### Solución 11.8

La fase no cambiaría: un parpadeo quedaría congelado y un modo temporal nunca
terminaría, manteniendo `app` en retornos tempranos.

---

## 12. `F()`, validación y límites

### Solución 12.1

Los mensajes largos habían agotado SRAM. `F()` mantiene sus bytes en flash para
que `Print` los lea desde allí.

### Solución 12.2

Antes: `2643/2048` bytes, 129.1 %, inválido. Después: `723/2048` bytes, 35.3 %;
flash `11208/30720`, 36.5 %.

### Solución 12.3

Flash y SRAM son recursos separados. Las variables estáticas no caben en los
2048 bytes aunque el código ocupe poca flash; además falta espacio para pila.

### Solución 12.4

Flash y datos tienen espacios distintos en AVR. `F()` selecciona un tipo y una
sobrecarga que leen memoria de programa en vez de exigir una cadena SRAM
ordinaria.

### Solución 12.5

Entre otras: un slot, sin atomicidad, sin wear levelling, formato dependiente
del ABI, tara no persistente, masa fija y operaciones bloqueantes.

### Solución 12.6

Cada slot tendría magic, versión, secuencia, datos, CRC y marca de commit. Se
escribe el slot inactivo, se verifica y se confirma al final. Al arrancar se
elige el registro confirmado válido con secuencia más nueva. El anterior no se
invalida hasta asegurar el nuevo.

### Solución 12.7

Debe aparecer «Stored calibration loaded from EEPROM» y el mismo factor dentro
de la precisión impresa. La tara será nueva.

### Solución 12.8

La señal pequeña debe mostrar tres flashes HIGH y volver a MEDIUM. D4 debe pasar
a `IDLE`, liberar el indicador y conservar el factor anterior; una medida nueva
restaura el nivel.

---

## 13. Lectura de código y diagnóstico

### Solución 13.1

```text
loop
→ app_update
→ process_serial_commands o process_calibration_button
→ process_calibration_confirmation
→ complete_calibration
→ scale_read_net_counts
→ scale_set_calibration_factor
→ calibration_storage_save
→ EEPROM.put
```

Entre medias se realizan validaciones y se guarda el factor anterior.

### Solución 13.2

```text
setup
→ app_init
→ scale_init
→ calibration_storage_load
→ record_is_valid
→ factor cargado o DEFAULT
→ scale_set_calibration_factor
```

### Solución 13.3

Confirmar que `save()` devolvió éxito; reiniciar sin borrar EEPROM; revisar magic
y versión; verificar CRC y factor; comprobar que la herramienta de carga no
borra EEPROM; leer bytes con un programa de diagnóstico.

### Solución 13.4

`return_mode` o el argumento pasado a `operation_indicator_show_error()`. Para
un error recuperable debe ser `OPERATION_INDICATOR_CALIBRATION_MASS`.

### Solución 13.5

`hold_event_reported`: debe ponerse a `true` al emitir y no rearmarse hasta una
liberación/nueva pulsación estable.

### Solución 13.6

No se comparan dos cálculos redondeados. Se escribió una representación de 32
bits y se espera leer exactamente los mismos bits; una diferencia indica fallo.

### Solución 13.7

Serialización explícita con tamaños y orden de bytes definidos, sin escribir la
`struct` cruda. Definiría además formato de `float` o guardaría un entero de
punto fijo.

### Solución 13.8

Mejora el producto al permitir calibración real, persistencia e interfaz física.
Añade estados, fallos de almacenamiento, recursos compartidos, temporización,
mensajes y nuevas rutas que deben verificarse.

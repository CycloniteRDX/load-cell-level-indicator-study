# Fuente anotada de `v1.3-fault-recovery-and-watchdog`

Esta carpeta reproduce el firmware, configuración y pruebas del tag
`v1.3-fault-recovery-and-watchdog`, añadiendo comentarios y guías didácticas
que no forman parte del repositorio de producción.

La copia se construyó de forma incremental:

1. se tomó la fuente anotada completa de la Lección 20;
2. los archivos que cambiaron entre `v1.2` y `v1.3` se sustituyeron por sus
   bytes reales de producción;
3. los módulos centrales recibieron cabeceras educativas nuevas;
4. los archivos no modificados conservaron sus anotaciones anteriores.

Por eso algunas cabeceras históricas mencionan `v1.2`, `v1.1` o un hito
anterior. Significa que esa conducta se introdujo allí y sigue vigente sin
cambios en `v1.3`.

La relación es:

| Producción | Fuente anotada |
| --- | --- |
| `src/<archivo>` | `<archivo>` |
| `include/<archivo>` | `<archivo>` |
| `test/<suite>/<archivo>` | `test/<suite>/<archivo>` |
| `platformio.ini` | `platformio.ini` |
| `scripts/run-native-tests.ps1` | `scripts/run-native-tests.ps1` |

Los comentarios educativos pueden cambiar números de línea y tamaños de
compilación. Las cifras oficiales deben reproducirse compilando el tag de
producción, no esta copia.

## Archivos nuevos de `v1.3`

- `app_fault.h` y `app_fault.c`: códigos estables, normalización y política.
- `storage_load_status.h`: resultado rico al cargar registros.
- `hal_watchdog.h` y `hal_watchdog_avr.c`: HAL, `.init3`, `.noinit` y `MCUSR`.
- `watchdog_validation.h` y `watchdog_validation.c`: trigger deliberado y
  protegido contra reset loop.
- `test/test_app_fault/`: política pura.
- `test/test_watchdog_validation/`: lógica de armado del trigger.

## Archivos centrales modificados

- `app.cpp`: safe state, recovery FSM, readiness deadline y startup rico.
- `scale.h` y `scale.cpp`: lectura triestado y power cycle acotado.
- `operation_indicator.*`: LOW/HIGH alternante frente a HIGH terminal.
- `calibration_storage.*` y `tare_storage.*`: cuatro resultados de load.
- `main_avr.cpp` y `main_arduino.cpp`: enable/kick y hook deliberado.
- `config.h`: deadlines, intentos y tiempos visuales.
- `platformio.ini`: dos builds físicos exclusivos y dos suites nuevas.
- `test/test_app/`: 70 escenarios integrales.
- `test/test_scale/`: 35 pruebas del contrato de medida y recovery.

## Regla de lectura recomendada

1. `app_fault.h` y `app_fault.c`.
2. `scale.h`, después las dos funciones nuevas de `scale.cpp`.
3. El enum y la entrada de fallo de `app.cpp`.
4. BACKOFF, WAIT_FOR_SCALE y sus deadlines.
5. `update_weight_measurement()`.
6. La carga de configuración persistente.
7. `operation_indicator.*`.
8. `hal_watchdog.h` y `hal_watchdog_avr.c`.
9. Los dos entry points.
10. Los tests que observan cada contrato.

La guía [`changes-from-v1.2.md`](changes-from-v1.2.md) sirve como mapa antes de
entrar en los archivos grandes.

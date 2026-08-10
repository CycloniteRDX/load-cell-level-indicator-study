# Fuente anotada de `v1.2-non-blocking-application`

Esta carpeta reproduce los archivos de firmware, configuración y pruebas del
tag `v1.2-non-blocking-application`, añadiendo comentarios didácticos que no
forman parte del repositorio de producción.

Los archivos modificados por `v1.2` llevan una cabecera nueva que explica su
papel en la aplicación cooperativa. Los archivos cuyo código no cambió desde
`v1.1` conservan las anotaciones de la Lección 19. Que una cabecera mencione
`v1.1` en estos últimos no significa que el archivo sea ajeno a la versión
final: registra el hito en el que se introdujo la conducta que sigue vigente.

La relación entre producción y esta copia es:

| Producción | Fuente anotada |
| --- | --- |
| `src/<archivo>` | `<archivo>` |
| `include/<archivo>` | `<archivo>` |
| `test/<suite>/<archivo>` | `test/<suite>/<archivo>` |
| `platformio.ini` | `platformio.ini` |
| `scripts/run-native-tests.ps1` | `scripts/run-native-tests.ps1` |

Los comentarios pueden alterar números de línea y tamaños de compilación. Para
reproducir las cifras oficiales debe compilarse el tag de producción, no esta
copia educativa.

## Archivos centrales de la lección

- `app.cpp`: máquina de estados y política de entradas.
- `scale.h` y `scale.cpp`: recolector incremental.
- `button.h` y `button.cpp`: supresión hasta liberación estable.
- `operation_indicator.*`: estado visual de fallo y patrones temporales.
- `config.h`: timeouts totales.
- `test/test_app/`: fake integral y 48 pruebas de transiciones.
- `test/test_scale/test_main.cpp`: contrato incremental de `scale`.
- `platformio.ini`: entorno `native_app`.

## Regla de lectura recomendada

No conviene empezar recorriendo las más de dos mil líneas de `app.cpp`. Sigue
primero esta secuencia:

1. Lee el `enum app_state_t`.
2. Estudia `app_init()` y `app_update()`.
3. Sigue una tara desde `start_tare()` hasta `complete_tare()`.
4. Repite con el cero y la masa de calibración.
5. Estudia `process_result_pattern()` y `consume_busy_buttons()`.
6. Contrasta cada transición con el test que fija su comportamiento.


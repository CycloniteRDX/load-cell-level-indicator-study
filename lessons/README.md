# Lecciones

Esta carpeta contiene el estudio progresivo del proyecto desde el primer commit
de PlatformIO hasta `v1.1-safe-startup-tare`.

Las lecciones 00–19 están desarrolladas y siguen la evolución histórica del
repositorio de producción.

Recorrido disponible:

```text
00-project-overview
01-initial-platformio-project
02-minimal-functional
03-modular-architecture
04-persistent-calibration
05-very-low-warning
06-custom-hx711-driver
07-hardware-abstraction
08-native-unit-tests
09-avr-gpio
10-avr-timebase
11-native-scale-tests
12-storage-hal
13-avr-eeprom
14-console-abstraction
15-avr-uart
16-remove-arduino-delay
17-bare-metal-entrypoint
18-functional-prototype
19-safe-startup-tare
```

Cada lección contiene, cuando corresponde:

```text
README.md
annotated-source/
exercises.md
solutions.md
```

Cada lección agrupa una unidad pedagógica. Dentro de ella se conservarán fichas
para los commits de producción que formen esa etapa. No se presupone una
correspondencia artificial de una carpeta por cada commit.

La secuencia detallada, las referencias exactas y el criterio de terminado están
en [`00-project-overview/README.md`](00-project-overview/README.md).

## Lecciones disponibles

| Lección | Referencia | Estado |
| ---: | --- | --- |
| [00 — Visión global](00-project-overview/README.md) | Historial hasta `v1.1` | Desarrollada |
| [01 — Proyecto inicial con PlatformIO](01-initial-platformio-project/README.md) | `e509f93` | Desarrollada |
| [02 — Producto mínimo](02-minimal-functional/README.md) | `v0.1-minimal-functional` | Desarrollada |
| [03 — Arquitectura modular](03-modular-architecture/README.md) | `v0.2-structured-bogde` | Desarrollada |
| [04 — Calibración persistente](04-persistent-calibration/README.md) | `v0.3-persistent-calibration` | Desarrollada |
| [05 — Aviso crítico y tiempo no bloqueante](05-very-low-warning/README.md) | `v0.4-very-low-warning` | Desarrollada |
| [06 — Driver HX711 propio](06-custom-hx711-driver/README.md) | `v0.5-custom-hx711-driver` | Desarrollada |
| [07 — Hardware Abstraction Layer](07-hardware-abstraction/README.md) | `v0.6-project-hal` | Desarrollada |
| [08 — Pruebas unitarias nativas](08-native-unit-tests/README.md) | `v0.7-native-unit-tests` | Desarrollada |
| [09 — GPIO AVR directo](09-avr-gpio/README.md) | `v0.8-avr-gpio-backend` | Desarrollada |
| [10 — Base de tiempo AVR](10-avr-timebase/README.md) | `v0.9-avr-timebase` | Desarrollada |
| [11 — Pruebas nativas de `scale`](11-native-scale-tests/README.md) | `v0.10-native-scale-tests` | Desarrollada |
| [12 — HAL de almacenamiento](12-storage-hal/README.md) | `v0.11-calibration-storage-hal` | Desarrollada |
| [13 — EEPROM AVR directa](13-avr-eeprom/README.md) | `v0.12-direct-avr-eeprom` | Desarrollada |
| [14 — Abstracción de consola](14-console-abstraction/README.md) | `v0.13-console-abstraction` | Desarrollada |
| [15 — USART AVR directa](15-avr-uart/README.md) | `v0.14-direct-avr-uart` | Desarrollada |
| [16 — Espera sin Arduino](16-remove-arduino-delay/README.md) | `v0.15-remove-arduino-delay` | Desarrollada |
| [17 — Punto de entrada AVR bare-metal](17-bare-metal-entrypoint/README.md) | `v0.16-direct-avr-entrypoint` | Desarrollada |
| [18 — Integración del prototipo funcional](18-functional-prototype/README.md) | `v1.0-functional-prototype` | Desarrollada |
| [19 — Tara segura al arrancar](19-safe-startup-tare/README.md) | `v1.1-safe-startup-tare` | Desarrollada |

La última etapa desarrollada es:

```text
19-safe-startup-tare
```

Comienza en:

```text
5028d3f — docs: add post-v1 continuation roadmap
```

y termina en:

```text
v1.1-safe-startup-tare
```

## Próxima ampliación

No existe todavía una Lección 20 estable.

El siguiente hito previsto en producción es
`v1.2-non-blocking-application`. Solo se ampliará el roadmap educativo cuando
ese trabajo esté implementado, probado, integrado y etiquetado en el
repositorio de producción.


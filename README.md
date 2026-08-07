# Load Cell Level Indicator Study

Repositorio educativo asociado al proyecto de firmware:

```text
load-cell-level-indicator
```

El repositorio principal contiene el firmware funcional y su documentación
técnica en inglés.

Este repositorio contiene explicaciones pedagógicas en castellano para estudiar
cómo evolucionó el proyecto desde un prototipo Arduino hasta un firmware
bare-metal para el ATmega328P.

## Objetivos

- Estudiar el proyecto de forma progresiva.
- Recuperar versiones concretas desde los tags del repositorio principal.
- Explicar el código con mucho más detalle que en producción.
- Comprender C, C++, AVR y sistemas embebidos mediante ejemplos reales.
- Crear ejercicios pequeños y comprobables.
- Mantener el material educativo separado del firmware funcional.

## Repositorio de producción

El firmware original está en:

```text
https://github.com/CycloniteRDX/load-cell-level-indicator
```

Este repositorio de estudio no sustituye al repositorio principal y no debe
fusionarse con él.

## Método de estudio

Cada lección debería explicar:

1. Qué problema existía.
2. Qué versión o tag se está estudiando.
3. Qué cambió respecto a la etapa anterior.
4. Qué conceptos de C o C++ aparecen.
5. Qué ocurre en memoria.
6. Qué hardware o registros intervienen.
7. Qué tests verifican el comportamiento.
8. Qué alternativas de diseño existían.
9. Qué ejercicios permiten practicar el concepto.

El código podrá incluir comentarios educativos muy detallados, pero deberá
conservar claramente la relación con la versión original.

## Código anotado

Las carpetas `annotated-source/` contienen copias pedagógicas derivadas de
commits o tags concretos del repositorio de producción.

Estas copias añaden comentarios detallados y pueden aplanar los archivos
originalmente separados entre `src/` e `include/`. Su finalidad principal es
facilitar la lectura y la comparación, no sustituir al árbol PlatformIO
original.

Para compilar, ejecutar tests o validar una versión debe recuperarse la
referencia exacta indicada por la lección en el repositorio de producción.

## Plan de lecciones

El roadmap completo y sus criterios se explican en
[`lessons/00-project-overview/README.md`](lessons/00-project-overview/README.md).

La progresión estable actual es:

| Lección | Referencia principal | Tema |
| ---: | --- | --- |
| [00](lessons/00-project-overview/README.md) | Historial hasta `v1.1` | Visión global y método |
| [01](lessons/01-initial-platformio-project/README.md) | `e509f93` | Proyecto inicial con PlatformIO |
| [02](lessons/02-minimal-functional/README.md) | `v0.1-minimal-functional` | Producto mínimo |
| [03](lessons/03-modular-architecture/README.md) | `v0.2-structured-bogde` | Arquitectura modular |
| [04](lessons/04-persistent-calibration/README.md) | `v0.3-persistent-calibration` | Calibración persistente |
| [05](lessons/05-very-low-warning/README.md) | `v0.4-very-low-warning` | Aviso crítico y tiempo no bloqueante |
| [06](lessons/06-custom-hx711-driver/README.md) | `v0.5-custom-hx711-driver` | Driver HX711 propio |
| [07](lessons/07-hardware-abstraction/README.md) | `v0.6-project-hal` | Hardware Abstraction Layer |
| [08](lessons/08-native-unit-tests/README.md) | `v0.7-native-unit-tests` | Pruebas nativas |
| [09](lessons/09-avr-gpio/README.md) | `v0.8-avr-gpio-backend` | GPIO AVR directo |
| [10](lessons/10-avr-timebase/README.md) | `v0.9-avr-timebase` | Base de tiempo AVR |
| [11](lessons/11-native-scale-tests/README.md) | `v0.10-native-scale-tests` | Pruebas del módulo `scale` |
| [12](lessons/12-storage-hal/README.md) | `v0.11-calibration-storage-hal` | HAL de almacenamiento |
| [13](lessons/13-avr-eeprom/README.md) | `v0.12-direct-avr-eeprom` | EEPROM AVR directa |
| [14](lessons/14-console-abstraction/README.md) | `v0.13-console-abstraction` | Abstracción de consola |
| [15](lessons/15-avr-uart/README.md) | `v0.14-direct-avr-uart` | USART AVR directa |
| [16](lessons/16-remove-arduino-delay/README.md) | `v0.15-remove-arduino-delay` | Espera sin Arduino |
| [17](lessons/17-bare-metal-entrypoint/README.md) | `v0.16-direct-avr-entrypoint` | Punto de entrada bare-metal |
| [18](lessons/18-functional-prototype/README.md) | `v1.0-functional-prototype` | Integración del prototipo |
| [19](lessons/19-safe-startup-tare/README.md) | `v1.1-safe-startup-tare` | Arranque y tara seguros |

## Índice de referencia

[`reference/README.md`](reference/README.md) permite localizar conceptos
transversales como punteros, `static`, `volatile`, registros AVR, interrupciones,
CRC, pruebas, HAL, máquinas de estados y ring buffers.

Las explicaciones completas permanecen en las lecciones donde esos conceptos
aparecen dentro del firmware real.

## Estado actual

```text
Lección 00 desarrollada.
Lección 01 desarrollada.
Lección 02 desarrollada.
Lección 03 desarrollada.
Lección 04 desarrollada.
Lección 05 desarrollada.
Lección 06 desarrollada.
Lección 07 desarrollada.
Lección 08 desarrollada.
Lección 09 desarrollada.
Lección 10 desarrollada.
Lección 11 desarrollada.
Lección 12 desarrollada.
Lección 13 desarrollada.
Lección 14 desarrollada.
Lección 15 desarrollada.
Lección 16 desarrollada.
Lección 17 desarrollada.
Lección 18 desarrollada.
Lección 19 desarrollada.
Última referencia desarrollada: v1.1-safe-startup-tare.
Siguiente hito previsto en producción: v1.2-non-blocking-application.
```

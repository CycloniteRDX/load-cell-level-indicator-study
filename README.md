# Load Cell Level Indicator Study

Repositorio educativo asociado al proyecto de firmware:

```text
load-cell-level-indicator
```

El repositorio principal contiene el firmware funcional y su documentación técnica en inglés.

Este repositorio contiene explicaciones pedagógicas en castellano para estudiar cómo evolucionó el proyecto desde un prototipo Arduino hasta un firmware bare-metal para el ATmega328P.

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

Este repositorio de estudio no sustituye al repositorio principal y no debe fusionarse con él.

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

El código podrá incluir comentarios educativos muy detallados, pero deberá conservar claramente la relación con la versión original.

## Plan de lecciones

```text
00 — Visión global del sistema
01 — Versión mínima funcional
02 — Arquitectura modular
03 — Calibración persistente
04 — Driver HX711 propio
05 — Hardware Abstraction Layer
06 — Tests nativos
07 — Periféricos AVR directos
08 — Entry point bare-metal
```

## Temas de referencia

La carpeta `reference/` reunirá explicaciones reutilizables sobre:

- Variables y duración de almacenamiento.
- `static`.
- `volatile`.
- Punteros.
- Arrays.
- `struct` y `enum`.
- Cabeceras y unidades de traducción.
- Linkage interno y externo.
- Interoperabilidad entre C y C++.
- Máscaras de bits.
- Registros AVR.
- Interrupciones.
- Acceso atómico.
- Flash, SRAM y EEPROM.
- CRC.
- Debounce.
- Histéresis.
- Máquinas de estados.
- Ring buffers.
- Drivers, HAL y aplicación.

## Estado actual

```text
Repositorio inicializado.
Lecciones aún no desarrolladas.
```

El primer trabajo educativo será crear la lección `00-project-overview`.

# Lecciones

Esta carpeta contendrá el estudio progresivo del proyecto.

Cada lección se añadirá cuando empiece a desarrollarse. No se copiarán todas las versiones del firmware de una sola vez.

Roadmap previsto:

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

Cada lección podrá contener:

```text
README.md
annotated-source/
exercises.md
```

Cada lección agrupa una unidad pedagógica. Dentro de ella se conservarán fichas
para los commits de producción que formen esa etapa. No se presupone una
correspondencia artificial de una carpeta por cada commit.

La secuencia detallada, las referencias exactas y el criterio de terminado están
en [`00-project-overview/README.md`](00-project-overview/README.md).

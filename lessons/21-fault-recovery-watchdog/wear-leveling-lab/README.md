# Laboratorio educativo — EEPROM A/B y wear leveling circular

Este laboratorio no forma parte de `v1.3`. Modela una EEPROM byte a byte en RAM
para estudiar tres propiedades diferentes:

1. omitir la programación de bytes idénticos;
2. conservar el último commit mediante slots alternativos;
3. repartir escrituras mediante un anillo de slots.

El formato del ejercicio es deliberadamente independiente de los structs de
producción. Antes de reutilizarlo en firmware real habría que revisar layout,
migración, brown-out detection, tiempos de escritura y mapa EEPROM completo.

## Layout simulado

Cada slot ocupa 14 bytes:

| Offset | Campo | Bytes |
| ---: | --- | ---: |
| 0 | Marca `committed` | 1 |
| 1 | Magic | 2 |
| 3 | Versión | 1 |
| 4 | Secuencia | 4 |
| 8 | Valor `int32_t` | 4 |
| 12 | CRC-16/CCITT | 2 |

La marca se programa al final. El slot anterior no se invalida al crear el
nuevo.

## Compilar la solución

Desde esta carpeta, con GCC disponible:

```powershell
gcc -std=c11 -Wall -Wextra -Werror -pedantic `
    solution/wear_leveling.c `
    solution/test_main.c `
    -o wear-leveling-lab.exe

./wear-leveling-lab.exe
```

En Linux o MSYS2 Bash puede usarse el mismo comando en una sola línea y un
nombre de salida sin `.exe`.

## Orden de trabajo

1. Lee `starter/README.md`.
2. Diseña primero A/B con dos slots.
3. Inyecta un corte después de cada escritura física.
4. Generaliza a ocho slots sin añadir un contador global caliente.
5. Compara tu solución con `solution/`.
6. Relaciona los resultados con los ejercicios 12–14.

## Qué simula el corte

`sim_eeprom_arm_power_cut(n)` permite exactamente `n` programaciones físicas y
hace fallar la siguiente. Una escritura omitida porque el byte ya coincide no
consume presupuesto.

El modelo prueba estados digitales finales. No simula tensión descendiendo,
violación de tiempos eléctricos ni corrupción analógica durante brown-out.

## Resultado esperado

```text
PASS: blank EEPROM has no record
PASS: one record round-trip
PASS: CRC rejects corruption
PASS: A/B falls back from corrupt newest slot
PASS: A/B survives every injected cut
PASS: one slot cannot preserve the old record
PASS: circular rotation distributes commits
PASS: sequence comparison crosses rollover
All wear-leveling lab tests passed.
```

# Starter

Implementa tu propia versión antes de abrir `../solution/wear_leveling.c`.

## Parte A — Validar un slot

Escribe funciones para:

- leer enteros little-endian sin casts de puntero;
- calcular CRC-16/CCITT sobre magic, versión, secuencia y payload;
- aceptar solo marca, magic, versión y CRC correctos.

## Parte B — A/B

Con dos slots:

1. busca el válido más reciente;
2. elige el otro como destino;
3. invalida únicamente el destino;
4. escribe cuerpo y CRC;
5. relee y verifica;
6. publica la marca al final.

Inyecta cortes en todos los límites. El último slot válido anterior debe seguir
cargándose hasta que el nuevo quede comprometido.

## Parte C — Anillo

Generaliza el índice de destino:

```c
next = (latest + 1U) % slot_count;
```

No guardes `latest` en una dirección EEPROM global: se convertiría en una celda
caliente.

## Parte D — Rollover

Implementa una comparación modular de secuencia y documenta la hipótesis de
distancia menor que `2^31`.

## Parte E — Medir desgaste

Cuenta programaciones por celda. Comprueba que magic y versión dejan de
programarse al coincidir, mientras marca, secuencia, payload y CRC reciben más
ciclos.

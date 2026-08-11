#ifndef WEAR_LEVELING_H
#define WEAR_LEVELING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum
{
    WEAR_EEPROM_SIZE = 256,
    WEAR_SLOT_SIZE = 14,
    WEAR_MAX_SLOTS = 8
};

typedef struct
{
    uint8_t bytes[WEAR_EEPROM_SIZE];
    uint32_t programmed_per_cell[WEAR_EEPROM_SIZE];
    bool cut_armed;
    size_t power_cut_after;
    size_t writes_since_arm;
} simulated_eeprom_t;

typedef struct
{
    simulated_eeprom_t *eeprom;
    size_t base_address;
    size_t slot_count;
} wear_store_t;

void sim_eeprom_init(simulated_eeprom_t *eeprom);
void sim_eeprom_arm_power_cut(
    simulated_eeprom_t *eeprom,
    size_t successful_programs_before_cut
);
void sim_eeprom_disarm_power_cut(simulated_eeprom_t *eeprom);

bool wear_store_init(
    wear_store_t *store,
    simulated_eeprom_t *eeprom,
    size_t base_address,
    size_t slot_count
);

bool wear_store_load(
    const wear_store_t *store,
    int32_t *value,
    uint32_t *sequence
);

bool wear_store_save(
    wear_store_t *store,
    int32_t value
);

bool wear_store_latest_slot(
    const wear_store_t *store,
    size_t *slot_index
);

bool wear_sequence_is_newer(
    uint32_t candidate,
    uint32_t reference
);

#endif

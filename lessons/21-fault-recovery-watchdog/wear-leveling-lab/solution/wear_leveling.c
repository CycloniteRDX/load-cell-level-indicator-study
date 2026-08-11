#include "wear_leveling.h"

#include <limits.h>
#include <string.h>

enum
{
    SLOT_COMMIT_OFFSET = 0,
    SLOT_MAGIC_OFFSET = 1,
    SLOT_VERSION_OFFSET = 3,
    SLOT_SEQUENCE_OFFSET = 4,
    SLOT_VALUE_OFFSET = 8,
    SLOT_CRC_OFFSET = 12,
    SLOT_COMMIT_MARK = 0xA5,
    SLOT_INVALID_MARK = 0x00,
    SLOT_VERSION = 1,
    SLOT_MAGIC = 0x4C43
};

typedef struct
{
    bool valid;
    uint32_t sequence;
    int32_t value;
} decoded_slot_t;

static uint16_t read_u16_le(const uint8_t *bytes)
{
    return (uint16_t)bytes[0] |
        (uint16_t)((uint16_t)bytes[1] << 8);
}

static uint32_t read_u32_le(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] |
        ((uint32_t)bytes[1] << 8) |
        ((uint32_t)bytes[2] << 16) |
        ((uint32_t)bytes[3] << 24);
}

static void write_u16_le(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)(value & 0xFFU);
    bytes[1] = (uint8_t)((value >> 8) & 0xFFU);
}

static void write_u32_le(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)(value & 0xFFUL);
    bytes[1] = (uint8_t)((value >> 8) & 0xFFUL);
    bytes[2] = (uint8_t)((value >> 16) & 0xFFUL);
    bytes[3] = (uint8_t)((value >> 24) & 0xFFUL);
}

static uint16_t crc16_ccitt(
    const uint8_t *bytes,
    size_t byte_count
)
{
    uint16_t crc = 0xFFFFU;

    for (size_t index = 0U; index < byte_count; ++index)
    {
        crc ^= (uint16_t)((uint16_t)bytes[index] << 8);

        for (uint8_t bit = 0U; bit < 8U; ++bit)
        {
            if ((crc & 0x8000U) != 0U)
            {
                crc = (uint16_t)((crc << 1) ^ 0x1021U);
            }
            else
            {
                crc = (uint16_t)(crc << 1);
            }
        }
    }

    return crc;
}

static bool sim_eeprom_update_byte(
    simulated_eeprom_t *eeprom,
    size_t address,
    uint8_t value
)
{
    if ((eeprom == NULL) || (address >= WEAR_EEPROM_SIZE))
    {
        return false;
    }

    if (eeprom->bytes[address] == value)
    {
        return true;
    }

    if (eeprom->cut_armed &&
        (eeprom->writes_since_arm >= eeprom->power_cut_after))
    {
        return false;
    }

    eeprom->bytes[address] = value;
    ++eeprom->programmed_per_cell[address];
    ++eeprom->writes_since_arm;

    return true;
}

static size_t slot_address(
    const wear_store_t *store,
    size_t slot_index
)
{
    return store->base_address + (slot_index * WEAR_SLOT_SIZE);
}

static bool decode_slot(
    const wear_store_t *store,
    size_t slot_index,
    decoded_slot_t *decoded
)
{
    if ((store == NULL) || (decoded == NULL) ||
        (slot_index >= store->slot_count))
    {
        return false;
    }

    const size_t base = slot_address(store, slot_index);
    const uint8_t *slot = &store->eeprom->bytes[base];

    decoded->valid = false;
    decoded->sequence = 0U;
    decoded->value = 0;

    if (slot[SLOT_COMMIT_OFFSET] != SLOT_COMMIT_MARK)
    {
        return true;
    }

    if ((read_u16_le(&slot[SLOT_MAGIC_OFFSET]) != SLOT_MAGIC) ||
        (slot[SLOT_VERSION_OFFSET] != SLOT_VERSION))
    {
        return true;
    }

    const uint16_t stored_crc = read_u16_le(&slot[SLOT_CRC_OFFSET]);
    const uint16_t calculated_crc = crc16_ccitt(
        &slot[SLOT_MAGIC_OFFSET],
        SLOT_CRC_OFFSET - SLOT_MAGIC_OFFSET
    );

    if (stored_crc != calculated_crc)
    {
        return true;
    }

    decoded->sequence = read_u32_le(&slot[SLOT_SEQUENCE_OFFSET]);
    decoded->value = (int32_t)read_u32_le(&slot[SLOT_VALUE_OFFSET]);
    decoded->valid = true;

    return true;
}

bool wear_sequence_is_newer(
    uint32_t candidate,
    uint32_t reference
)
{
    return (int32_t)(candidate - reference) > 0;
}

static bool find_latest(
    const wear_store_t *store,
    bool *found,
    size_t *latest_index,
    decoded_slot_t *latest
)
{
    if ((store == NULL) || (found == NULL) ||
        (latest_index == NULL) || (latest == NULL))
    {
        return false;
    }

    *found = false;
    *latest_index = 0U;
    latest->valid = false;

    for (size_t index = 0U; index < store->slot_count; ++index)
    {
        decoded_slot_t candidate;

        if (!decode_slot(store, index, &candidate))
        {
            return false;
        }

        if (!candidate.valid)
        {
            continue;
        }

        if (!*found ||
            wear_sequence_is_newer(
                candidate.sequence,
                latest->sequence
            ))
        {
            *found = true;
            *latest_index = index;
            *latest = candidate;
        }
    }

    return true;
}

void sim_eeprom_init(simulated_eeprom_t *eeprom)
{
    if (eeprom == NULL)
    {
        return;
    }

    memset(eeprom->bytes, 0xFF, sizeof(eeprom->bytes));
    memset(
        eeprom->programmed_per_cell,
        0,
        sizeof(eeprom->programmed_per_cell)
    );
    eeprom->cut_armed = false;
    eeprom->power_cut_after = SIZE_MAX;
    eeprom->writes_since_arm = 0U;
}

void sim_eeprom_arm_power_cut(
    simulated_eeprom_t *eeprom,
    size_t successful_programs_before_cut
)
{
    if (eeprom == NULL)
    {
        return;
    }

    eeprom->cut_armed = true;
    eeprom->power_cut_after = successful_programs_before_cut;
    eeprom->writes_since_arm = 0U;
}

void sim_eeprom_disarm_power_cut(simulated_eeprom_t *eeprom)
{
    if (eeprom == NULL)
    {
        return;
    }

    eeprom->cut_armed = false;
    eeprom->power_cut_after = SIZE_MAX;
    eeprom->writes_since_arm = 0U;
}

bool wear_store_init(
    wear_store_t *store,
    simulated_eeprom_t *eeprom,
    size_t base_address,
    size_t slot_count
)
{
    if ((store == NULL) || (eeprom == NULL) ||
        (slot_count == 0U) || (slot_count > WEAR_MAX_SLOTS) ||
        (base_address > WEAR_EEPROM_SIZE) ||
        ((slot_count * WEAR_SLOT_SIZE) >
            (WEAR_EEPROM_SIZE - base_address)))
    {
        return false;
    }

    store->eeprom = eeprom;
    store->base_address = base_address;
    store->slot_count = slot_count;

    return true;
}

bool wear_store_load(
    const wear_store_t *store,
    int32_t *value,
    uint32_t *sequence
)
{
    if ((value == NULL) || (sequence == NULL))
    {
        return false;
    }

    bool found = false;
    size_t latest_index = 0U;
    decoded_slot_t latest;

    if (!find_latest(
            store,
            &found,
            &latest_index,
            &latest
        ) ||
        !found)
    {
        return false;
    }

    (void)latest_index;
    *value = latest.value;
    *sequence = latest.sequence;

    return true;
}

bool wear_store_latest_slot(
    const wear_store_t *store,
    size_t *slot_index
)
{
    if (slot_index == NULL)
    {
        return false;
    }

    bool found = false;
    decoded_slot_t latest;

    if (!find_latest(
            store,
            &found,
            slot_index,
            &latest
        ))
    {
        return false;
    }

    return found;
}

bool wear_store_save(
    wear_store_t *store,
    int32_t value
)
{
    if ((store == NULL) || (store->eeprom == NULL))
    {
        return false;
    }

    bool found = false;
    size_t latest_index = 0U;
    decoded_slot_t latest;

    if (!find_latest(
            store,
            &found,
            &latest_index,
            &latest
        ))
    {
        return false;
    }

    const size_t target_index = found
        ? (latest_index + 1U) % store->slot_count
        : 0U;

    const uint32_t next_sequence = found
        ? latest.sequence + 1U
        : 0U;

    uint8_t slot[WEAR_SLOT_SIZE];
    memset(slot, 0xFF, sizeof(slot));
    slot[SLOT_COMMIT_OFFSET] = SLOT_INVALID_MARK;
    write_u16_le(&slot[SLOT_MAGIC_OFFSET], SLOT_MAGIC);
    slot[SLOT_VERSION_OFFSET] = SLOT_VERSION;
    write_u32_le(&slot[SLOT_SEQUENCE_OFFSET], next_sequence);
    write_u32_le(&slot[SLOT_VALUE_OFFSET], (uint32_t)value);

    const uint16_t crc = crc16_ccitt(
        &slot[SLOT_MAGIC_OFFSET],
        SLOT_CRC_OFFSET - SLOT_MAGIC_OFFSET
    );
    write_u16_le(&slot[SLOT_CRC_OFFSET], crc);

    const size_t base = slot_address(store, target_index);

    if (!sim_eeprom_update_byte(
            store->eeprom,
            base + SLOT_COMMIT_OFFSET,
            SLOT_INVALID_MARK
        ))
    {
        return false;
    }

    for (size_t offset = SLOT_MAGIC_OFFSET;
         offset < WEAR_SLOT_SIZE;
         ++offset)
    {
        if (!sim_eeprom_update_byte(
                store->eeprom,
                base + offset,
                slot[offset]
            ))
        {
            return false;
        }
    }

    const uint8_t *stored = &store->eeprom->bytes[base];
    const uint16_t stored_crc = read_u16_le(&stored[SLOT_CRC_OFFSET]);
    const uint16_t verified_crc = crc16_ccitt(
        &stored[SLOT_MAGIC_OFFSET],
        SLOT_CRC_OFFSET - SLOT_MAGIC_OFFSET
    );

    if (stored_crc != verified_crc)
    {
        return false;
    }

    return sim_eeprom_update_byte(
        store->eeprom,
        base + SLOT_COMMIT_OFFSET,
        SLOT_COMMIT_MARK
    );
}

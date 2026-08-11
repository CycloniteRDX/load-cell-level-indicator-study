#include "wear_leveling.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int failure_count = 0;

#define CHECK(condition) \
    do \
    { \
        if (!(condition)) \
        { \
            fprintf(stderr, "FAIL at line %d: %s\n", __LINE__, #condition); \
            ++failure_count; \
            return; \
        } \
    } while (0)

static void report_pass(const char *name)
{
    printf("PASS: %s\n", name);
}

static void test_blank_eeprom_has_no_record(void)
{
    simulated_eeprom_t eeprom;
    wear_store_t store;
    int32_t value = 123;
    uint32_t sequence = 123U;

    sim_eeprom_init(&eeprom);
    CHECK(wear_store_init(&store, &eeprom, 0U, 2U));
    CHECK(!wear_store_load(&store, &value, &sequence));
    CHECK(value == 123);
    CHECK(sequence == 123U);

    report_pass("blank EEPROM has no record");
}

static void test_one_record_round_trip(void)
{
    simulated_eeprom_t eeprom;
    wear_store_t store;
    int32_t value = 0;
    uint32_t sequence = UINT32_MAX;

    sim_eeprom_init(&eeprom);
    CHECK(wear_store_init(&store, &eeprom, 0U, 2U));
    CHECK(wear_store_save(&store, -175467));
    CHECK(wear_store_load(&store, &value, &sequence));
    CHECK(value == -175467);
    CHECK(sequence == 0U);

    report_pass("one record round-trip");
}

static void test_crc_rejects_corruption(void)
{
    simulated_eeprom_t eeprom;
    wear_store_t store;
    int32_t value = 0;
    uint32_t sequence = 0U;

    sim_eeprom_init(&eeprom);
    CHECK(wear_store_init(&store, &eeprom, 0U, 2U));
    CHECK(wear_store_save(&store, 42));

    eeprom.bytes[8] ^= 0x01U;

    CHECK(!wear_store_load(&store, &value, &sequence));

    report_pass("CRC rejects corruption");
}

static void test_ab_falls_back_from_corrupt_newest(void)
{
    simulated_eeprom_t eeprom;
    wear_store_t store;
    int32_t value = 0;
    uint32_t sequence = 0U;

    sim_eeprom_init(&eeprom);
    CHECK(wear_store_init(&store, &eeprom, 0U, 2U));
    CHECK(wear_store_save(&store, 111));
    CHECK(wear_store_save(&store, 222));

    eeprom.bytes[WEAR_SLOT_SIZE + 8U] ^= 0x01U;

    CHECK(wear_store_load(&store, &value, &sequence));
    CHECK(value == 111);
    CHECK(sequence == 0U);

    report_pass("A/B falls back from corrupt newest slot");
}

static void test_ab_survives_every_injected_cut(void)
{
    simulated_eeprom_t baseline;
    wear_store_t baseline_store;

    sim_eeprom_init(&baseline);
    CHECK(wear_store_init(&baseline_store, &baseline, 0U, 2U));
    CHECK(wear_store_save(&baseline_store, 111));

    simulated_eeprom_t completed = baseline;
    wear_store_t completed_store;
    CHECK(wear_store_init(&completed_store, &completed, 0U, 2U));
    sim_eeprom_arm_power_cut(&completed, SIZE_MAX);
    CHECK(wear_store_save(&completed_store, 222));
    const size_t required_programs = completed.writes_since_arm;

    for (size_t cut = 0U; cut < required_programs; ++cut)
    {
        simulated_eeprom_t interrupted = baseline;
        wear_store_t interrupted_store;
        int32_t loaded_value = 0;
        uint32_t loaded_sequence = 0U;

        memset(
            interrupted.programmed_per_cell,
            0,
            sizeof(interrupted.programmed_per_cell)
        );
        CHECK(wear_store_init(
            &interrupted_store,
            &interrupted,
            0U,
            2U
        ));
        sim_eeprom_arm_power_cut(&interrupted, cut);
        CHECK(!wear_store_save(&interrupted_store, 222));
        CHECK(wear_store_load(
            &interrupted_store,
            &loaded_value,
            &loaded_sequence
        ));
        CHECK(loaded_value == 111);
        CHECK(loaded_sequence == 0U);
    }

    report_pass("A/B survives every injected cut");
}

static void test_one_slot_cannot_preserve_old_record(void)
{
    simulated_eeprom_t eeprom;
    wear_store_t store;
    int32_t value = 0;
    uint32_t sequence = 0U;

    sim_eeprom_init(&eeprom);
    CHECK(wear_store_init(&store, &eeprom, 0U, 1U));
    CHECK(wear_store_save(&store, 111));

    sim_eeprom_arm_power_cut(&eeprom, 1U);
    CHECK(!wear_store_save(&store, 222));
    CHECK(!wear_store_load(&store, &value, &sequence));

    report_pass("one slot cannot preserve the old record");
}

static void test_circular_rotation_distributes_commits(void)
{
    simulated_eeprom_t eeprom;
    wear_store_t store;
    size_t commits_per_slot[WEAR_MAX_SLOTS] = {0U};
    int32_t value = 0;
    uint32_t sequence = 0U;

    sim_eeprom_init(&eeprom);
    CHECK(wear_store_init(
        &store,
        &eeprom,
        0U,
        WEAR_MAX_SLOTS
    ));

    for (int32_t current = 0; current < 800; ++current)
    {
        size_t latest_slot = 0U;

        CHECK(wear_store_save(&store, current));
        CHECK(wear_store_latest_slot(&store, &latest_slot));
        CHECK(latest_slot < WEAR_MAX_SLOTS);
        ++commits_per_slot[latest_slot];
    }

    for (size_t index = 0U; index < WEAR_MAX_SLOTS; ++index)
    {
        CHECK(commits_per_slot[index] == 100U);
    }

    CHECK(wear_store_load(&store, &value, &sequence));
    CHECK(value == 799);
    CHECK(sequence == 799U);

    report_pass("circular rotation distributes commits");
}

static void test_sequence_comparison_crosses_rollover(void)
{
    CHECK(wear_sequence_is_newer(UINT32_MAX, UINT32_MAX - 1U));
    CHECK(wear_sequence_is_newer(0U, UINT32_MAX));
    CHECK(wear_sequence_is_newer(1U, 0U));
    CHECK(!wear_sequence_is_newer(UINT32_MAX, 0U));
    CHECK(!wear_sequence_is_newer(0U, 0U));

    report_pass("sequence comparison crosses rollover");
}

int main(void)
{
    test_blank_eeprom_has_no_record();
    test_one_record_round_trip();
    test_crc_rejects_corruption();
    test_ab_falls_back_from_corrupt_newest();
    test_ab_survives_every_injected_cut();
    test_one_slot_cannot_preserve_old_record();
    test_circular_rotation_distributes_commits();
    test_sequence_comparison_crosses_rollover();

    if (failure_count != 0)
    {
        fprintf(stderr, "%d lab test(s) failed.\n", failure_count);
        return 1;
    }

    puts("All wear-leveling lab tests passed.");
    return 0;
}

#pragma once
#include <stdio.h>
#include <zephyr/kernel.h>

#define NEC_MAPPING_MAX_NUMBER_COMPANY_IDS 1
#define NEC_MAPPING_MAX_NUMBER_MAPPINGS 10

#define APPLE_TV_REMOTE_NEC_ID 0x87ee


typedef struct NEC_mapping
{
    uint32_t nec_command;
    uint32_t i2c_mapping;
} NEC_mapping;

typedef struct NEC_mapping_list
{
    uint16_t number_items;
    NEC_mapping mapping[NEC_MAPPING_MAX_NUMBER_MAPPINGS];
} NEC_mapping_list;


typedef struct NEC_km_lookup
{
    uint16_t company_ID;
    NEC_mapping_list * mapping;
} NEC_km_lookup;

typedef struct NEC_key_mapping_collection
{
    uint8_t repeat_times;
    uint8_t number_devices;
    NEC_km_lookup lookup[NEC_MAPPING_MAX_NUMBER_COMPANY_IDS];
} NEC_key_mapping_collection;

extern const NEC_key_mapping_collection NEC_collection;
char nec_mapping_find(uint16_t company_id, uint32_t command, NEC_mapping * mapping, const NEC_key_mapping_collection *NEC_collection);


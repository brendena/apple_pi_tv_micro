 #include "nec_mapping.h"

char nec_mapping_find(uint16_t company_id, 
                      uint32_t command, 
                      NEC_mapping * mapping, 
                      const NEC_key_mapping_collection *NEC_collection)
{
    uint16_t i = 0;
    NEC_mapping_list * nec_list = NULL; 
    if(company_id == 0 || mapping == NULL || NEC_collection == NULL)
    {
        return -EINVAL;
    }

    for(i = 0; i < NEC_collection->number_devices; i++)
    {
        if(NEC_collection->lookup[i].company_ID == company_id)
        {
            nec_list = NEC_collection->lookup[i].mapping;
        }
    }

    if(nec_list == NULL)
    {
        return -EINVAL;
    }

    for(i = 0; i < nec_list->number_items; i++)
    {
        if(nec_list->mapping[i].nec_command == command)
        {
            mapping = &nec_list->mapping[i];
            break;
        }
    }

    if( i >= nec_list->number_items)
    {
        return -EINVAL;
    }
    return 0;
}


//current collection of mappings
const NEC_mapping_list NEC_apple_remote_list = 
{
    .number_items = 7,
    .mapping ={
        {0xA607, 0},  //right
        {0xA608, 0}
    }
};


const NEC_key_mapping_collection NEC_collection = {
    .repeat_times = 10,
    .number_devices = 1,
    .lookup = {
        {APPLE_TV_REMOTE_NEC_ID, &NEC_apple_remote_list}
    }
};
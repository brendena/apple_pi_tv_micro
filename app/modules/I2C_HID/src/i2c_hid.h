#include <zephyr/kernel.h>


char i2c_hid_target_set_i2c_hid_desc_params(const struct device *dev,
                         uint16_t max_input_buffer,
                         uint16_t max_output_buffer,  
                         unsigned char *device_hid_desc_buffer, 
                         unsigned char  device_hid_desc_size);

char i2c_hid_target_set_hid_buffer(const struct device *dev, void * buff, uint16_t buff_size);

/*
 * Copyright (c) 2017 BayLibre, SAS
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT zephyr_i2c_target_hid

#include <zephyr/sys/util.h>
#include <zephyr/kernel.h>
#include <errno.h>
#include <zephyr/drivers/i2c.h>
#include <string.h>

#include "defines.h"
#include "i2c_hid_types.h"
#include <zephyr/drivers/gpio.h>

#define LOG_LEVEL CONFIG_I2C_HID_LOG_LEVEL
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(i2c_HID);

struct i2c_hid_target_data {
	const struct device *dev;
	struct i2c_target_config config;
	struct gpio_dt_spec *int_gpio;
	i2c_hid_descriptor_t i2c_hid_descriptor;
	uint16_t i2c_hid_descriptor_report;
	uint8_t *device_hid_descriptor_buffer;
	uint8_t *buffer;
	uint32_t buffer_idx;
	uint16_t reg;
	I2C_HID_REPORT_TYPE report_type;
    I2C_HID_CMD i2c_cmd;
	uint8_t cmd_buff[2];
	uint8_t hid_response_buffer[CONFIG_I2C_HID_MAX_SIZE_HID_BUFFER];
	uint16_t num_bytes_data_ready; 
	bool write;
	bool ready_send_data;
	
};

struct i2c_hid_target_config {
	struct i2c_dt_spec bus;
	struct gpio_dt_spec int_gpio;
	uint32_t buffer_size;
	uint8_t *buffer;
};


char i2c_hid_target_set_i2c_hid_desc_params(const struct device *dev,
                         uint16_t max_input_buffer,
                         uint16_t max_output_buffer,  
                         unsigned char *device_hid_desc_buffer, 
                         unsigned char  device_hid_desc_size)
{
	struct i2c_hid_target_data *data = dev->data;

	if(max_input_buffer  > CONFIG_I2C_HID_MAX_SIZE_HID_BUFFER || 
	   max_output_buffer > CONFIG_I2C_HID_MAX_SIZE_HID_BUFFER)
	{
		LOG_ERR("buffer too small");
		return -EINVAL;
	}

	data->device_hid_descriptor_buffer = device_hid_desc_buffer;
	data->i2c_hid_descriptor.wMaxInputLength = max_input_buffer;
	data->i2c_hid_descriptor.wMaxOutputLength = max_output_buffer;
	data->i2c_hid_descriptor.wReportDescLength = device_hid_desc_size;

	return 0;
}




char i2c_hid_target_set_hid_buffer(const struct device *dev, void * buff, uint16_t buff_size){
	struct i2c_hid_target_data *data = dev->data;
	
	if(buff_size > CONFIG_I2C_HID_MAX_SIZE_HID_BUFFER)
	{
		LOG_ERR("buffer size is too large");
		return -EINVAL;
	}
	if(data->ready_send_data == 0)
	{
		LOG_WRN("sending data early");
		return -EAGAIN;
	}


	memcpy(data->hid_response_buffer, (unsigned char*)&buff_size, sizeof(buff_size));
	memcpy(&data->hid_response_buffer[2], buff, buff_size);
	data->num_bytes_data_ready = buff_size;

	int rc = gpio_pin_configure_dt(data->int_gpio, GPIO_OUTPUT_ACTIVE);
	if (rc < 0) {
		LOG_ERR("interrupt gpio - coudln't set gpio ");
		return rc;
	}
	

	return 0;
}




//include/zephyr/usb/class/hid.h
/*
 * @brief Callback which is called when a write request is received from the master.
 * @param config Pointer to the target configuration.
 */
int sample_target_write_requested_cb(struct i2c_target_config *config)
{
	LOG_INF("sample target write requested");
	struct i2c_hid_target_data *data = CONTAINER_OF(config,
				struct i2c_hid_target_data,
				config);
	data->write = 1;
	return 0;
}

/*
 * @brief Callback which is called when a write is received from the master.
 * @param config Pointer to the target configuration.
 * @param val The byte received from the master.
 */
int sample_target_write_received_cb(struct i2c_target_config *config, uint8_t val)
{
	LOG_INF("sample target write received: 0x%02x", val);
	struct i2c_hid_target_data *data = CONTAINER_OF(config,
					struct i2c_hid_target_data,
					config);
	if(data->buffer_idx == 0 ){
		data->reg = val;
	}else if(data->buffer_idx == 1){
		data->reg += val << 8 ;
	}
	else if(data->reg == data->i2c_hid_descriptor.wCommandRegister){
		if(data->buffer_idx == 2){
			data->cmd_buff[0] = val;
		}else if(data->buffer_idx == 3){
			data->cmd_buff[1] = val;
		}
		else{
			LOG_ERR("Can only have a 2 byte command");
		}
	}
	else{
		LOG_ERR("wrote to much unless this is to a HID def.....");
	}


	data->buffer_idx++;
	//last_byte = val;
	return 0;
}

/*
 * @brief Callback which is called when a read request is received from the master.
 * @param config Pointer to the target configuration.
 * @param val Pointer to the byte to be sent to the master.
 */
int sample_target_read_requested_cb(struct i2c_target_config *config, uint8_t *val)
{

	struct i2c_hid_target_data *data = CONTAINER_OF(config,
						struct i2c_hid_target_data,
						config);
	if(data->reg == data->i2c_hid_descriptor_report)
	{
		LOG_INF("read - descriptor_report");
		data->buffer = (unsigned char*)&data->i2c_hid_descriptor;
	}
	else if(data->reg == data->i2c_hid_descriptor.wReportDescRegister)
	{
		LOG_INF("read - ReportDescRegister");
		data->buffer = data->device_hid_descriptor_buffer;
		data->ready_send_data = 1; 
	}
	else if(data->num_bytes_data_ready > 0)
	{
		data->buffer = data->hid_response_buffer;		
	}
	else
	{
		LOG_INF("read - blank");
		data->buffer = 0;
	}
	
	if(data->buffer == 0)
	{
		*val = 0;
	}
	else
	{
		*val = data->buffer[0];
		data->buffer_idx = 1;
	}
	LOG_INF("sample target read 0x%02x request: 0x%02x", data->reg, *val);
	return 0;
}

/*
 * @brief Callback which is called when a read is processed from the master.
 * @param config Pointer to the target configuration.
 * @param val Pointer to the next byte to be sent to the master.
 */
int sample_target_read_processed_cb(struct i2c_target_config *config, uint8_t *val)
{	
	struct i2c_hid_target_data *data = CONTAINER_OF(config,
						struct i2c_hid_target_data,
						config);

	if(data->buffer == 0)
	{
		*val = 0;
	}
	else
	{
		*val = data->buffer[data->buffer_idx];
		data->buffer_idx++;
		LOG_INF("sample target read processed: 0x%02x", *val);
	}
	
	return 0;
}

/*
 * @brief Callback which is called when the master sends a stop condition.
 * @param config Pointer to the target configuration.
 */
int sample_target_stop_cb(struct i2c_target_config *config)
{
	struct i2c_hid_target_data *data = CONTAINER_OF(config,
						struct i2c_hid_target_data,
						config);

	if(data->write == 0){
		data->i2c_cmd = 0;
		data->reg  = 0;
		data->num_bytes_data_ready = 0;
		//after read happened interrupt high
		gpio_pin_configure_dt(data->int_gpio, GPIO_OUTPUT_INACTIVE);
	}

	if(data->reg == data->i2c_hid_descriptor.wCommandRegister)
	{
		data->i2c_cmd = data->cmd_buff[1] & 0xf;
		data->report_type = data->cmd_buff[0] & 0b11 >> 4;
	
		if(data->i2c_cmd != I2C_HID_CMD_SET_POWER)
		{
			gpio_pin_configure_dt(data->int_gpio, GPIO_OUTPUT_ACTIVE);
		}
		else
		{                
			if(data->report_type == 0 ){
				//power is turned on
			}
			data->i2c_cmd = 0;
		}
	}
	
	data->reg = 0;
	data->buffer_idx = 0;
	data->write = 0;
	data->cmd_buff[0] = 0;
	data->cmd_buff[1] = 0;
	LOG_INF("sample target stop callback");
	return 0;
}

static struct i2c_target_callbacks sample_target_callbacks = {
	.write_requested = sample_target_write_requested_cb,
	.write_received = sample_target_write_received_cb,
	.read_requested = sample_target_read_requested_cb,
	.read_processed = sample_target_read_processed_cb,
	.stop = sample_target_stop_cb,
};


static int i2c_hid_target_init(const struct device *dev)
{
	struct i2c_hid_target_data *data = dev->data;
	const struct i2c_hid_target_config *cfg = dev->config;
	int rc = 0;

	if (!device_is_ready(cfg->bus.bus)) {
		LOG_ERR("I2C controller device not ready");
		return -ENODEV;
	}

	if (!gpio_is_ready_dt(&cfg->int_gpio)) {
		LOG_ERR("interrupt gpio not ready");
		return -ENODEV;
	}

	rc = gpio_pin_configure_dt(&cfg->int_gpio, GPIO_OUTPUT_INACTIVE);
	if (rc < 0) {
		LOG_ERR("failed to init interrupt gpio");
		return -EINVAL;
	}

	data->dev = dev;
	data->config.address = I2C_SLAVE_ADDRESS;
	data->config.callbacks = &sample_target_callbacks;
	data->int_gpio = &cfg->int_gpio;
	data->write = 0;
	return 0;
}


static int hid_target_register(const struct device *dev)
{
	const struct i2c_hid_target_config *cfg = dev->config;
	struct i2c_hid_target_data *data = dev->data;
	LOG_INF("bus  number %d", cfg->bus.bus);
	return i2c_target_register(cfg->bus.bus, &data->config);
}

static int hid_target_unregister(const struct device *dev)
{
	const struct i2c_hid_target_config *cfg = dev->config;
	struct i2c_hid_target_data *data = dev->data;

	return i2c_target_unregister(cfg->bus.bus, &data->config);
}

static DEVICE_API(i2c_target, api_funcs) = {
	.driver_register = hid_target_register,
	.driver_unregister = hid_target_unregister,
};


#define I2C_HID_INIT(inst)						         \
	static struct i2c_hid_target_data				     \
		i2c_hid_target_##inst##_dev_data = {		     \
			.i2c_hid_descriptor_report = DT_INST_PROP(inst, descriptor_register), \
			.i2c_hid_descriptor = { 				     \
				wHIDDescLength : HID_DESCRIPTOR_LENGTH,      \
				bcdVersion : HID_DESCRIPTOR_VERSION,         \
				wReportDescLength : sizeof(i2c_hid_descriptor_t), \
				wReportDescRegister : DT_INST_PROP(inst, report_descriptor_register), \
				wInputRegister : DT_INST_PROP(inst, input_register), \
				wMaxInputLength : 0, \
				wOutputRegister : DT_INST_PROP(inst, output_register), \
				wMaxOutputLength : 0, 					   \
				wCommandRegister : DT_INST_PROP(inst, command_register),\
				wDataRegister : DT_INST_PROP(inst, data_register), \
				wVendorID : 0,  \
				wProductID : 0, \
				wVersionID : 0, \
				RESERVED : 0    \
			}               \
		};											\
									                \
	static const struct i2c_hid_target_config		\
		i2c_hid_target_##inst##_cfg = {			\
		.bus = I2C_DT_SPEC_INST_GET(inst),		\
		.int_gpio = GPIO_DT_SPEC_INST_GET(inst, int_gpios),	\
	};		                                    \
	DEVICE_DT_INST_DEFINE(inst,					\
			    &i2c_hid_target_init,			\
			    NULL,			\
			    &i2c_hid_target_##inst##_dev_data,	\
			    &i2c_hid_target_##inst##_cfg,		\
			    POST_KERNEL,				\
			    CONFIG_I2C_TARGET_INIT_PRIORITY,		\
			    &api_funcs);

DT_INST_FOREACH_STATUS_OKAY(I2C_HID_INIT)

/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/i2c.h>
#include "defines.h"
#include "i2c_hid_types.h"


/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS   1000

/* The devicetree node identifier for the "led0" alias. */
#define LED0_NODE DT_ALIAS(led0)

/*
 * A build error on this line means your board is unsupported.
 * See the sample documentation for information on how to fix this.
 */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

static const struct device * i2c_bus = DEVICE_DT_GET(DT_NODELABEL(i2c1));
static char last_byte;







i2c_hid_descriptor_t i2c_hid_descriptor = {
    wHIDDescLength : HID_DESCRIPTOR_LENGTH, //always 
    bcdVersion : HID_DESCRIPTOR_VERSION,//1.0 
    wReportDescLength : 2,//sizeof(HID_KEYBOARD_REPORT_DESC), 
    wReportDescRegister : HID_I2C_REPORT_DESCRIPTOR_REGISTER,
    wInputRegister : HID_I2C_INPUT_REGISTER, 
    wMaxInputLength : sizeof(i2c_hid_keyboard_t), 
    wOutputRegister : HID_I2C_OUTPUT_REGISTER,
    wMaxOutputLength : 4, //we don't have a output register
    wCommandRegister : HID_I2C_COMMAND_REGISTER,
    wDataRegister : HID_I2C_DATA_REGISTER,
    wVendorID : 0,
    wProductID : 0,
    wVersionID : 0,
    RESERVED : 0
} ;


//include/zephyr/usb/class/hid.h
/*
 * @brief Callback which is called when a write request is received from the master.
 * @param config Pointer to the target configuration.
 */
int sample_target_write_requested_cb(struct i2c_target_config *config)
{
	printk("sample target write requested\n");
	return 0;
}

/*
 * @brief Callback which is called when a write is received from the master.
 * @param config Pointer to the target configuration.
 * @param val The byte received from the master.
 */
int sample_target_write_received_cb(struct i2c_target_config *config, uint8_t val)
{
	printk("sample target write received: 0x%02x\n", val);
	last_byte = val;
	return 0;
}

/*
 * @brief Callback which is called when a read request is received from the master.
 * @param config Pointer to the target configuration.
 * @param val Pointer to the byte to be sent to the master.
 */
int sample_target_read_requested_cb(struct i2c_target_config *config, uint8_t *val)
{
	printk("sample target read request: 0x%02x\n", *val);
	*val = 0x42;
	return 0;
}

/*
 * @brief Callback which is called when a read is processed from the master.
 * @param config Pointer to the target configuration.
 * @param val Pointer to the next byte to be sent to the master.
 */
int sample_target_read_processed_cb(struct i2c_target_config *config, uint8_t *val)
{
	printk("sample target read processed: 0x%02x\n", *val);
	*val = 0x43;
	return 0;
}

/*
 * @brief Callback which is called when the master sends a stop condition.
 * @param config Pointer to the target configuration.
 */
int sample_target_stop_cb(struct i2c_target_config *config)
{
	printk("sample target stop callback\n");
	return 0;
}

static struct i2c_target_callbacks sample_target_callbacks = {
	.write_requested = sample_target_write_requested_cb,
	.write_received = sample_target_write_received_cb,
	.read_requested = sample_target_read_requested_cb,
	.read_processed = sample_target_read_processed_cb,
	.stop = sample_target_stop_cb,
};

int main(void)
{
	int ret;
	bool led_state = true;


	struct i2c_target_config target_cfg = {
		.address = I2C_SLAVE_ADDRESS,
		.callbacks = &sample_target_callbacks,
	};


	if (!gpio_is_ready_dt(&led)) {
		return 0;
	}

	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return 0;
	}

	while (1) {
		ret = gpio_pin_toggle_dt(&led);
		if (ret < 0) {
			return 0;
		}

		led_state = !led_state;
		printf("LED state: %s\n", led_state ? "ON" : "OFF");
		k_msleep(SLEEP_TIME_MS);
	}
	return 0;
}

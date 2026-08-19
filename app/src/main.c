/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/logging/log.h>
#include "i2c_hid.h"
#include "i2c_hid_common_descriptors.h"
#include "pio_ir_nec.h"
#include "nec_mapping.h"


LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS   1000

/* The devicetree node identifier for the "led0" alias. */
#define LED0_NODE DT_ALIAS(led0)

/*
 * A build error on this line means your board is unsupported.
 * See the sample documentation for information on how to fix this.
 */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

static char last_byte;

static const struct device *i2c_hid = DEVICE_DT_GET(DT_NODELABEL(i2c_hid));

static const struct device *pio_nec = DEVICE_DT_GET(DT_NODELABEL(pio_nec));


NEC_mapping mapping;
static uint32_t last_command = 0;
void pio_ir_message_callback(const struct device *dev, uint16_t address, uint16_t command)
{
	LOG_INF("got something %x, %x", address,command);
	last_command = command;
 
	if(nec_mapping_find(address, command, &mapping, &NEC_collection) == 0)
	{
		LOG_INF("found it");
	}
}

void pio_nec_repeat_call(const struct device *dev)
{
	LOG_INF("repeat");
}

int main(void)
{
	int ret;
	bool led_state = true;


	if (!device_is_ready(i2c_hid)) {
		return 0;
	}

	if(!device_is_ready(pio_nec)) {
		return 0;
	}

	pio_ir_nec_set_callback(pio_nec, pio_ir_message_callback, pio_nec_repeat_call);
	
	if(i2c_hid_target_set_i2c_hid_desc_params(i2c_hid, 
						   sizeof(i2c_hid_keyboard_t), 0, 
						   keyboard_hid_descriptor, 
						   sizeof(keyboard_hid_descriptor)) < 0)
	{
		LOG_ERR("Failed to register i2c target driver\n");
		return 0;
	}

	if (i2c_target_driver_register(i2c_hid) < 0) {
		LOG_ERR("Failed to register i2c target driver\n");
		return 0;
	}

	if (!gpio_is_ready_dt(&led)) {
		return 0;
	}

	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return 0;
	}

	i2c_hid_keyboard_t keypress = {0};
	while (1) {
		ret = gpio_pin_toggle_dt(&led);
		if (ret < 0) {
			return 0;
		}

		//keypress.keypress[0] = 0x04;
		//i2c_hid_target_set_hid_buffer(i2c_hid, &keypress, sizeof(keypress));

		led_state = !led_state;
		LOG_INF("LED state: %s", led_state ? "ON" : "OFF");
		k_msleep(10);


		//keypress.keypress[0] = 0x00;
		//i2c_hid_target_set_hid_buffer(i2c_hid, &keypress, sizeof(keypress));
		k_msleep(SLEEP_TIME_MS);
	}
	return 0;
}

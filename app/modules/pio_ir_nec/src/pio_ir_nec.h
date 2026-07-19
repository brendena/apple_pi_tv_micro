/*
 * Copyright (c) 2026
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_MODULES_PIO_IR_NEC_PIO_IR_NEC_H_
#define ZEPHYR_MODULES_PIO_IR_NEC_PIO_IR_NEC_H_

#include <zephyr/device.h>
#include <stdint.h>

/**
 * @brief Callback invoked whenever a valid NEC frame has been decoded.
 *
 * @param dev      pio-ir-nec device that produced the frame.
 * @param address  8 bit device address (already validated against its complement).
 * @param command  8 bit command byte (already validated against its complement).
 */
typedef void (*pio_ir_nec_callback_t)(const struct device *dev, uint16_t address,
				      uint16_t command);



/**
 * @brief Callback invoked whenever a valid NEC repeat message happens.
 */
typedef void (*pio_ir_nec_repeat_callback_t)(const struct device *dev);



/**
 * @brief Register the callback used to report decoded NEC frames.
 *
 * @param dev      pio-ir-nec device.
 * @param callback function to call for every decoded frame, or NULL to disable reporting.
 *
 * @retval 0 on success.
 */
int pio_ir_nec_set_callback(const struct device *dev, pio_ir_nec_callback_t callback, pio_ir_nec_repeat_callback_t repeat_callback);

#endif /* ZEPHYR_MODULES_PIO_IR_NEC_PIO_IR_NEC_H_ */

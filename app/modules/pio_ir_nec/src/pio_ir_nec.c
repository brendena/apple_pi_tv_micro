/*
 * Copyright (c) 2026
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT zephyr_pio_ir_nec

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/misc/pio_rpi_pico/pio_rpi_pico.h>
#include <zephyr/irq.h>
#include <zephyr/kernel.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(pio_ir_nec, CONFIG_PIO_IR_NEC_LOG_LEVEL);

#include "pio_ir_nec.h"
#include "pio/nec_receive.pio.h"

struct pio_ir_nec_config {
	const struct device *piodev;
	void (*irq_config)(const struct device *dev);
	uint8_t pin;
};

struct pio_ir_nec_data {
	const struct device *dev;
	size_t sm;
	struct k_work_delayable poll_work;
	pio_ir_nec_callback_t callback;
	pio_ir_nec_repeat_callback_t repeat_callback;
};

/*
 * NEC frames are 32 bits: address, ~address, command, ~command (LSB first, already
 * shifted right into the ISR by the PIO program). A frame is only reported if both
 * complement checks pass, since corrupted/partial frames are common with IR noise.
 */
static void pio_ir_nec_decode(const struct device *dev, uint32_t frame)
{
	struct pio_ir_nec_data *data = dev->data;
	uint16_t address = frame & 0xFFFF;
	uint16_t command = (frame >> 16) & 0xFFFF;



	LOG_DBG("%s: address=0x%04x command=0x%04x", dev->name, address, command);

	if (data->callback) {
		data->callback(dev, address, command);
	}
}

/*
 * PIO0_IRQ_0 fires when the PIO program executes `irq set 0`, i.e. it detected a
 * NEC repeat frame. Clear the PIO flag and forward the event to the user callback.
 */
static void pio_ir_nec_isr(const struct device *dev)
{
	const struct pio_ir_nec_config *config = dev->config;
	struct pio_ir_nec_data *data = dev->data;
	PIO pio = pio_rpi_pico_get_pio(config->piodev);

	pio_interrupt_clear(pio, 0);

	if (data->repeat_callback) {
		data->repeat_callback(dev);
	}
}


//Why are we polling????
static void pio_ir_nec_poll(struct k_work *work)
{
	struct k_work_delayable *dwork = k_work_delayable_from_work(work);
	struct pio_ir_nec_data *data = CONTAINER_OF(dwork, struct pio_ir_nec_data, poll_work);
	const struct device *dev = data->dev;
	const struct pio_ir_nec_config *config = dev->config;
	PIO pio = pio_rpi_pico_get_pio(config->piodev);

	while (!pio_sm_is_rx_fifo_empty(pio, data->sm)) {
		pio_ir_nec_decode(dev, pio_sm_get(pio, data->sm));
	}

	k_work_reschedule(dwork, K_MSEC(CONFIG_PIO_IR_NEC_POLL_INTERVAL_MS));
}

int pio_ir_nec_set_callback(const struct device *dev, pio_ir_nec_callback_t callback, pio_ir_nec_repeat_callback_t repeat_callback)
{
	struct pio_ir_nec_data *data = dev->data;

	if(callback != NULL){
		data->callback = callback;
	}
	if(repeat_callback != NULL){
		data->repeat_callback = repeat_callback;
	}

	return 0;
}

static int pio_ir_nec_init(const struct device *dev)
{
	const struct pio_ir_nec_config *config = dev->config;
	struct pio_ir_nec_data *data = dev->data;
	PIO pio;
	uint offset;
	int ret;

	if (!device_is_ready(config->piodev)) {
		LOG_ERR("%s: PIO device not ready", dev->name);
		return -ENODEV;
	}

	ret = pio_rpi_pico_allocate_sm(config->piodev, &data->sm);
	if (ret < 0) {
		LOG_ERR("%s: failed to allocate PIO state machine (%d)", dev->name, ret);
		return ret;
	}

	pio = pio_rpi_pico_get_pio(config->piodev);

	offset = pio_add_program(pio, &nec_receive_program);

	nec_receive_program_init(pio, data->sm, offset, config->pin);

	config->irq_config(dev);

	data->dev = dev;
	k_work_init_delayable(&data->poll_work, pio_ir_nec_poll);
	k_work_schedule(&data->poll_work, K_MSEC(CONFIG_PIO_IR_NEC_POLL_INTERVAL_MS));

	return 0;
}

#define PIO_IR_NEC_INIT(inst)                                                             \
	static struct pio_ir_nec_data pio_ir_nec_data_##inst;                              \
                                                                                           \
	static void pio_ir_nec_irq_config_##inst(const struct device *dev)                 \
	{                                                                                  \
		IRQ_CONNECT(DT_IRQ_BY_IDX(DT_INST_PARENT(inst), 0, irq),                   \
			    DT_IRQ_BY_IDX(DT_INST_PARENT(inst), 0, priority),             \
			    pio_ir_nec_isr, DEVICE_DT_INST_GET(inst), 0);                 \
		irq_enable(DT_IRQ_BY_IDX(DT_INST_PARENT(inst), 0, irq));                   \
	}                                                                                  \
                                                                                           \
	static const struct pio_ir_nec_config pio_ir_nec_config_##inst = {                 \
		.piodev = DEVICE_DT_GET(DT_INST_PARENT(inst)),                             \
		.irq_config = pio_ir_nec_irq_config_##inst,                                \
		.pin = DT_INST_GPIO_PIN(inst, input_gpios),                                \
	};                                                                                 \
                                                                                           \
	DEVICE_DT_INST_DEFINE(inst, pio_ir_nec_init, NULL, &pio_ir_nec_data_##inst,        \
			      &pio_ir_nec_config_##inst, POST_KERNEL,                      \
			      CONFIG_PIO_IR_NEC_INIT_PRIORITY, NULL);

DT_INST_FOREACH_STATUS_OKAY(PIO_IR_NEC_INIT)

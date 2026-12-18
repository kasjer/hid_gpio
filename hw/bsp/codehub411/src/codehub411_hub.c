/*
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements.  See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership.  The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License.  You may obtain a copy of the License at
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied.  See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */
#include "os/mynewt.h"

#if MYNEWT_VAL(CODEHUB411_HUB)

#include <stdio.h>

#include "bsp/bsp.h"
#include "bsp/codehub411_hub.h"
#include "hal/hal_bsp.h"
#include "hal/hal_gpio.h"
#include "console/console.h"
#include "usb2517/usb2517.h"

#define HUB_CONFIGURE_RETRIES   3
#define HUB_PWR_DEBOUNCE_MS     200

static const int port_en_pins[BSP_HUB_PORT_COUNT] = {
    BSP_PORTEN1_PIN,
    BSP_PORTEN2_PIN,
    BSP_PORTEN3_PIN,
    BSP_PORTEN4_PIN,
    BSP_PORTEN5_PIN,
    BSP_PORTEN6_PIN,
    BSP_PORTEN7_PIN,
};

static struct os_mutex hub_lock;
static bool hub_attached;
static bool hub_cfg_self_powered;
static uint32_t hub_configure_count;
/* USB serial number string, hex of the MCU unique ID */
static char hub_serial[USB2517_STR_MAX + 1];

static struct os_event pwr_st_ev;
static struct os_callout pwr_st_debounce;

static bool
ext_power_present(void)
{
    return hal_gpio_read(BSP_PWR_ST_PIN) != 0;
}

static uint8_t
ports_get(void)
{
    uint8_t mask = 0;
    int i;

    for (i = 0; i < BSP_HUB_PORT_COUNT; i++) {
        if (hal_gpio_read(port_en_pins[i])) {
            mask |= 1u << i;
        }
    }

    return mask;
}

static void
ports_apply(uint8_t mask)
{
    int i;

    for (i = 0; i < BSP_HUB_PORT_COUNT; i++) {
        hal_gpio_write(port_en_pins[i], (mask >> i) & 1);
    }
}

static void
serial_init(void)
{
    uint8_t id[16];
    int len;
    int i;

    if (!MYNEWT_VAL(CODEHUB411_HUB_SERIAL_FROM_UID)) {
        return;
    }

    len = hal_bsp_hw_id(id, sizeof(id));
    if (len > USB2517_STR_MAX / 2) {
        len = USB2517_STR_MAX / 2;
    }
    for (i = 0; i < len; i++) {
        snprintf(&hub_serial[2 * i], 3, "%02X", id[i]);
    }
}

int
codehub411_hub_restart(void)
{
    struct usb2517_cfg cfg = {
        .vid = MYNEWT_VAL(CODEHUB411_HUB_VID),
        .pid = MYNEWT_VAL(CODEHUB411_HUB_PID),
        .did = MYNEWT_VAL(CODEHUB411_HUB_DID),
        .port_disable = 0,
        .manufacturer = MYNEWT_VAL(CODEHUB411_HUB_MANUFACTURER),
        .product = MYNEWT_VAL(CODEHUB411_HUB_PRODUCT),
        .serial = hub_serial,
    };
    uint8_t port_mask;
    int attempt;
    int rc = -1;

    os_mutex_pend(&hub_lock, OS_TIMEOUT_NEVER);

    /*
     * PRTPWRx are not driven while the hub is in reset, so keep the MCU side
     * of every port off until the hub is configured.
     */
    port_mask = ports_get();
    ports_apply(0);
    hub_attached = false;

    for (attempt = 1; attempt <= HUB_CONFIGURE_RETRIES; attempt++) {
        /* RESET_N low for at least 1 us, hub ready 500 us after release */
        hal_gpio_write(BSP_HUB_RESET_N_PIN, 0);
        os_time_delay(os_time_ms_to_ticks32(10));
        hal_gpio_write(BSP_HUB_RESET_N_PIN, 1);
        os_time_delay(os_time_ms_to_ticks32(5));

        /* Self-powered only when the board runs from J5 */
        cfg.self_powered = ext_power_present();

        rc = usb2517_configure(BSP_HUB_I2C_NUM, &cfg);
        if (rc == 0) {
            break;
        }
        console_printf("hub: configure attempt %d failed\n", attempt);
    }

    if (rc != 0) {
        /* Leave the hub in reset, it cannot work unconfigured */
        hal_gpio_write(BSP_HUB_RESET_N_PIN, 0);
        console_printf("hub: USB2517 not responding on SMBus\n");
    } else {
        hub_attached = true;
        hub_cfg_self_powered = cfg.self_powered;
        hub_configure_count++;
        ports_apply(port_mask);

        console_printf("hub: attached, %s-powered, ports 0x%02x\n",
                       cfg.self_powered ? "self" : "bus", port_mask);
    }

    os_mutex_release(&hub_lock);

    return rc;
}

void
codehub411_hub_ports_set(uint8_t mask, bool on)
{
    uint8_t port_mask;

    mask &= CODEHUB411_HUB_PORT_MASK_ALL;

    os_mutex_pend(&hub_lock, OS_TIMEOUT_NEVER);
    port_mask = ports_get();
    if (on) {
        port_mask |= mask;
    } else {
        port_mask &= ~mask;
    }
    ports_apply(port_mask);
    os_mutex_release(&hub_lock);
}

void
codehub411_hub_status_get(struct codehub411_hub_status *status)
{
    os_mutex_pend(&hub_lock, OS_TIMEOUT_NEVER);
    status->attached = hub_attached;
    status->cfg_self_powered = hub_cfg_self_powered;
    status->configure_count = hub_configure_count;
    status->port_mask = ports_get();
    status->ext_power = ext_power_present();
    os_mutex_release(&hub_lock);
}

int
codehub411_hub_regs_read(uint8_t reg, uint8_t *data, uint16_t len)
{
    int rc;

    os_mutex_pend(&hub_lock, OS_TIMEOUT_NEVER);
    rc = usb2517_read(BSP_HUB_I2C_NUM, reg, data, len);
    os_mutex_release(&hub_lock);

    return rc;
}

/*
 * Power source changed (J5 plugged or unplugged). The hub reports self/bus
 * power in its descriptors, so it has to be configured again. This
 * reconnects all downstream devices, like the USB2517 dynamic power mode.
 */
static void
pwr_st_debounce_cb(struct os_event *ev)
{
    struct codehub411_hub_status status;

    codehub411_hub_status_get(&status);
    console_printf("hub: power from %s\n",
                   status.ext_power ? "J5 (external)" : "J1 (upstream)");

    if (MYNEWT_VAL(CODEHUB411_HUB_POWER_AUTO_RESTART) &&
        status.attached && status.ext_power != status.cfg_self_powered) {
        codehub411_hub_restart();
    }
}

static void
pwr_st_ev_cb(struct os_event *ev)
{
    os_callout_reset(&pwr_st_debounce,
                     os_time_ms_to_ticks32(HUB_PWR_DEBOUNCE_MS));
}

static void
pwr_st_isr(void *arg)
{
    os_eventq_put(os_eventq_dflt_get(), &pwr_st_ev);
}

void
codehub411_hub_init(void)
{
    int i;

    /* Ensure this function only gets called by sysinit. */
    SYSINIT_ASSERT_ACTIVE();

    os_mutex_init(&hub_lock);

    for (i = 0; i < BSP_HUB_PORT_COUNT; i++) {
        hal_gpio_init_out(port_en_pins[i], 0);
    }
    hal_gpio_init_out(BSP_HUB_RESET_N_PIN, 0);

    pwr_st_ev.ev_cb = pwr_st_ev_cb;
    os_callout_init(&pwr_st_debounce, os_eventq_dflt_get(),
                    pwr_st_debounce_cb, NULL);
    hal_gpio_irq_init(BSP_PWR_ST_PIN, pwr_st_isr, NULL, HAL_GPIO_TRIG_BOTH,
                      HAL_GPIO_PULL_NONE);
    hal_gpio_irq_enable(BSP_PWR_ST_PIN);

    serial_init();

    if (codehub411_hub_restart() == 0) {
        codehub411_hub_ports_set(MYNEWT_VAL(CODEHUB411_HUB_PORT_MASK), true);
    }
}

#endif

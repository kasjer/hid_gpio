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
#ifndef H_CODEHUB411_HUB_H
#define H_CODEHUB411_HUB_H

#include <stdbool.h>
#include <stdint.h>

#include "bsp/bsp.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Bit (n - 1) of a port mask is port n, n = 1..BSP_HUB_PORT_COUNT */
#define CODEHUB411_HUB_PORT_BIT(n)      (1u << ((n) - 1))
#define CODEHUB411_HUB_PORT_MASK_ALL    ((1u << BSP_HUB_PORT_COUNT) - 1)

struct codehub411_hub_status {
    /* Hub configured over SMBus and attached upstream */
    bool attached;
    /* Hub was configured as self-powered */
    bool cfg_self_powered;
    /* Board is currently powered from J5 (TPS2121 IN1) */
    bool ext_power;
    /* Ports enabled by the MCU (PORTENx pin levels) */
    uint8_t port_mask;
    /* Number of successful hub configurations since boot */
    uint32_t configure_count;
};

/**
 * Resets the USB2517, loads its configuration and attaches it upstream.
 * Port power is cut for the duration and restored afterwards.
 * Called automatically at sysinit when CODEHUB411_HUB is enabled.
 *
 * @return 0 on success.
 */
int codehub411_hub_restart(void);

/**
 * Enables or disables power on the ports in mask (MCU side, PORTENx).
 * The host can still switch a port off through the hub (PRTPWRx).
 * PORTENx pins can also be driven directly with hal_gpio, current pin
 * levels are preserved when the hub is configured again.
 */
void codehub411_hub_ports_set(uint8_t mask, bool on);

void codehub411_hub_status_get(struct codehub411_hub_status *status);

/** Reads USB2517 registers [reg, reg + len) over SMBus. */
int codehub411_hub_regs_read(uint8_t reg, uint8_t *data, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif /* H_CODEHUB411_HUB_H */

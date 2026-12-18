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
#ifndef H_BSP_H
#define H_BSP_H

#include <inttypes.h>
#include <mcu/mcu.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Define special stackos sections */
#define sec_data_core   __attribute__((section(".data.core")))
#define sec_bss_core    __attribute__((section(".bss.core")))
#define sec_noinit      __attribute__((section(".noinit")))

/* More convenient section placement macros. */
#define bssnz_t sec_noinit

extern uint8_t _ram_start;

#define RAM_SIZE        (128 * 1024)

/* Board has no LED and no button */

/* Number of downstream ports (USB2517 ports 1..7, connectors J101..J701) */
#define BSP_HUB_PORT_COUNT      7

/*
 * PORTENx: MCU half of the port power enable. Port VBUS is on only when both
 * PORTENx (MCU) and PRTPWRx (USB2517) are high (NAND -> AP2141 active-low EN).
 * 100k pull-downs keep ports off while the MCU is in reset.
 */
#define BSP_PORTEN1_PIN         MCU_GPIO_PORTB(0)
#define BSP_PORTEN2_PIN         MCU_GPIO_PORTA(7)
#define BSP_PORTEN3_PIN         MCU_GPIO_PORTA(6)
#define BSP_PORTEN4_PIN         MCU_GPIO_PORTA(5)
#define BSP_PORTEN5_PIN         MCU_GPIO_PORTA(4)
#define BSP_PORTEN6_PIN         MCU_GPIO_PORTA(3)
#define BSP_PORTEN7_PIN         MCU_GPIO_PORTA(2)

/* USB2517 RESET_N, active low, pulled down: hub held in reset until set */
#define BSP_HUB_RESET_N_PIN     MCU_GPIO_PORTB(8)

/*
 * TPS2121 ST (open drain, 100k pull-up to 3V3):
 * high - powered from IN1 (J5, power-only USB-C), hub can be self-powered
 * low  - powered from IN2 (J1, upstream VBUS), hub is bus-powered
 */
#define BSP_PWR_ST_PIN          MCU_GPIO_PORTB(9)

/* I2C interface (HAL number) connected to USB2517 SMBus */
#define BSP_HUB_I2C_NUM         0

#ifdef __cplusplus
}
#endif

#endif  /* H_BSP_H */

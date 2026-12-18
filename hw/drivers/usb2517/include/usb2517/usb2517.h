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
#ifndef H_USB2517_H
#define H_USB2517_H

#include <stdbool.h>
#include <stdint.h>

/* 7-bit SMBus address, CFG_SEL[2:0] = 001 */
#define USB2517_SMBUS_ADDR      0x2c

/* Register map (datasheet DS00001598C, table 7-1) */
#define USB2517_REG_VIDL        0x00
#define USB2517_REG_VIDM        0x01
#define USB2517_REG_PIDL        0x02
#define USB2517_REG_PIDM        0x03
#define USB2517_REG_DIDL        0x04
#define USB2517_REG_DIDM        0x05
#define USB2517_REG_CFG1        0x06
#define USB2517_REG_CFG2        0x07
#define USB2517_REG_CFG3        0x08
#define USB2517_REG_NRD         0x09
#define USB2517_REG_PDS         0x0a
#define USB2517_REG_PDB         0x0b
#define USB2517_REG_MAXPS       0x0c
#define USB2517_REG_MAXPB       0x0d
#define USB2517_REG_HCMCS       0x0e
#define USB2517_REG_HCMCB       0x0f
#define USB2517_REG_PWRT        0x10
#define USB2517_REG_LANGIDH     0x11
#define USB2517_REG_LANGIDL     0x12
#define USB2517_REG_MFRSL       0x13
#define USB2517_REG_PRDSL       0x14
#define USB2517_REG_SERSL       0x15
#define USB2517_REG_MFRSTR      0x16
#define USB2517_REG_PRDSTR      0x54
#define USB2517_REG_SERSTR      0x92
#define USB2517_REG_BOOSTUP     0xf6
#define USB2517_REG_BOOST75     0xf7
#define USB2517_REG_BOOST40     0xf8
#define USB2517_REG_PRTSP       0xfa
#define USB2517_REG_PRTR12      0xfb
#define USB2517_REG_PRTR34      0xfc
#define USB2517_REG_PRTR56      0xfd
#define USB2517_REG_PRTR7       0xfe
#define USB2517_REG_STCD        0xff

/* CFG1 */
#define USB2517_CFG1_SELF_BUS_PWR       0x80
#define USB2517_CFG1_HS_DISABLE         0x20
#define USB2517_CFG1_MTT_ENABLE         0x10
#define USB2517_CFG1_EOP_DISABLE        0x08
#define USB2517_CFG1_CURRENT_SNS_GANGED 0x00
#define USB2517_CFG1_CURRENT_SNS_PORT   0x02
#define USB2517_CFG1_CURRENT_SNS_NONE   0x04
#define USB2517_CFG1_PORT_PWR           0x01

/* CFG2 */
#define USB2517_CFG2_DYNAMIC            0x80
#define USB2517_CFG2_OC_TIMER_8MS       0x20
#define USB2517_CFG2_COMPOUND           0x08

/* CFG3 */
#define USB2517_CFG3_PRTMAP_EN          0x08
#define USB2517_CFG3_STRING_EN          0x01

/* STCD */
#define USB2517_STCD_INTF_PW_DN         0x04
#define USB2517_STCD_RESET              0x02
#define USB2517_STCD_USB_ATTACH         0x01

/* Max string length in characters */
#define USB2517_STR_MAX         31

#define USB2517_REG_COUNT       256

struct usb2517_cfg {
    uint16_t vid;
    uint16_t pid;
    uint16_t did;
    bool self_powered;
    /* Bit n set = port n disabled (n = 1..7), bit 0 unused */
    uint8_t port_disable;
    const char *manufacturer;
    const char *product;
    const char *serial;
};

/**
 * Builds the full register image for the given configuration.
 *
 * @param cfg   Hub configuration.
 * @param regs  USB2517_REG_COUNT bytes, filled with register values.
 */
void usb2517_build_regs(const struct usb2517_cfg *cfg, uint8_t *regs);

/**
 * Writes registers with SMBus block writes.
 *
 * @return 0 on success, non-zero on I2C error.
 */
int usb2517_write(uint8_t i2c_num, uint8_t reg, const uint8_t *data,
                  uint16_t len);

/**
 * Reads registers with SMBus block reads.
 *
 * @return 0 on success, non-zero on I2C error.
 */
int usb2517_read(uint8_t i2c_num, uint8_t reg, uint8_t *data, uint16_t len);

/**
 * Loads the configuration (registers 0x00..0xfe), reads it back (a mismatch
 * is only reported) and sets USB_ATTACH, after which the hub connects to the
 * upstream host. The hub must be fresh out of reset (registers are write
 * protected after attach).
 *
 * @return 0 on success, non-zero on I2C write error.
 */
int usb2517_configure(uint8_t i2c_num, const struct usb2517_cfg *cfg);

#endif /* H_USB2517_H */

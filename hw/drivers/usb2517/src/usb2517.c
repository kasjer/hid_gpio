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
#include <string.h>

#include "os/mynewt.h"
#include "hal/hal_i2c.h"
#include "console/console.h"

#include "usb2517/usb2517.h"

/* Block transfers allow up to 32 data bytes, use the same 16 as Linux */
#define USB2517_CHUNK           16
#define USB2517_I2C_TIMEOUT     (OS_TICKS_PER_SEC / 10)

static void
put_string(uint8_t *regs, uint8_t len_reg, uint8_t str_reg, const char *str)
{
    size_t len;
    size_t i;

    if (str == NULL) {
        return;
    }

    len = strlen(str);
    if (len > USB2517_STR_MAX) {
        len = USB2517_STR_MAX;
    }

    regs[len_reg] = len;
    /* UTF-16LE, ASCII only */
    for (i = 0; i < len; i++) {
        regs[str_reg + 2 * i] = (uint8_t)str[i];
        regs[str_reg + 2 * i + 1] = 0;
    }
}

void
usb2517_build_regs(const struct usb2517_cfg *cfg, uint8_t *regs)
{
    bool strings;

    memset(regs, 0, USB2517_REG_COUNT);

    regs[USB2517_REG_VIDL] = cfg->vid & 0xff;
    regs[USB2517_REG_VIDM] = cfg->vid >> 8;
    regs[USB2517_REG_PIDL] = cfg->pid & 0xff;
    regs[USB2517_REG_PIDM] = cfg->pid >> 8;
    regs[USB2517_REG_DIDL] = cfg->did & 0xff;
    regs[USB2517_REG_DIDM] = cfg->did >> 8;

    /*
     * Individual port power switching (PRTPWR1..7 are wired separately).
     * Port-by-port over-current sensing: OCS_N pins are not connected but have
     * internal pull-ups, so they never report over-current.
     */
    regs[USB2517_REG_CFG1] = USB2517_CFG1_MTT_ENABLE |
                             USB2517_CFG1_EOP_DISABLE |
                             USB2517_CFG1_CURRENT_SNS_PORT |
                             USB2517_CFG1_PORT_PWR;
    if (cfg->self_powered) {
        regs[USB2517_REG_CFG1] |= USB2517_CFG1_SELF_BUS_PWR;
    }
    regs[USB2517_REG_CFG2] = USB2517_CFG2_OC_TIMER_8MS;

    regs[USB2517_REG_PDS] = cfg->port_disable & 0xfe;
    regs[USB2517_REG_PDB] = cfg->port_disable & 0xfe;

    /* Internal defaults: 2 mA self-powered, 100 mA bus-powered, 100 ms */
    regs[USB2517_REG_MAXPS] = 0x01;
    regs[USB2517_REG_MAXPB] = 0x32;
    regs[USB2517_REG_HCMCS] = 0x01;
    regs[USB2517_REG_HCMCB] = 0x32;
    regs[USB2517_REG_PWRT] = 0x32;

    strings = (cfg->manufacturer && cfg->manufacturer[0]) ||
              (cfg->product && cfg->product[0]) ||
              (cfg->serial && cfg->serial[0]);
    if (strings) {
        regs[USB2517_REG_CFG3] |= USB2517_CFG3_STRING_EN;
        /* English (US) */
        regs[USB2517_REG_LANGIDH] = 0x04;
        regs[USB2517_REG_LANGIDL] = 0x09;
        put_string(regs, USB2517_REG_MFRSL, USB2517_REG_MFRSTR,
                   cfg->manufacturer);
        put_string(regs, USB2517_REG_PRDSL, USB2517_REG_PRDSTR, cfg->product);
        put_string(regs, USB2517_REG_SERSL, USB2517_REG_SERSTR, cfg->serial);
    }
}

int
usb2517_write(uint8_t i2c_num, uint8_t reg, const uint8_t *data, uint16_t len)
{
    struct hal_i2c_master_data xfer;
    uint8_t buf[2 + USB2517_CHUNK];
    uint16_t n;
    int rc;

    while (len > 0) {
        n = len > USB2517_CHUNK ? USB2517_CHUNK : len;

        /* Block write: register, byte count, data */
        buf[0] = reg;
        buf[1] = n;
        memcpy(&buf[2], data, n);

        xfer.address = USB2517_SMBUS_ADDR;
        xfer.buffer = buf;
        xfer.len = 2 + n;
        rc = hal_i2c_master_write(i2c_num, &xfer, USB2517_I2C_TIMEOUT, 1);
        if (rc != 0) {
            return rc;
        }

        reg += n;
        data += n;
        len -= n;
    }

    return 0;
}

int
usb2517_read(uint8_t i2c_num, uint8_t reg, uint8_t *data, uint16_t len)
{
    struct hal_i2c_master_data xfer;
    uint8_t buf[1 + USB2517_CHUNK];
    uint16_t n;
    int rc;

    while (len > 0) {
        n = len > USB2517_CHUNK ? USB2517_CHUNK : len;

        /* Block read: register, repeated start, byte count, data */
        xfer.address = USB2517_SMBUS_ADDR;
        xfer.buffer = &reg;
        xfer.len = 1;
        rc = hal_i2c_master_write(i2c_num, &xfer, USB2517_I2C_TIMEOUT, 0);
        if (rc != 0) {
            return rc;
        }

        xfer.buffer = buf;
        xfer.len = 1 + n;
        rc = hal_i2c_master_read(i2c_num, &xfer, USB2517_I2C_TIMEOUT, 1);
        if (rc != 0) {
            return rc;
        }

        memcpy(data, &buf[1], n);

        reg += n;
        data += n;
        len -= n;
    }

    return 0;
}

int
usb2517_configure(uint8_t i2c_num, const struct usb2517_cfg *cfg)
{
    static uint8_t regs[USB2517_REG_COUNT];
    static uint8_t check[USB2517_REG_COUNT];
    uint8_t stcd;
    int rc;
    int i;

    usb2517_build_regs(cfg, regs);

    /* All registers but STCD */
    rc = usb2517_write(i2c_num, 0x00, regs, USB2517_REG_STCD);
    if (rc != 0) {
        console_printf("usb2517: write failed (%d)\n", rc);
        return rc;
    }

    /* Verification is informative only: attach anyway */
    rc = usb2517_read(i2c_num, 0x00, check, USB2517_REG_STCD);
    if (rc != 0) {
        console_printf("usb2517: read back failed (%d)\n", rc);
    } else {
        for (i = 0; i < USB2517_REG_STCD; i++) {
            if (check[i] != regs[i]) {
                console_printf("usb2517: verify mismatch at 0x%02x: "
                               "wrote 0x%02x read 0x%02x\n",
                               i, regs[i], check[i]);
                break;
            }
        }
    }

    stcd = USB2517_STCD_USB_ATTACH;
    rc = usb2517_write(i2c_num, USB2517_REG_STCD, &stcd, 1);
    if (rc != 0) {
        console_printf("usb2517: attach failed (%d)\n", rc);
    }

    return rc;
}

#!/bin/sh
# Called by newt with:
#  - CORE_PATH is absolute path to @apache-mynewt-core
#  - BSP_PATH is absolute path to hw/bsp/bsp_name
#  - BIN_BASENAME is the path to prefix to target binary,
#    .elf appended to name is the ELF file
#  - FEATURES holds the target features string
#  - EXTRA_JTAG_CMD holds extra parameters to pass to jtag software
#  - RESET set if target should be reset when attaching
#  - NO_GDB set if we should not start gdb to debug
#
# Select the probe with JLINK_SN=<serial>.

. "$CORE_PATH"/hw/scripts/jlink.sh

FILE_NAME=$BIN_BASENAME.elf
JLINK_DEV="STM32F411CE"

jlink_debug

#!/usr/bin/env bash
# Usage: flash.sh file.elf [esc1|nucleo]
# Flash an ELF to one kind of board only (the ESC1 unless told otherwise). Looks
# at every connected ST-LINK for the right chip, so the other board is never
# overwritten: STM32G431 (ESC1) is device ID 0x468, STM32G474 (Nucleo) is 0x469.
set -u
elf=$1
case ${2:-esc1} in
esc1) name=ESC1 id=0x468 ;;
nucleo) name=Nucleo id=0x469 ;;
*)
    echo "Unknown board: $2" >&2
    exit 1
    ;;
esac
prog=${PROGRAMMER:-STM32_Programmer_CLI}

found=""
for sn in $("$prog" -l st-link | grep -a -o 'ST-LINK SN *: *[0-9A-Fa-f]*' | awk '{print $NF}'); do
    if "$prog" -c port=SWD sn="$sn" mode=HOTPLUG | grep -a -q "Device ID *: *$id"; then
        if [ -n "$found" ]; then
            echo "More than one $name is connected. Unplug all but one." >&2
            exit 1
        fi
        found=$sn
    fi
done

if [ -z "$found" ]; then
    echo "No $name found. Plug a USB data cable into the $name's own USB port." >&2
    exit 1
fi

exec "$prog" -c port=SWD sn="$found" -w "$elf" -v -rst

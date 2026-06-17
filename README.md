# gpio-chardev-rpi4

Linux character device driver for Raspberry Pi 4 - GPIO pin control via
`/dev/gpio_led`.

## What It Does

- Registers `/dev/gpio_led` as a character device with a dynamic major number.
- Controls BCM GPIO 17, physical pin 11 on Raspberry Pi 4.
- Uses `class_create()` and `device_create()` so udev creates the device node.
- Exposes a simple user-space interface:
  - write `1` to drive GPIO 17 high
  - write `0` to drive GPIO 17 low
  - read the device to get the current GPIO state
- Includes a user-space PASS/FAIL test binary.

## Files

| File | Purpose |
| --- | --- |
| `gpio_chardev.c` | Linux kernel module implementing the GPIO character device |
| `Makefile` | Build, load, unload, reload, test, and cleanup targets |
| `test_gpio.c` | User-space test program for `/dev/gpio_led` |
| `README.md` | Project documentation |

## Hardware

- Raspberry Pi 4
- Raspberry Pi OS with kernel headers installed
- LED circuit connected to BCM GPIO 17 through a suitable resistor

BCM GPIO 17 maps to physical pin 11 on the Raspberry Pi 4 header.

## Build

Install kernel headers if needed:

```sh
sudo apt update
sudo apt install raspberrypi-kernel-headers build-essential
```

Build the kernel module:

```sh
make
```

Build the user-space test program:

```sh
make test_gpio
```

## Load

```sh
make load
```

This builds the module, inserts `gpio_chardev.ko`, and sets `/dev/gpio_led`
permissions for simple user-space testing.

Check that the device exists:

```sh
ls -l /dev/gpio_led
```

## Manual Test

Turn the LED on:

```sh
echo 1 > /dev/gpio_led
```

Turn the LED off:

```sh
echo 0 > /dev/gpio_led
```

Read the current state:

```sh
cat /dev/gpio_led
```

## Automated Test

```sh
make test
```

Expected output:

```text
PASS: /dev/gpio_led accepts GPIO on/off writes and reports state
```

## Unload

```sh
make unload
```

The module drives GPIO 17 low before releasing the GPIO and unregistering the
character device.

## Notes

This driver uses the legacy Linux GPIO API because it is compact and easy to
inspect for character-driver learning projects. Production drivers on newer
kernels should consider the GPIO descriptor API.

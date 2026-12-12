# Minimyth2 Linux Kernel

[![Donate](https://img.shields.io/badge/Donate-PayPal-green.svg)](https://www.paypal.com/donate/?hosted_button_id=XWV5VJH6L3DF6) for new HW support

Note:
Last years I funded my semi-lab with 15+ various TVboxes by my private money and decided to stop investing my private money - effectively just (and seems only) - to increase sells of tv box vendors.

If you want me to work on various issues or add new hardware support - pls consider donation to help me get required hardware to work on.
Please note that this will also increase my satisfaction from - currently free of charge - work on minimyth2/miniarch.

## What it is

This is repo with mainline Linux kernel tree with all MiniMyth2 patches applied on it

Purpouse is to help anybody who wants to test it or use it.

## Content

- linux dir is directory with kernel tree
- patches is directory with all patches applied on it
- linux-7.3-arm64-armv8.config is kernel config i'm using in MiniMyth2/Miniarch giving me required by my
distros HW support and suitable for development network booting

## Remarks

Patches are numbered with folowing convention:

- 1000-1999: amlogic

- 2000-2999: alwinner

- 3000-3999: rockchip

- 4000-4999: broadcomm

- 5000-5999: qualcomm

- 6000-7999: new socs

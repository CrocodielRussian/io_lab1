#!/bin/bash
set -xue

QEMU=qemu-system-riscv32

# Путь к clang и его флагам
CC=clang
CFLAGS="-std=c11 -O2 -g3 -Wall -Wextra --target=riscv32 -ffreestanding -nostdlib"

# Сборка ядра (исправленный синтаксис)
$CC $CFLAGS -fuse-ld=lld \
    -Wl,-Tkernel.ld -Wl,-Map=kernel.map \
    -o kernel.elf kernel.c

# Запуск QEMU
$QEMU -machine virt -bios default -nographic -serial mon:stdio --no-reboot \
    -kernel kernel.elf
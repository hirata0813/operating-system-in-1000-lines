#!/bin/bash
set -xue

# QEMUのファイルパス
QEMU=qemu-system-riscv32

# clangのパス (Ubuntuの場合は CC=clang)
CC=clang

CFLAGS="-std=c11 -O2 -g3 -Wall -Wextra --target=riscv32-unknown-elf -fuse-ld=lld -fno-stack-protector -ffreestanding -nostdlib -I."

OBJCOPY=/usr/bin/llvm-objcopy

KSRCS="kernel/kernel.c kernel/sbi.c kernel/trap.c kernel/timer.c \
       kernel/memory.c kernel/process.c kernel/virtio.c kernel/fs.c \
       kernel/uart.c kernel/plic.c ringbuffer.c common.c"

ISRCS="invader/invader.c invader/platform_myos.c"

# シェルをビルド
$CC $CFLAGS -Wl,-Tuser.ld -Wl,-Map=shell.map -o shell.elf shell.c user.c common.c # シェルを ELF 形式でビルド
$OBJCOPY --set-section-flags .bss=alloc,contents -O binary shell.elf shell.bin # ELF を生バイナリ(ベースアドレスから実際にメモリに展開される内容)に変換
$OBJCOPY -Ibinary -Oelf32-littleriscv shell.bin shell.bin.o # 生バイナリを，シンボル付きのオブジェクトファイルに変換．シンボルは C 言語から参照できる

# hello をビルド
$CC $CFLAGS -Wl,-Tuser.ld -Wl,-Map=hello.map -o hello.elf hello.c user.c common.c
$OBJCOPY --set-section-flags .bss=alloc,contents -O binary hello.elf hello.bin
$OBJCOPY -Ibinary -Oelf32-littleriscv hello.bin hello.bin.o

# invader をビルド
$CC $CFLAGS -Wl,-Tuser.ld -Wl,-Map=invader.map -o invader.elf $ISRCS user.c common.c
$OBJCOPY --set-section-flags .bss=alloc,contents -O binary invader.elf invader.bin
$OBJCOPY -Ibinary -Oelf32-littleriscv invader.bin invader.bin.o

# カーネルをビルド
$CC $CFLAGS -Wl,-Tkernel.ld -Wl,-Map=kernel.map -o kernel.elf \
    $KSRCS shell.bin.o hello.bin.o invader.bin.o

(cd disk && tar cf ../disk.tar --format=ustar *.txt)

# QEMUを起動
$QEMU -machine virt -bios default -nographic -serial mon:stdio --no-reboot \
    -d unimp,guest_errors,int,cpu_reset -D qemu.log \
    -drive id=drive0,file=disk.tar,format=raw,if=none \
    -device virtio-blk-device,drive=drive0,bus=virtio-mmio-bus.0 \
    -kernel kernel.elf

TARGETS		= code.bin data.bin
all:		$(TARGETS)
clean:
		rm -f *.o *.elf $(TARGETS)

ROM_DIR		= $(IDF_PATH)/components/esp_rom/esp32
SOC_DIR		= $(IDF_PATH)/components/soc/esp32
COMMON_DIR	= $(IDF_PATH)/components/esp_common

CC		= xtensa-esp32-elf-gcc
OC		= xtensa-esp32-elf-objcopy
CPPFLAGS	= -mlongcalls -mtext-section-literals \
		  -I $(COMMON_DIR)/include \
		  -I $(ROM_DIR)/include \
		  -I $(SOC_DIR)/include \
		  -I $(SOC_DIR)/register \
		  -I .
ASFLAGS		=
CFLAGS		= -O2
LDFLAGS		= -nostdlib -L $(ROM_DIR)/ld -L $(SOC_DIR)/ld \
		  -T cpu1.ld -T esp32.rom.ld -T esp32.rom.api.ld -T esp32.rom.libgcc.ld -T esp32.peripherals.ld
LDLIBS		= -lgcc
OCFLAGS		= -O binary


start.o:	start.S

vectors.o:	vectors.S

cpu1.elf:	start.o vectors.o
		$(CC) -o $@ $(LDFLAGS) $^ $(LDLIBS)

code.bin:	cpu1.elf
		$(OC) $(OCFLAGS) -j .text $< $@

data.bin:	cpu1.elf
		$(OC) $(OCFLAGS) -j .rodata -j .data $< $@

# custom parts from here

main.o:		main.c

cpu1.elf:	main.o


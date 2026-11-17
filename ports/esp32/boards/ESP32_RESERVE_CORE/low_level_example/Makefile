TARGETS		= code.bin data.bin
all:		$(TARGETS)
clean:
		rm -f *.o *.elf $(TARGETS)

CC		= xtensa-esp32-elf-gcc
OC		= xtensa-esp32-elf-objcopy
CPPFLAGS	= -mlongcalls -mtext-section-literals
ASFLAGS		=
CFLAGS		= -O2
LDFLAGS		= -nostdlib -T cpu1.ld
LDLIBS		= -lgcc
OCFLAGS		= -O binary

start.o:	start.S

cpu1.elf:	start.o
		$(CC) -o $@ $(LDFLAGS) $^ $(LDLIBS)

code.bin:	cpu1.elf
		$(OC) $(OCFLAGS) -j .text $< $@

data.bin:	cpu1.elf
		$(OC) $(OCFLAGS) -j .rodata -j .data $< $@

# custom parts from here

main.o:		main.c

cpu1.elf:	main.o


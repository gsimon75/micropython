import machine
import cpu1_loader
import inter_cpu_irq
import sys


A_CMD = 0x3fffff40
A_MOTOR_LOAD = 0x3fffff08
A_SPEED = 0x3fffff0c


def set_speed(i):
    machine.mem32[A_CMD] = (5 << 8) | i


def zap():
    for i in range(0x3fffff00, 0x3fffff40, 4):
        machine.mem32[i] = 0


def dump():
    print("\n".join([f"mem[0x{i:08x}]=0x{machine.mem32[i]&0xffffffff:08x}" for i in range(0x3fffff00,0x3fffff40,4)]))


def process_speed_change(_):
    mload = machine.mem32[A_MOTOR_LOAD]
    speed = machine.mem32[A_SPEED]
    print(f"\x1b[s\x1b[1Gmload={mload:3}, speed={speed:3}\x1b[u", end="")


try:
    cpu1_loader.unlock_memory()
    cpu1_loader.load_code("code.bin")
    data_size = 0
    try:
        data_size = cpu1_loader.load_data("data.bin")
    except:
        print("Could not load data.bin")
    cpu1_loader.zero_bss(cpu1_loader.SRAM1_DATA_BASE + data_size, cpu1_loader.SRAM1_DATA_SIZE - data_size)
    inter_cpu_irq.register_handler(process_speed_change)
    cpu1_loader.start()
    print("Up and running")
    sys.ps1 = "mload=???, speed=??? >>> "
except:
    print("Could not load code.bin")


# Other useful stuff:
#inter_cpu_irq.trigger()
#cpu1_loader.start()
#cpu1_loader.stop()

import machine
import os

import cpu1_loader
#import inter_cpu_irq

def reload():
    try:
        cpu1_loader.unlock_memory()
        cpu1_loader.load_code("code.bin")
        try:
            size = cpu1_loader.load_data("data.bin")
            cpu1_loader.zero_bss(cpu1_loader.SRAM1_DATA_BASE + size, cpu1_loader.SRAM1_DATA_SIZE - size)
        except:
            print("Could not load data.bin")
    except:
        print("Could not load code.bin")


#inter_cpu_irq.register_handler(lambda _: print("yadda"))
#inter_cpu_irq.trigger()

reload()
#cpu1_loader.start()
#cpu1_loader.stop()


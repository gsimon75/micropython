import machine
import struct
import uctypes
import time

# Memory region boundaries
POOL1_IRAM_BASE = 0x40078000
POOL1_IRAM_SIZE = 0x8000       # 32 KiB (0x40078000 - 0x4007FFFF)

SRAM1_DATA_BASE = 0x3FFE0800
SRAM1_DATA_SIZE = 0x1F800      # 126 KiB (0x3FFE0800 - 0x3FFFFFFF)

# DPORT registers (classic ESP32)
DPORT_APPCPU_CTRL_A_REG   = 0x3FF0002C  # Bit 0: RESETTING
DPORT_APPCPU_CTRL_B_REG   = 0x3FF00030  # Bit 0: CLKGATE_EN
DPORT_APPCPU_CTRL_C_REG   = 0x3FF00034  # Bit 0: RUNSTALL
DPORT_APPCPU_CTRL_D_REG   = 0x3FF00038  # 32-bit BOOT_ADDR
DPORT_APP_CACHE_CTRL_REG  = 0x3FF00058  # Bit 3: APP_CACHE_ENABLE
DPORT_APP_CACHE_CTRL1_REG = 0x3FF00060  # Bus mask bits
DPORT_CACHE_MUX_MODE_REG  = 0x3FF0007C  # Bits 1:0: CACHE_MUX_MODE


def stop():
    """Ensure Core 1 is stalled, held in reset, and clock-gated."""
    machine.mem32[DPORT_APPCPU_CTRL_C_REG] |= 1      # RUNSTALL = 1
    machine.mem32[DPORT_APPCPU_CTRL_A_REG] |= 1      # RESETTING = 1
    machine.mem32[DPORT_APPCPU_CTRL_B_REG] &= ~1     # CLKGATE_EN = 0


def unlock_memory():
    """Route SRAM0 Pool 1 (0x40078000) to IRAM and unmask Core 1 buses."""
    stop()
    # Disable APP flash cache
    machine.mem32[DPORT_APP_CACHE_CTRL_REG] &= ~(1 << 3)
    # Route Pool 1 (upper 32 KiB of SRAM0) to IRAM instead of APP cache
    machine.mem32[DPORT_CACHE_MUX_MODE_REG] = (
        machine.mem32[DPORT_CACHE_MUX_MODE_REG] & ~0x3
    ) | 1
    # Unmask IRAM0 (bit 0), IRAM1 (bit 1), DRAM1 (bit 2), DRAM0 (bit 4); keep DROM0 masked (bit 3)
    ctrl1 = machine.mem32[DPORT_APP_CACHE_CTRL1_REG]
    ctrl1 = (ctrl1 & ~0x1F) | (1 << 3)
    machine.mem32[DPORT_APP_CACHE_CTRL1_REG] = ctrl1


def load_code(path, base_addr=POOL1_IRAM_BASE, max_size=POOL1_IRAM_SIZE):
    """Load binary file into IRAM using 32-bit aligned word writes."""
    buf = bytearray(512)
    offset = 0
    with open(path, "rb") as f:
        while True:
            n = f.readinto(buf)
            if not n:
                break
            if offset + n > max_size:
                raise ValueError(f"Code binary exceeds dest; addr=0x{base_addr:08x} max_size=0x{max_size:x}")
            # Pad tail to 4-byte multiple if file size isn't word-aligned
            rem = n & 3
            if rem:
                for i in range(4 - rem):
                    buf[n + i] = 0
                n += 4 - rem
            for i in range(0, n, 4):
                word = struct.unpack_from("<I", buf, i)[0]
                machine.mem32[base_addr + offset + i] = word
            offset += n
    return offset


def load_data(path, base_addr=SRAM1_DATA_BASE, max_size=SRAM1_DATA_SIZE):
    """Load binary file directly into SRAM1 Data Bus using f.readinto()."""
    with open(path, "rb") as f:
        # Check size first
        size = f.seek(0, 2)
        f.seek(0)
        if size > max_size:
            raise ValueError(f"Data binary exceeds dest; addr=0x{base_addr:08x} max_size=0x{max_size:x}")
        if size > 0:
            dest = uctypes.bytearray_at(base_addr, size)
            n = f.readinto(dest)
            if n != size:
                raise IOError("Short read loading data binary")
    return size


def zero_bss(start_addr, length):
    """Zero-initialize Core 1 .bss region in SRAM1 Data Bus."""
    if start_addr < SRAM1_DATA_BASE or (start_addr + length) > (SRAM1_DATA_BASE + SRAM1_DATA_SIZE):
        raise ValueError("BSS range outside reserved SRAM1 region")
    if length > 0:
        buf = uctypes.bytearray_at(start_addr, length)
        for i in range(length):
            buf[i] = 0


def start(entry_addr=POOL1_IRAM_BASE):
    """Set boot vector, enable clock, release reset, and un-stall Core 1."""
    stop()
    machine.mem32[DPORT_APPCPU_CTRL_D_REG] = entry_addr
    machine.mem32[DPORT_APPCPU_CTRL_B_REG] |= 1      # Enable Core 1 clock
    machine.mem32[DPORT_APPCPU_CTRL_A_REG] |= 1      # Assert reset
    time.sleep_us(10)
    machine.mem32[DPORT_APPCPU_CTRL_A_REG] &= ~1     # Release reset
    time.sleep_us(10)
    machine.mem32[DPORT_APPCPU_CTRL_C_REG] &= ~1     # Un-stall Core 1!


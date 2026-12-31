#!/usr/bin/env python3
"""
Runs the compiled ARM binaries from the RCM payload to the DMC home screen.

Only the hardware drivers are replaced (same idea as sim.c). The relocators,
decompression, FAT access, the version check, the chainload and the interface
are the real machine code.

chain.py <loader payload> <its hekate.elf> <dmc build folder> <sd image> <screenshot.raw> [volup] [taps=x,y;x,y...]
"""
import os, struct, sys
from elftools.elf.elffile import ELFFile
from unicorn import *
from unicorn.arm_const import *

payload, loader_elf, build, img, shot = sys.argv[1:6]
volup = 'volup' in sys.argv
taps = [tuple(map(int, t.split(','))) for a in sys.argv if a.startswith('taps=') for t in a[5:].split(';')]
end = 800 + 100 * len(taps)
sd = open(img, 'r+b')
secs = os.path.getsize(img) // 512

HW = '''bpmp ccplex clock di vic i2c irq timer mc sdram minerva smmu gpio pinmux pmc se tsec uart fuse kfuse
sdmmc sdmmc_driver emmc bq24193 max17050 max7762x max77620-rtc hw_init btn ianos actmon regulator_5v touch joycon
tmp451 fan bm92t36 usbd xusbd usb_gadget_ums usb_gadget_hid nx_emmc_bis ramdisk'''.split()

class Image:
    def __init__(self, elf, objs):
        self.elf = ELFFile(open(elf, 'rb'))
        tab = self.elf.get_section_by_name('.symtab')
        self.sym = {s.name: s['st_value'] for s in tab.iter_symbols() if s['st_info']['type'] == 'STT_FUNC'}
        # Hardware functions of this image, taken from the object files.
        self.hw = set()
        for o in HW:
            p = f'{objs}/{o}.o'
            if not os.path.exists(p):
                continue
            t = ELFFile(open(p, 'rb')).get_section_by_name('.symtab')
            for s in t.iter_symbols():
                if s['st_info']['type'] == 'STT_FUNC' and s['st_info']['bind'] == 'STB_GLOBAL' and s.name in self.sym:
                    self.hw.add(s.name)

uc = Uc(UC_ARCH_ARM, UC_MODE_ARM)
uc.ctl_set_cpu_model(UC_CPU_ARM_926)
uc.mem_map(0, 0x100000)
uc.mem_map(0x40000000, 0x40000)
uc.mem_map(0x50000000, 0x30000000)
uc.mem_map(0x80000000, 0x7FFF0000)

now = [1000000]
loops = [0]
log = lambda *a: print('chain:', *a, flush=True)
r = lambda n: uc.reg_read(UC_ARM_REG_R0 + n)
u32 = lambda a: struct.unpack('<I', uc.mem_read(a, 4))[0]

def sd_io(write):
    # The storage is identified by the sector count set below.
    st, sec, num, buf = r(0), r(1), r(2), r(3)
    if u32(st + 0x18) != secs:
        return 1
    sd.seek(sec * 512)
    if write:
        sd.write(bytes(uc.mem_read(buf, num * 512)))
    else:
        uc.mem_write(buf, sd.read(num * 512))
    return 0

def init_sd():
    uc.mem_write(r(0) + 0x18, struct.pack('<I', secs))
    return 0

def freq():
    if stage == 'nyx' and r(0) == 1600000:
        loops[0] += 1
        now[0] += 5000
        if loops[0] > end:
            open(shot, 'wb').write(uc.mem_read(0xF6600000, 1280 * 720 * 4))
            log('interface runs, screenshot taken')
            uc.emu_stop()
    return 0

def usleep(m):
    def f():
        now[0] += r(0) * m
        return 0
    return f

def deinit():
    log('hand over to the next stage')
    return 0

def touch():
    n, k = divmod(loops[0] - 700, 100)
    on = 0 <= n < len(taps) and k < 30
    x, y = taps[n] if on else (0, 0)
    uc.mem_write(r(0) + 8, struct.pack('<HHIII', x, y, 0, on, on))
    return 0

IMPL = {
    'touch_poll': touch,
    'sdmmc_storage_read': lambda: sd_io(False), 'sdmmc_storage_write': lambda: sd_io(True),
    'sdmmc_storage_init_sd': init_sd, 'sdmmc_get_sd_inserted': lambda: 1,
    'get_tmr_us': lambda: now[0], 'get_tmr_ms': lambda: now[0] // 1000, 'get_tmr_s': lambda: now[0] // 1000000,
    'usleep': usleep(1), 'msleep': usleep(1000), 'minerva_change_freq': freq, 'hw_deinit': deinit,
    'display_init_window_a_pitch': lambda: 0xF5A00000,
    'btn_read_vol': lambda: 4 if volup else 0,
    'emmc_get_mode': lambda: 4, 'emmc_initialize': lambda: 1,
    'max17050_get_property': lambda: (uc.mem_write(r(1), struct.pack('<I', {6: 82 << 8, 9: 4012}.get(r(0), 0))), 0)[1],
}

stage = 'loader'
hooks = []

def enter(image):
    """Replace the hardware functions of the image that was just loaded."""
    for name in image.hw:
        a, thumb = image.sym[name] & ~1, image.sym[name] & 1
        if name in IMPL:
            def cb(uc, addr, size, f):
                uc.reg_write(UC_ARM_REG_R0, f() & 0xFFFFFFFF)
                uc.reg_write(UC_ARM_REG_PC, uc.reg_read(UC_ARM_REG_LR))
            hooks.append(uc.hook_add(UC_HOOK_CODE, cb, IMPL[name], a, a))
        else:
            uc.mem_write(a, struct.pack('<HH', 0x2000, 0x4770) if thumb else struct.pack('<II', 0xE3A00000, 0xE12FFF1E)) # mov r0, #0; bx lr

def on_main(uc, addr, size, arg):
    global stage
    name, image = arg
    # Same address in another image? Compare the code.
    sec = next(s for s in image.elf.iter_segments() if s['p_type'] == 'PT_LOAD' and s['p_vaddr'] <= addr < s['p_vaddr'] + s['p_filesz'])
    ofs = addr - sec['p_vaddr']
    if uc.mem_read(addr, 32) != sec.data()[ofs:ofs + 32] or stage == name:
        return
    stage = name
    for h in hooks:
        uc.hook_del(h)
    hooks.clear()
    ver = bytes(uc.mem_read(0x4000811C, 3)).decode('latin1') if name != 'nyx' else ''
    log(f'{name}: ipl_main reached', '.'.join(ver) and 'version ' + '.'.join(ver))
    enter(image)

images = {'loader-hekate': Image(loader_elf, os.path.dirname(loader_elf)),
          'dmc-hekate': Image(f'{build}/hekate/hekate.elf', f'{build}/hekate'),
          'nyx': Image(f'{build}/nyx/nyx.elf', f'{build}/nyx')}
for n, i in images.items():
    a = i.sym['ipl_main'] & ~1
    uc.hook_add(UC_HOOK_CODE, on_main, (n, i), a, a)

def bad(uc, access, addr, size, value, arg):
    log(f'bad access {addr:08X} pc {uc.reg_read(UC_ARM_REG_PC):08X} stage {stage}')
    return False
uc.hook_add(UC_HOOK_MEM_INVALID, bad)

uc.mem_write(0x40010000, open(payload, 'rb').read()) # Where the boot ROM puts an RCM payload.
uc.reg_write(UC_ARM_REG_CPSR, 0xD3)
uc.reg_write(UC_ARM_REG_SP, 0x40008000)
try:
    uc.emu_start(0x40010000, 0xFFFFFFFC, timeout=50 * 1000000)
except UcError as e:
    log('error', e, hex(uc.reg_read(UC_ARM_REG_PC)))
log('end in stage', stage, 'pc', hex(uc.reg_read(UC_ARM_REG_PC)), 'loops', loops[0])
sys.exit(0 if loops[0] > end else 1)

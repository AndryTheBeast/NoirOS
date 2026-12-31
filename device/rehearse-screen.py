# The firmware file that goes onto the X3, started in the emulator by the X3's own bootloader, in a copy of the backup. The emulator has no key
# voltages, no card and no screen: their answers are planted into the copy.  python device/rehearse-screen.py [SECONDS]
# A screen that gets done: our firmware stays, on trial. One that never does: after 20 s it goes back to the stock firmware by itself.
import hashlib, importlib.util, struct, subprocess, sys, time
from pathlib import Path
root=Path(__file__).resolve().parent.parent
if len(sys.argv)<3:
    s=sys.argv[1] if len(sys.argv)>1 else '50'; ps=[subprocess.Popen([sys.executable,__file__,s,w]) for w in '02']; sys.exit(max(p.wait() for p in ps))
wait=int(sys.argv[2]); seconds=int(sys.argv[1])
spec=importlib.util.spec_from_file_location('install', root/'device/install.py'); I=importlib.util.module_from_spec(spec); spec.loader.exec_module(I)
nm=next((I.ESP/'tools/tools/riscv32-esp-elf').glob('*/riscv32-esp-elf/bin/riscv32-esp-elf-nm.exe'))
sym={l.split()[2]:int(l.split()[0],16) for l in subprocess.run([str(nm),str(I.WORK/'build/x3.elf')],capture_output=True,text=True).stdout.splitlines() if len(l.split())==3}
image=bytearray((I.WORK/'build/x3.bin').read_bytes())
def li(rd,v): return struct.pack('<I',(v&0xfff)<<20|rd<<7|0x13)
RET=struct.pack('<I',0x00008067); full=struct.pack('<III',0x000017b7,0xfff78793&0xffffffff,0x00f62023)  # lui a5,1; addi a5,a5,-1; sw a5,0(a2)
stubs={'adc_oneshot_read':full+li(10,0)+RET,'sdmmc_card_init':li(10,0x107)+RET,'spi_device_polling_transmit':li(10,0)+RET,'epd_wait':li(10,wait)+RET}
at=24; n=image[1]; segs=[]
for _ in range(n):
    a,l=struct.unpack_from('<II',image,at); segs.append((a,l,at+8)); at+=8+l
end=(at+16)&~15; x=image[end-1]
for name,code in stubs.items():
    v=sym[name]; o=next(f+v-a for a,l,f in segs if a<=v<a+l)
    for i,b in enumerate(code): x^=image[o+i]^b; image[o+i]=b
image[end-1]=x; image[end:end+32]=hashlib.sha256(image[:end]).digest()
f=bytearray((root/'device/backup/x3-stock-1.bin').read_bytes()); stock=bytes(f)
for a,d in I.plan(lambda a,n: bytes(f[a:a+n]), bytes(image)): f[a:a+len(d)]=d
copy=root/f'device/backup/rehearsal-{wait}.bin'; copy.write_bytes(f)
try:
    exe=next((I.ESP/'tools/tools/qemu-riscv32').glob('*/qemu/bin/qemu-system-riscv32.exe'))
    q=subprocess.Popen([str(exe),'-display','none','-monitor','none','-serial','null','-machine','esp32c3','-drive',f'file={copy},if=mtd,format=raw','-global','driver=timer.esp32c3.timg,property=wdt_disable,value=true'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
    last=None; t=time.time()
    while time.time()-t<seconds:
        time.sleep(1); r=I.records(copy.read_bytes()[0xE000:0x10000])
        if r!=last: last=r
    q.kill(); q.wait(); g=copy.read_bytes(); good=g[0x780000:0xEF0000]==stock[0x780000:0xEF0000] and g[:0xE000]==stock[:0xE000] and last==([(7,1),(6,2)] if not wait else [(7,3),(6,2)])
    print('good  ' if good else 'NOT GOOD  ', 'a screen that never gets done: back to the stock firmware' if wait else 'a screen that gets done: ours stays, on trial', last, flush=True)
finally: copy.unlink(missing_ok=True)
sys.exit(0 if good else 1)

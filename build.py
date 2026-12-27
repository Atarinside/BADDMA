#!/usr/bin/env python3
# Copyright (c) 2026 Atarinside.com - GPL v2 ou ultérieure / GPL v2 or later (voir/see LICENSE)
"""Builds bin/BADDMA.PRG (the same file works as BADDMA.ACC).
Needs Python 3 and, on Debian / Ubuntu: apt install gcc-m68k-linux-gnu
Other toolchain prefix: CROSS=m68k-elf- python3 build.py"""
import subprocess,struct,re,os
os.chdir(os.path.dirname(os.path.abspath(__file__))); X=os.environ.get('CROSS','m68k-linux-gnu-')
s=open('src/baddma.c',encoding='utf-8').read()                     # UTF-8 -> Atari character set
b=b''.join(bytes([0xb6]) if c=='À' else c.encode('cp437') for c in s)   # error if a letter does not exist on the Atari
open('atari.c','wb').write(b)
subprocess.check_call([X+'gcc','-m68000','-Os','-ffreestanding','-fno-builtin','-fno-jump-tables','-fno-store-merging','-mstrict-align','-fno-pic','-fno-pie','-fomit-frame-pointer','-fno-asynchronous-unwind-tables','-finput-charset=ISO-8859-1','-fexec-charset=ISO-8859-1','-Wall','-Wno-misleading-indentation','-Wno-parentheses','-c','atari.c','-o','c.o'])
subprocess.check_call([X+'as','-m68000','-o','d.o','src/start.S']); subprocess.check_call([X+'as','-m68000','-o','t.o','src/tests.S'])
open('l.ld','w').write('SECTIONS{ .text 0:{ d.o(.text) *(.text*) *(.rodata*) *(.data*) . = ALIGN(2);} .bss :{ *(.bss*) *(COMMON) . = ALIGN(4);} /DISCARD/ :{ *(.comment) *(.note*) *(.eh_frame) } }')
subprocess.check_call([X+'ld','-T','l.ld','--emit-relocs','-o','p.elf','d.o','c.o','t.o'])
subprocess.check_call([X+'objcopy','-O','binary','-j','.text','p.elf','p.bin']); t=open('p.bin','rb').read(); t+=b'\0'*(len(t)&1)
bss=[int(l.split()[2],16) for l in subprocess.run([X+'objdump','-h','p.elf'],capture_output=True,text=True).stdout.split('\n') if ' .bss ' in l][0]
r=set()
for a,k in re.findall(r'^([0-9a-f]+)\s+(R_68K_\w+)',subprocess.run([X+'objdump','-r','p.elf'],capture_output=True,text=True).stdout,re.M):
    if k=='R_68K_32': r.add(int(a,16))
    elif not k.startswith('R_68K_PC'): raise SystemExit('relocation '+k)
r=sorted(r); o=struct.pack('>I',r[0]); p=r[0]
for x in r[1:]:
    d=x-p; p=x
    while d>254: o+=b'\1'; d-=254
    o+=bytes([d])
os.makedirs('bin',exist_ok=True); open('bin/BADDMA.PRG','wb').write(struct.pack('>HIIIIIIH',0x601a,len(t),0,bss,0,0,0,0)+t+o+b'\0'); print('BADDMA.PRG',len(t),'bytes, bss',bss,',',len(r),'relocations')
for f in ('atari.c','c.o','d.o','t.o','l.ld','p.elf','p.bin'): os.remove(f)

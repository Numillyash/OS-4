yasm -f bin -o ..\..\bootsect.bin ..\..\bootsect.asm
cl.exe /GS- /c kernel.cpp
link.exe /OUT:kernel.bin /BASE:0x10000 /FIXED /FILEALIGN:512 /MERGE:.rdata=.data /IGNORE:4254 /NODEFAULTLIB /ENTRY:kmain /SUBSYSTEM:NATIVE kernel.obj
dumpbin /headers kernel.bin
C:\qemu\qemu-system-i386.exe -fda ..\..\bootsect.bin -fdb .\kernel.bin
nasm bootload.asm
dd if=/dev/zero of=diskc.img bs=512 count=1000
dd if=bootload of=diskc.img bs=512 count=1 conv=notrunc
bcc -ansi -c -o kernel_c.o kernel.c
as86 kernel.asm -o kernel_asm.o
ld86 -d -o kernel kernel_c.o kernel_asm.o
./loadFile kernel
dd if=message.txt of=diskc.img bs=512 count=1 seek=30 conv=notrunc

bcc -ansi -c -o tstpr1.o tstpr1.c
as86 -o userlib.o userlib.asm
ld86 -d -o tstpr1 tstpr1.o userlib.o

bcc -ansi -c -o tstpr2.o tstpr2.c
ld86 -d -o tstpr2 tstpr2.o userlib.o

bcc -ansi -c -o shell.o shell.c
ld86 -d -o shell shell.o userlib.o
cp shell shell2

./loadFile shell
./loadFile tstpr2
./loadFile tstpr1
./loadFile message.txt
./loadFile shell2

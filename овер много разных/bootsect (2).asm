.att_syntax
.org 0x7c00 #
.code16 #16-битный режим

_start:
movw %cs, %ax #запись адреса сегмента
movw %ax, %ds #запись адреса сегмена в качестве значения, указывающего на начало сегмента данных
movw %ax, %ss #сохранение в качестве сегмета стека
movw $_start, %sp #сохранение стека в качестве адреса первой инструкции код, после чего стэк будет расти вверх.



movb $0x01, %ch
output:
movw $0x0003, %ax #очистить экран
int $0x10
movw $0x0e, %ax

cmp $0x01, %ch
je colour_string_red
cmp $0x02, %ch
je colour_string_green
cmp $0x03, %ch
je colour_string_blue
cmp $0x04, %ch
je colour_string_yellow
cmp $0x05, %ch
je colour_string_white
cmp $0x06, %ch
je colour_string_gray

input:
movb $0x00, %ah
int $0x16
cmp $0x48, %ah
je inc
cmp $0x50, %ah
je dec
cmp $0x1c, %ah
je kernel
jmp input

inc:
addb $0x01, %ch
jmp check_reverse
dec:
subb $0x01, %ch
jmp check_reverse

check_reverse:
cmp $7, %ch
je up_reverse
cmp $0, %ch
je down_reverse
jmp output

up_reverse:
movb $1, %ch
jmp output
down_reverse:
movb $6, %ch
jmp output

colour_string_red:
movw $red, %bx
call puts
jmp input
colour_string_green:
movw $green, %bx
call puts
jmp input
colour_string_blue:
movw $blue, %bx
call puts
jmp input
colour_string_yellow:
movw $yellow, %bx
call puts
jmp input
colour_string_white:
movw $white, %bx
call puts
jmp input
colour_string_gray:
movw $gray, %bx
call puts
jmp input

puts:
movb 0(%bx), %al
test %al, %al
jz end_puts
movb $0x0e, %ah
int $0x10
addw $1, %bx
jmp puts
end_puts:
ret

red:
.asciz "Red"
green:
.asciz "Green"
blue:
.asciz "Blue"
yellow:
.asciz "Yellow"
white:
.asciz "White"
gray:
.asciz "Gray"


kernel:
movb %ch, 0x9000

movw $0x1000, %ax #addres of kernel
movw %ax, %es

movw $0x1000, %bx
movb $1, %dl #номер диска
movb $0, %dh #номер головки
movb $0, %ch #номер цилиндра
movb $2, %cl #номер сегмента
movb $11, %al #сколько секторов считать
movb $0x02, %ah
int $0x13

movw $0x3000, %bx
movb $1, %dl #номер диска
movb $0, %dh #номер головки
movb $0, %ch #номер цилиндра
movb $13, %cl #номер сегмента
movb $6, %al #сколько секторов считать
movb $0x02, %ah
int $0x13



cli #запрет прерываний
lgdt gdt_info #загрузить таблицу

inb $0x92, %al #открыть line A20
orb $2, %al
outb %al, $0x92

movl %cr0, %eax #
orb $1, %al #
movl %eax, %cr0 #
ljmp $0x8, $protected_mode #

.code32 #
protected_mode: #
movw $0x10, %ax #
movw %ax, %es #
movw %ax, %ds #
movw %ax, %ss #
call 0x11000 #вызвать ядро #

gdt_info:#
.word gdt_info - gdt #
.word gdt, 0 #

gdt: #
.byte 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
.byte 0xff, 0xff, 0x00, 0x00, 0x00, 0x9A, 0xCF, 0x00
.byte 0xff, 0xff, 0x00, 0x00, 0x00, 0x92, 0xCF, 0x00

.zero (512 -(. - _start) - 2)
.byte 0x55, 0xAA
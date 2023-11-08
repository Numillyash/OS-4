
.code16
.org 0x7c00


start:
	movw %cs, %ax
	movw %ax, %ds
	movw %ax, %ss
	movw $start, %sp 
	
	movw $0x0003, %ax # Clear the screen from trash
    int $0x10   
	movb $0x0e, %ah 		 # Для вывода символов на экран
	movw $selecting_str, %bx # Передаем строку в bx
	call puts  				 # Вызываем функцию puts
	jmp selection

selecting_str:
	.asciz "Press: 1-green, 2-blue, 3-red, 4-yellow, 5-gray, 6-white"

loading_str:
	.asciz "Loading... it will be soon"

wrong_number:
	.asciz "Wrong number. Try again. Press: 1-green, 2-blue, 3-red, 4-yellow, 5-gray, 6-white"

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
selection:
	movb $0x00, %ah 		 # ожидание ввода следующей клавиши
	int $0x16 				 # сервис клавиатуры
	test %al, %al
	jz selection

	cmp $49, %al
	jl error_point
	cmp $54, %al
	jg error_point
	movb %al, (0x467)

    movw $0x0003, %ax # Clear the screen from trash
    int $0x10 
	jmp load_drive

error_point:
	movb $0, %ah  			 # Очистка экрана
	movb $2, %al
	int $0x10
	movw $wrong_number, %bx
	call puts
	jmp selection

load_drive:
movw $0x1000, %ax  # Kernel adress
movw %ax, %es

movw $0x0000, %bx  # Start from this (due to Linux arch)
movb $1, %dl # Disk num
movb $0, %ch # Cilinder num
movb $0, %dh # Head
movb $1, %cl # Segment
movb $37, %al # Amount of sectors
movb $0x02, %ah
int $0x13

protected_start:
	lgdt gdt_info 

	inb $0x92, %al
	orb $2, %al
	outb %al, $0x92

	cli
	movl %cr0, %eax
	orb $1, %al
	movl %eax, %cr0
	ljmp $0x8, $protected_mode


.code32
protected_mode:
    movw $0x10, %ax
    movw %ax, %es
    movw %ax, %ds
    movw %ax, %ss
    call 0x10000

gdt:
    .byte 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    .byte 0xff, 0xff, 0x00, 0x00, 0x00, 0x9A, 0xCF, 0x00
    .byte 0xff, 0xff, 0x00, 0x00, 0x00, 0x92, 0xCF, 0x00

gdt_info:
    .word gdt_info - gdt
    .word gdt, 0

    
.zero (512 - (. - start) - 2)
.byte 0x55, 0xAA 


[BITS 16]
[ORG 0x7c00]
start:  ; Инициализация адресов сегментов. Эти операции требуется не для
        ; любого BIOS, но их рекомендуется проводить.
    mov ax, cs     ; Сохранение адреса сегмента кода в ax
    mov ds, ax     ; Сохранение этого адреса как начало сегмента данных
    mov ss, ax     ; И сегмента стека
    mov sp, start  ; Сохранение адреса стека как адрес первой инструкции
   ; этого кода. Стек будет расти вверх и не перекроет код.

mov ch, 120
call clear_screen

choose_mode:
	jmp load_color

puts:
	mov al, [bx]
	test al, al
	jz end_puts
	mov ah, 0x0e
	int 0x10

add bx, 1
jmp puts

end_puts:
	ret

gets:
	mov ah, 0x00
	int 0x16

check:
	check_1:
		cmp ah, 0x48
		jne check_2
		cmp ch, 1
		je green_color
		cmp ch, 2
		je gray_color
		cmp ch, 3
		je white_color
		cmp ch, 4
		je yelow_color
		cmp ch, 5
		je blue_color
		cmp ch, 6
		je red_color
		ret
	check_2:
		cmp ah, 0x50
		jne check_3
		ret
	check_3:
		cmp ah, 0x1c
		jne check_err
		mov [0x9000], ch
		jmp end_choosing
	check_err:
		jmp gets

load_color:
	gray_color:
		mov ch, 10
		call clear_screen
		mov ch, 1
		mov bx, gray
		call puts
		call gets
	white_color:
		mov ch, 10
		call clear_screen
		mov ch, 2
		mov bx, white
		call puts
		call gets
	yelow_color:
		mov ch, 10
		call clear_screen
		mov ch, 3
		mov bx, yelow
		call puts
		call gets
	blue_color:
		mov ch, 10
		call clear_screen
		mov ch, 4
		mov bx, blue
		call puts
		call gets
	red_color:
		mov ch, 10
		call clear_screen
		mov ch, 5
		mov bx, red
		call puts
		call gets
	green_color:
		mov ch, 10
		call clear_screen
		mov ch, 6
		mov bx, green
		call puts
		call gets
jmp load_color

clear_screen:
	mov ah, 0x02
	mov bh, 0x00
	mov dh, 0x00
	mov dl, 0x00
	int 0x10

	mov dl, 0x00
	mov ah, 0x0e
	mov al, 0x00
	cmp ch, 120
	jne clearing
	mov dh, 0x0a
clearing:
	int 0x10
	add cl, 0x01
	cmp cl, ch
	jne clearing
	cmp dh, 0
	je exit_clearing
	add dh, -1
	mov cl, 0x00
	jmp clearing

exit_clearing:
	mov ah, 0x02
	mov bh, 0x00
	mov dh, 0x00
	mov dl, 0x00
	int 0x10
	ret

end_choosing:
	mov bx, 0x1000
	mov es, bx
	xor bx, bx
	mov dl, 0x01
	mov dh, 0x00
	mov ch, 0x00
	mov cl, 0x01
	mov al, 0x30

	mov ah, 0x02
	int 0x13

    cli
    lgdt [gdt_info]
    ; Включение адресной линии А20
    in al, 0x92
    or al, 2
    out 0x92, al
    ; Установка бита PE регистра CR0 -процессор перейдет в защищенный режим
    mov eax, cr0
    or al, 1
    mov cr0, eax
    jmp 0x8:pMode ;"Дальний" переход для загрузки корректной информации в cs(архитектурные особенности не позволяют этого сделать напрямую).

gdt:
	; Нулевой дескриптор
	db 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
	
	; Сегмент кода: base=0, size=4Gb, P=1, DPL=0, S=1(user),  
	; Type=1(code), Access=00A, G=1, B=32bit
	db 0xff, 0xff, 0x00, 0x00, 0x00, 0x9A, 0xCF, 0x00 

	; Сегмент данных: base=0, size=4Gb, P=1, DPL=0, S=1(user), 
	; Type=0(data), Access=0W0, G=1, B=32bit
	db 0xff, 0xff, 0x00, 0x00, 0x00, 0x92, 0xCF, 0x00

gdt_info: ; Данные о таблице GDT(размер, положение в памяти)
	dw gdt_info - gdt   ; Размер таблицы (2 байта)
	dw gdt, 0           ; 32-битный физический адрес таблиц
	
gray:
	db "gray", 0

white:
	db "white", 0

yelow:
	db "yelow", 0

blue:
	db "blue", 0

red:
	db "red", 0

green:	
	db "green", 0

[BITS 32]

pMode:
   ; Загрузка селекторов сегментов для стека и данных в регистры
	mov ax, 0x10 ; Используется дескриптор с номером 2 в GDT
	mov es, ax
	mov ds, ax
	mov ss, ax
	;Передача управления загруженному ядру
	call 0x10000 ; Адрес равен адресу загрузки в случае если ядро скомпилировано в "плоский" код

times (512 -($ -start) -2) db 0
db 0x55, 0Xaa

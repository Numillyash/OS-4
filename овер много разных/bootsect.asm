[BITS 16]
[ORG 0x7c00]
start:  ; Инициализация адресов сегментов. Эти операции требуется не для
        ; любого BIOS, но их рекомендуется проводить.
    mov ax, cs     ; Сохранение адреса сегмента кода в ax
    mov ds, ax     ; Сохранение этого адреса как начало сегмента данных
    mov ss, ax     ; И сегмента стека
    mov sp, start  ; Сохранение адреса стека как адрес первой инструкции
   ; этого кода. Стек будет расти вверх и не перекроет код.

mov ch, 80
call sCleaner ;Отчистка экрана
jmp optColour ;Выбор цвета

print:            ;Вывод цвета на экран
	mov al, [bx]
	and al, al
	jz end_print
	mov ah, 0x0e
	int 0x10
	inc bx
jmp print

end_print:
	ret
	 
scan:             ;Ожидание arrow/enter
	xor ah, ah
	int 0x16

uparrowB:
	cmp ah, 0x48	;Scan-code up arrow
	jne downarrowB
	cmp cx, 0x01
	je optGreen
	cmp cx, 0x02
	je optGray
	cmp cx, 0x03
	je optWhite
	cmp cx, 0x04
	je optYellow
	cmp cx, 0x05
	je optBlue
	cmp cx, 0x06
	je optRed
	ret
downarrowB:
	cmp ah, 0x50   ;Scan-code down arrow
	jne enterB
	ret
enterB:
	cmp ah, 0x1c  ;Scan-code enter
	jne buttonError
	mov [0xAA], cx
	mov bx, 0x1000
	mov es, bx
	xor bx, bx
	mov dl, 0x01
	xor dh, dh
	xor ch, ch
	mov cl, 0x01
	mov al, 0x30
jmp ending

buttonError: 
	jmp scan

optColour:                    ;Вариации цвета
	optGray:                  ;gray
		mov ch, 80
		call sCleaner
		mov bx, colourGray
		mov cx, 0x01
		call print
		call scan
	optWhite:				  ;white
		mov ch, 80
		call sCleaner
		mov bx, colourWhite
		mov cx, 0x02
		call print
		call scan
	optYellow:				  ;yellow
		mov ch, 80
		call sCleaner
		mov bx, colourYellow
		mov cx, 0x03
		call print
		call scan
	optBlue:				  ;blue
		mov ch, 80
		call sCleaner
		mov bx, colourBlue
		mov cx, 0x04
		call print
		call scan
	optRed:					  ;red
		mov ch, 80
		call sCleaner
		mov bx, colourRed
		mov cx, 0x05
		call print
		call scan
	optGreen:				  ;green
		mov ch, 80
		call sCleaner
		mov bx, colourGreen
		mov cx, 0x06
		call print
		call scan
jmp optColour

sCleaner:
	mov ah, 0x02
	xor bh, bh
	xor dh, dh
	xor dl, dl
	int 0x10

	xor dl, dl
	mov ah, 0x0e
	xor al, al
	mov dh, 0x0a
clProccess:
	int 0x10
	inc cl
	cmp cl, ch
	jne clProccess
	cmp dh, 0
	je cleared
	dec dh
	xor cl, cl
jmp clProccess

cleared:
	mov ah, 0x02
	xor bh, bh
	xor dh, dh
	xor dl, dl
	int 0x10
	ret

ending:          ;Подготовка к переходу в защищенный режим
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

colourGray db "Press enter to choose: gray", 0

colourWhite db "Press enter to choose: white", 0

colourYellow db "Press enter to choose: yellow", 0

colourBlue db "Press enter to choose: blue", 0

colourRed db "Press enter to choose: red", 0

colourGreen db "Press enter to choose: green", 0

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
db 0x55, 0xAA
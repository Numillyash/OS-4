__asm("jmp kmain");

#define VIDEO_BUF_PTR (0xb8000)
#define PARAM_ADDR (0x467) // A byte of the colour

#define IDT_TYPE_INTR (0x0E) 
#define IDT_TYPE_TRAP (0x0F)

// Селектор секции кода, установленный загрузчиком ОС
#define GDT_CS (0X8)
#define PIC1_PORT (0x20)

#define INT_MAX (2147483647)
#define INT_MIN (-2147483648)

// Коды некоторых кнопок в hex
#define SHIFTED (0xAA) // При отпускании 0xaa
#define ENTER (0x1C)
#define SHIFT (0x2A) // При нажатии shift сгенерируется в таком коде
#define BACKSPACE (0x0E)

// Базовый порт управления курсором текстового экрана. Подходит для большинства, но может отличаться в других BIOS и в общем случае адрес должен быть прочитан из BIOS data area. 
#define CURSOR_PORT (0x3D4)
#define VIDEO_WIDTH (80) // Ширина текстового экрана
#define COM_LIMIT (40)

// Цвет ; по дефолту = gray
int COLOR = 0x07;

// Текущая команда
int tmp_command_size = 0;
unsigned char* tmp_command;

// Флаги проверки для шифта и введенной команды
bool shift_enabled = 0;
bool cmnd_enabled = 0;

//char buffer[80] = { 0 };
unsigned int str_number = 0; // Counter of strings in the console
unsigned int char_number = 0;

char keyboard_codes[128] = 
{
	 0, 27, /* - ESC */
	'1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
	'-', '=',
	'\b', /* Basckspace */
	'\t', /* Tabulation */
	'q', 'w', 'e', 'r', 't', 'y',
	'u', 'i', 'o', 'p', '[', ']', 
	'\n', /* Enter */
	 0,	  /* Ctrl Left */
	'a', 's', 'd', 'f',
	'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 
	 0,   /* Left Shift */
	'\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',
	 0, /* Right Shift */
	'*',
	 0, /* Alt */
	' ', /* Space Bar */
	 0, /* Caps Lock */
	 0, /* F1 */
	 0, /* F2 */
	 0, /* F3 */
	 0, /* F4 */
	 0, /* F5 */
	 0, /* F6 */
	 0, /* F7 */
	 0, /* F8 */
 	 0, /* F9 */
 	 0, /* F10 */
	 0, /* NumLock */
	 0, /* ScrollLock */
	 0, /* Home Key */
	 0, /* Up Arrow */
	 0, /* Page Up */
	'-',
	 0, /* Left Arrow */
	 0, /**/
	 0, /* Right Arrow */
	'+',
	 0, /* End Key */
	 0, /* Down Arrow */
	 0, /* Page Down */
	 0, /* Insert Key */
	 0, /* Delete Key */
	 0, 0, 0,
	 0, /* F11 */
	 0, /* F12 */
	 0, /* Остальные не определены */
};

char keyboard_codes_shifted[128] = 
{
	 0, 27, /* - ESC */
	'!', '@', '#', '$', '%', '^', '&', '*', '(', ')',
	'_', '+',
	'\b', /* Basckspace */
	'\t', /* Tabulation */
	'Q', 'W', 'E', 'R', 'T', 'Y',
	'U', 'I', 'O', 'P', '{', '}', 
	 0, /* Enter */
	 0,	  /* Ctrl Left */
	'A', 'S', 'D', 'F',
	'G', 'H', 'J', 'K', 'L', ':', '"', '~', 
	 0,   /* Left Shift */
	'|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?',
	 0, /* Right Shift */
	 0,
	 0, /* Alt */
	' ', /* Space Bar */
	 0, /* Caps Lock */
	 0, /* F1 */
	 0, /* F2 */
	 0, /* F3 */
	 0, /* F4 */
	 0, /* F5 */
	 0, /* F6 */
	 0, /* F7 */
	 0, /* F8 */
 	 0, /* F9 */
 	 0, /* F10 */
	 0, /* NumLock */
	 0, /* ScrollLock */
	 0, /* Home Key */
	 0, /* Up Arrow */
	 0, /* Page Up */
	 0,
	 0, /* Left Arrow */
	 0, /**/
	 0, /* Right Arrow */
	 0,
	 0, /* End Key */
	 0, /* Down Arrow */
	 0, /* Page Down */
	 0, /* Insert Key */
	 0, /* Delete Key */
	 0, 0, 0,
	 0, /* F11 */
	 0, /* F12 */
	 0, /* Остальные не определены */
}; 

/*
TODO: 
	scrollScreen() - 3 
	expr() - 4
	scan_codes() - 1
	hub() - 2

	on_key() - 2 + 
*/

// Считывание клавиш, перемещение каретки, новая строка
void keyb_init();
void keyb_handler();
void keyb_process_keys();
void cursor_moveto(unsigned int strnum, unsigned int pos);
void on_key(unsigned char key);

// Прерывания
typedef void (*intr_handler) ();
void default_intr_handler();
void intr_reg_handler(int num, unsigned short segm_sel, unsigned short flags, intr_handler hndlr);
void intr_init();
void intr_enable();
void int_disable();

// Работа со строками, экраном, выводом
void print_string(int color, const char* ptr, unsigned int strnum);
void color_paint();
void printLimit();
void printChar(int color, unsigned char key, unsigned int str_num, unsigned int char_num);
void clearScreen();
void scrollScreen();
void check_sizes();

// Функционал ОС:
void info();
void expr(unsigned char* arg);
void shutdown();
void hub(int n, unsigned char* str_in);

// Структура описывает данные об обработчике прерывания
struct idt_entry
{
	unsigned short base_lo; // Младшие биты адреса обработчика
	unsigned short segm_sel; // Селектор сегмента кода
	unsigned char always0; // Этот байт всегда 0
	unsigned char flags; // Флаги тип. Флаги: P, DPL, Типы - это константы - IDT_TYPE...
	unsigned short base_hi; // Старшие биты адреса обработчика
} __attribute__((packed)); // Выравнивание запрещено

// Структура, адрес которой передается как аргумент команды lidt
struct idt_ptr
{
	unsigned short limit;
	unsigned int base;
} __attribute__((packed)); // Выравнивание запрещено

struct idt_entry g_idt[256]; // Реальная таблица IDT
struct idt_ptr g_idtp; // Описатель таблицы для команды lidt

// Пустой обработчик прерываний. Другие обработчики могут быть реализованы по этому шаблону
void default_intr_handler()
{
	asm("pusha");
	// ... (реализация обработки)
	asm("popa; leave; iret");
}


void intr_reg_handler(int num, unsigned short segm_sel, unsigned short flags, intr_handler hndlr)
{
	unsigned int hndlr_addr = (unsigned int) hndlr;
	g_idt[num].base_lo = (unsigned short) (hndlr_addr & 0xFFFF);
	g_idt[num].segm_sel = segm_sel;
	g_idt[num].always0 = 0;
	g_idt[num].flags = flags;
	g_idt[num].base_hi = (unsigned short) (hndlr_addr >> 16);
}

// Функция инициализации системы прерываний: заполнение массива с адресами обработчиков
void intr_init()
{
	int i;
	int idt_count = sizeof(g_idt) / sizeof(g_idt[0]);
	for(i = 0; i < idt_count; i++)
		intr_reg_handler(i, GDT_CS, 0x80 | IDT_TYPE_INTR, default_intr_handler); // segm_sel=0x8, P=1, DPL=0, Type=Intr
}

void intr_start()
{
	int idt_count = sizeof(g_idt) / sizeof(g_idt[0]);
	g_idtp.base = (unsigned int) (&g_idt[0]);
	g_idtp.limit = (sizeof (struct idt_entry) * idt_count) - 1;
	asm("lidt %0" : : "m" (g_idtp) );
}

void intr_enable()
{
	asm("sti");
}

void intr_disable()
{
	asm("cli");
}

static inline unsigned char inb (unsigned short port) // Чтение из порта
{
	unsigned char data;
	asm volatile ("inb %w1, %b0" : "=a" (data) : "Nd" (port));
	return data;
}

static inline void outb (unsigned short port, unsigned char data) // Запись
{
	asm volatile ("outb %b0, %w1" : : "a" (data), "Nd" (port));
}

static inline void outw (unsigned short port, unsigned short data)
{
	asm volatile ("outw %w0, %w1" : : "a" (data), "Nd" (port)); // По аналогии с outb 
}

void keyb_init()
{
	// Регистрация обработчика прерывания
	intr_reg_handler(0x09, GDT_CS, 0x80 | IDT_TYPE_INTR, keyb_handler); // segm_sel=0x8, P=1, DPL=0, Type=Intr
	// Разрешение только прерываний клавиатуры от контроллера 8259
	outb(PIC1_PORT + 1, 0xFF ^ 0x02); // 0xFF - все прерывания, 0x02 - бит IRQ1 (клавиатура). 
	// Разрешены будут только прерывания, чьи биты установлены в 0
}

void keyb_handler()
{
	asm("pusha");
	// Обработка поступивших данных
	keyb_process_keys();
	// Отправка контроллеру 8259 нотификации о том, что прерывание обработано 
	outb(PIC1_PORT, 0x20); 
	asm("popa; leave; iret");
}
// BEFORE IS RDY


void keyb_process_keys()
{ 	// Проверка что буфер PS/2 клавиатуры не пуст (младший бит присутствует)
	if (inb(0x64) & 0x01) 
	{
		unsigned char scan_code;
		unsigned char state;
		scan_code = inb(0x60); // Считывание символа с PS/2 клавиатуры
		if (scan_code < 128) // Скан-коды выше 128 - это отпускание клавиши
			on_key(scan_code);
		else if (scan_code == SHIFTED) shift_enabled = 0;
	}
	outb(PIC1_PORT, 0x20);
}

void on_key(unsigned char key)
{
	if (!cmnd_enabled) return;

	if (key == ENTER) 
	{
		if (tmp_command_size == 0) {
			str_number++;
			char_number = 0;
			printLimit();
			cursor_moveto(str_number, char_number);
			return;
		}
		else {
			str_number++;
			char_number = 0;
			cursor_moveto(str_number, char_number);
			printLimit();
			tmp_command[tmp_command_size] = '\0';
			print_string(COLOR, (const char *)tmp_command, str_number);
			hub(tmp_command_size, tmp_command);
			tmp_command[0] = '\0';
			tmp_command_size = 0;
			return;
		}

	}

	if (key == SHIFT)
	{
		shift_enabled = 1;
		return;
	}
	if (key == BACKSPACE)
	{
		if (tmp_command_size == 0) return;
		tmp_command_size--;
		tmp_command[tmp_command_size] = '\0';
		char_number--;
		unsigned char* video_buf = (unsigned char*) VIDEO_BUF_PTR;
		video_buf[str_number*VIDEO_WIDTH*2 + char_number*2] = ' ';
		cursor_moveto(str_number, char_number);
		return;
	}
	else 
	{
		if (tmp_command_size >= COM_LIMIT) return;
		if (shift_enabled)
		{
			tmp_command[tmp_command_size] = keyboard_codes_shifted[key];
			tmp_command_size++;
			printChar(COLOR, keyboard_codes_shifted[key], str_number, char_number);
		}
		else
		{
			tmp_command[tmp_command_size] = keyboard_codes[key];
			tmp_command_size++;
			printChar(COLOR, keyboard_codes[key], str_number, char_number);
		}
	}
}

void printChar(int color, unsigned char key, unsigned int str_num, unsigned int char_num){
	unsigned char* video_buf = (unsigned char*) VIDEO_BUF_PTR;
	video_buf += VIDEO_WIDTH * 2 * str_num * char_num * 2;
	video_buf[0] = key;
	video_buf[1] = color;
	char_number++;
	printLimit();
	cursor_moveto(str_number, char_number);
}

void printLimit()
{
	if (char_number >= VIDEO_WIDTH)
	{
		char_number = 0;
		str_number++;
	}
	if (str_number >= 25)
	{
		scrollScreen();
	}
}

int strlen(const char* str)
{
	const char* ptr;
	for (ptr = str; ptr != 0; ++ptr) { if (*ptr == '\0') return ptr - str; }
	return ptr - str;
}

void strcpy(unsigned char* arg1, unsigned char* arg2)
{
	int i = 0;
	while(*arg1) {
		*(arg2+i) = *(arg1+i);
		++i;
	}
	*(arg2+i) = '\0';
}

int strcmp(unsigned char* arg1, const char* arg2)
{
	const unsigned char *str1 = (const unsigned char *) arg1;
	const unsigned char *str2 = (const unsigned char *) arg2;
	unsigned char ch1, ch2;	

	do
	{
		ch1 = (unsigned char)*str1++;
		ch2 = (unsigned char)*str2++;
		if (ch1 == '\0')
			return ch1 - ch2;
	}
	while (ch1 == ch2);
	return ch1 - ch2;
}

void check_sizes()
{
	if (char_number > 80) {
		char_number = 0;
		++str_number;
	}
	if (str_number >= 25) {
		scrollScreen();
	}
}

// Функция переводит курсор на строку strnum (0 – самая верхняя) в позицию pos на этой строке (0 – самое левое положение).
void cursor_moveto(unsigned int strnum, unsigned int pos)
{
	unsigned short new_pos = (strnum * VIDEO_WIDTH) + pos;
	outb(CURSOR_PORT, 0x0F);
	outb(CURSOR_PORT + 1, (unsigned char)(new_pos & 0xFF));
	outb(CURSOR_PORT, 0x0E);
	outb(CURSOR_PORT + 1, (unsigned char)( (new_pos >> 8) & 0xFF));
}


void print_string(int color, const char* ptr, unsigned int strnum)
{
	if (char_number > 0)
	{
		str_number++;
		strnum++;
		char_number = 0;
	}

	unsigned char* video_buf = (unsigned char*)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * strnum;
	while (*ptr)
	{
		video_buf[0] = (unsigned char)*ptr;
		video_buf[1] = color;
		video_buf += 2;
		ptr++;
	}
	char_number = 0;
	str_number++;
	cursor_moveto(str_number, char_number);
}

void color_paint()
{
		if ((*(char*)PARAM_ADDR) == '1') COLOR = 0x02;
		else if ((*(char*)PARAM_ADDR) == '2') COLOR = 0x01;
		else if ((*(char*)PARAM_ADDR) == '3') COLOR = 0x04;
		else if ((*(char*)PARAM_ADDR) == '4') COLOR = 0x0e;
		else if ((*(char*)PARAM_ADDR) == '5') COLOR = 0x07;
		else COLOR = 0x0f; 
}

void info()
{
	clearScreen();
	const char* infoBanner = "Calc OS: v.1.09. Developer: Khasanov Arthur, 4851004/00101, SpbPU, 2022";
	print_string(COLOR, infoBanner, str_number);
	infoBanner = "Compilers: bootloader: yasm, kernel: gcc";
	print_string(COLOR, infoBanner, str_number);
	if (COLOR == 0x02) infoBanner = "Bootloader parameters: green color.";
	else if (COLOR == 0x01) infoBanner = "Bootloader parameters: blue color.";
	else if (COLOR == 0x04) infoBanner = "Bootloader parameters: red color.";
	else if (COLOR == 0x0e) infoBanner = "Bootloader parameters: yellow color.";
	else if (COLOR == 0x07) infoBanner = "Bootloader parameters: gray color.";
	else if (COLOR == 0x0f) infoBanner = "Bootloader parameters: white color.";
	print_string(COLOR, infoBanner, str_number);
}

void shutdown()
{
	const char* shutdown_banner = "Shutdowning...";
	print_string(COLOR, shutdown_banner, str_number);
	outw(0x604, 0x2000);
}



void clearScreen()
{
	unsigned char* video_buf = (unsigned char*) VIDEO_BUF_PTR;
	int i = 0;
	while ( i < VIDEO_WIDTH * 25 * 2 - 1) {
		video_buf[i] = ' ';
		video_buf[i + 1] = COLOR;
	}
	str_number = 0;
	char_number = 0;
	cursor_moveto(str_number, char_number);
}

void scrollScreen(){
	unsigned short* video_buf = (unsigned short*) VIDEO_BUF_PTR;
	int i;
	for (i = 0; i < VIDEO_WIDTH*24; i++)
	{
		video_buf[i] = video_buf[i + VIDEO_WIDTH];
	}
	unsigned char* video_buf_an = (unsigned char*) VIDEO_BUF_PTR;
	for (i = VIDEO_WIDTH*24*2; i <= VIDEO_WIDTH*25*2-2; i+=2)
	{
		video_buf_an[i] = ' ';
		video_buf_an[i + 1] = COLOR;
	}
	
	str_number = 24;
	char_number = 0;
	cursor_moveto(str_number, char_number);
}


void hub(int n,unsigned char* str_in)
{
	cmnd_enabled = 0;

	unsigned char* cmd = 0;
	unsigned char* args = 0;

	int i = 0;
	int j = n - 1;
	int k;

	while (str_in[j] == ' ') j--;
	str_in[j + 1] = '\0';

	unsigned char str_save[COM_LIMIT];
	strcpy(str_save, str_in);

	strcpy(cmd, str_in);

	while (cmd[i] != ' ')
	{
		if (cmd[i] == '\0') break;
		i++;
	}
	cmd[i] = '\0';

	if (str_save[i] != '\0')
	{
		while (str_save[i] == ' ') i++;
		j = 0;
		while (str_save[i] == '\0')
		{
			args[j] = str_save[i];
			j++;
			i++;
		}
		args[j] = '\0';
	}
	else args[0] = '\0';

	if (strcmp(cmd, "info") == 0 && args[0] == '\0')
	{
		info();
	}
	else if (strcmp(cmd, "shutdown") && args[0] == '\0')
	{
		shutdown();
	}
	else if (strcmp(cmd, "expr") == 0)
	{
		expr(args);
	}
	else
	{
		print_string(COLOR, "Error: command not found", str_number);
	}

	cmnd_enabled = 1;
}

void expr(unsigned char * arg)
{

}

extern "C" int kmain()
{
	color_paint();	
    const char* hello = "Welcome to CalcOS! (gcc edition/AT&T syntax)";
    print_string(COLOR, hello, str_number);

	intr_disable();
	intr_init();
	keyb_init();
	intr_start();
	intr_enable();

	cmnd_enabled = 1;

    while(1)
    {
        asm("hlt");
    }

    return 0;
}
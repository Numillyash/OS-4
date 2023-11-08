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
	expr() - 4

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
void print_hash();

// Функционал ОС:
void info();
void expr(unsigned char* arg);
void shutdown();
void hub(unsigned char* str, int n);


// Вычисления:
void expr (unsigned char* cexpr);
int ctoi (char c);
int strtoi (unsigned char* str, bool* ovf);
char itoc (int i);
unsigned char* itostr (int i);
bool isnum (unsigned char* c);
bool check_brackets (unsigned char* expr);
void remove_brackets (unsigned char* expr);
char separate (unsigned char* in, unsigned char* a, unsigned char* b);
unsigned char* calc (unsigned char* a, unsigned char* b, char sign);
bool isunary (unsigned char* expr, int i);
bool remove_unary(unsigned char* expr, int i);
bool check_expr (unsigned char* expr);
bool ovf_add (int x, int y, int* res);
bool ovf_sub (int x, int y, int* res);
bool ovf_mul (int x, int y, int* res);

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
			print_hash();
			return;
		}
		else {
			str_number++;
			char_number = 0;
			cursor_moveto(str_number, char_number);
			printLimit();
			tmp_command[tmp_command_size] = '\0';

			hub(tmp_command, tmp_command_size);
			//info();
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
	video_buf += VIDEO_WIDTH * 2 * str_num + char_num * 2;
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

void strcpy(unsigned char* to, unsigned char* from)
{
    int i = 0;
    while(from[i] != '\0')
    {
        to[i] = from[i];
        i++;
    }
    to[i] = '\0';
    
}

int strcmp(unsigned char* arg1, const char* arg2)
{
	int j = 0;
	while (arg1[j] != 0){
		if (arg1[j] != arg2[j]){
			return 0;
		}
		j++;
	}
	if (arg2[j] == 0)
		return 1;
	else
		return 0;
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
	video_buf += VIDEO_WIDTH * 2 * strnum;
	while (*ptr)
	{
		video_buf[0] = (unsigned char)*ptr;
		video_buf[1] = color;
		video_buf += 2;
		ptr++;
	}
	char_number = 0;
	str_number++;

	printLimit();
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
	//clearScreen();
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
	const char* shutdown_banner = "Powering off...";
	print_string(COLOR, shutdown_banner, str_number);
	int pause = 0b111111111111111111111;
	while (pause > 0) {
		pause--;
	}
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


void out_symbol(int color, const char* ptr)
{	

	unsigned char* video_buf = (unsigned char*) VIDEO_BUF_PTR;

	video_buf += 80*2 * str_number + char_number*2;
	while (*ptr)
	{
		video_buf[0] = (unsigned char) *ptr; // Символ (код)
		video_buf[1] = color; // Цвет символа и фона
		video_buf += 2;
		ptr++;
		char_number++;
	}
	cursor_moveto(str_number, char_number);
}

void print_hash() {
	out_symbol(COLOR, "# ");
}


void hub(unsigned char* str, int n)
{

	cmnd_enabled = 0;

	unsigned char* comm = 0;
    unsigned char* arg;
    
    int i = 0;
    int j = n - 1;
    int k;

    while (str[j] == ' ') j--;
    str[j+1] = '\0';

    unsigned char str_cpy[COM_LIMIT];
    strcpy(str_cpy, str);
       
    strcpy(comm, str);

    while (comm[i] != ' ')
    {
        if (comm[i] == '\0') break;
        i++;
    }
    comm[i] = '\0';


    if (str_cpy[i] != '\0')
    {
        while (str_cpy[i] == ' ') i++;
        j = 0;
        while (str_cpy[i] != '\0')
        {
            arg[j] = str_cpy[i];
            j++;
            i++;
        }
        arg[j] = '\0';
    }
    else arg[0] = '\0';


	if (arg[0] == '\0' && strcmp(comm, "info") == 1)
	{
		info();
		print_hash();
	}
	else if (arg[0] == '\0' && strcmp(comm, "shutdown") == 1)
	{
		shutdown();
	}
	else if (strcmp(comm, "expr") == 1)
	{
		expr(arg);
		print_hash();
	}
	else
	{
		print_string(COLOR, "Error: command not found", str_number);
		print_hash();
	}

	cmnd_enabled = 1;
}



void expr (unsigned char* cexpr)
{

    unsigned char a[COM_LIMIT];
    unsigned char b[COM_LIMIT];
    int i, j, r;
    char sign;
    unsigned char* res;
    bool ovf = 0;
    char error[2] = {'e', '\0'};

    if (isnum(cexpr)) 
    {
        r = strtoi(cexpr, &ovf);
        if (ovf)
        {
        	print_string(COLOR, "Error: integer overflow", str_number);
            return;
        }
        res = itostr(r);
        goto out;
    }
    if (check_expr(cexpr))
    {
    	print_string(COLOR, "Error: expression is incorrect", str_number);
        return;
    }
    remove_brackets(cexpr);
    sign = separate(cexpr, a, b);
    
    res = calc(a, b, sign);
    if (strcmp(res, error) == 1) return;

out:
    unsigned char res_out[COM_LIMIT];
    strcpy(res_out, (unsigned char*)"Result: ");
    i = 0;
    j = 8;
    while(res[i] != '\0')
    {
        res_out[j] = res[i];
        i++;
        j++;
    }
    res_out[j] = '\0';

    print_string(COLOR, (const char*)res_out, str_number);
}


int ctoi (char c)
{
	int i = c - '0';
	return i;
}


int strtoi (unsigned char* str, bool* ovf)
{
    *ovf = 0;
    unsigned char s[COM_LIMIT];
    strcpy(s, str);
	int i = 0, res = 0, a;
    bool min = 0;
    if (s[0] == '-')
    {
        min = 1;
        i++;
    }
	while (s[i] != '\0')
	{
        a = res;
        *ovf = ovf_mul(a, 10, &res);
        if (*ovf) break;
        a = res;
        *ovf = ovf_add(a, ctoi(s[i]), &res);
        if (*ovf) break;
        i++;
		
        // res = res*10 + ctoi(s[i]);
		// i++;
	}
    
    if (*ovf)
    {
       return 0;
    }
    if (min) res = -res;
	return res;
}


char itoc (int i)
{
	char c = i + '0';
	return c;
}


unsigned char* itostr (int i)
{ 
	unsigned char str[COM_LIMIT];
	unsigned char str2[COM_LIMIT];
	int j = 0, k, l;
    bool min = 0;
    if (i < 0)
    {
        min = 1;
        i = -i;
    }
    if (i == 0)
    {
        str2[0] = '0';
        str2[1] = '\0';
        goto ret;
    }
	while (i != 0)
	{
		str[j] = itoc(i % 10);
		j++;
		i /= 10;
	}
	str[j] = '\0';
	l = j - 1;
	for (k = 0; k < j; k++)
	{
		str2[k] = str[l];
		l--;
	}
	str2[k] = '\0';
    if (min)
    {
        for (j = k; j > 0; j--)
        {
            str2[j] = str2[j - 1];
        }
        str2[0] = '-';
        str2[k + 1] = '\0';
    }
ret:
    unsigned char* str_ptr = &(str2[0]);
	return(str_ptr);
}


bool isnum (unsigned char* c)
{
	int i = 0;
    if (c[0] == '-') i = 1;
	while (c[i] != '\0')
	{
		if (c[i] > '9' || c[i] < '0') return 0;
		i++;
	}
	return 1;
}


bool check_brackets (unsigned char* expr)
{
	int i, k = 0;
	i = 0;
	while (expr[i] != '\0')
	{
		if (expr[i] == '(') k++;
		else if (expr[i] == ')') k--;
		if (k < 0) return 0;
		i++;
	}
	if (k != 0) return 0;
	return 1;
}


void remove_brackets (unsigned char* expr)
{
	if (expr[0] != '(') return;
	int i = 0, k = 0;
	while (expr[i] != '\0')
	{
		if (expr[i] == '(') k++;
		else if (expr[i] == ')') k--;
		if (k == 0 && expr[i + 1] != '\0') return;
		i++;
	}
	if (k != 0) return;
	int j = 0;
	for (j = 0; j < i - 2; j++)
	{
		expr[j] = expr[j + 1];
	}
	expr[j] = '\0';

}


char separate (unsigned char* in, unsigned char* a, unsigned char* b)
{
	remove_brackets(in);
	int i = 0, cur_i = -1, k;
	char cur_sign = ' ';
	while (in[i] != '\0')
	{
		if (in[i] == '(')
		{
			k = 1;
			i++;
			while (k != 0)
			{
				if (in[i] == '(') k++;
				else if (in[i] == ')') k--;
				i++;
			}
			i--;
		}
		else if ((in[i] == '*' || in[i] == '/') && (cur_sign != '+') && (cur_sign != '-'))
		{
			cur_sign = in[i];
			cur_i = i;
		}
		else if (in[i] == '+' || in[i] == '-')
		{
			cur_sign = in[i];
			cur_i = i;
		}
		i++;
	}

	if (cur_i == -1) return cur_sign;
	int j;

	for (j = 0; j < cur_i; j++)
	{
		a[j] = in[j];
	}
	a[j] = '\0';
    
    i = cur_i + 1;
	j = 0;
	while (in[i] != '\0')
	{
		b[j] = in[i];
		j++;
		i++;
	}
	b[j] = '\0';

	return cur_sign;

}


bool isunary (unsigned char* expr, int i)
{
    if (expr[i] != '-' && expr[i] != '+') return 0;
    char b = '\0', a = '\0';
    if (i != 0) b = expr[i-1];
    int j = i;
    while (expr[j] == expr[i])
    {
        j++;
    }
    if (expr[i] == '+' && j > i + 1) return 0;
    a = expr[j];
    if (b == '\0' || b == '(' || b == '+' || b == '-' || b == '*' || b == '/') {}
    else return 0;
    if ((a >= '0' && a <= '9') || a == '(') {}
    else return 0;
    return 1;
}


bool remove_unary(unsigned char* expr, int i)
{
    int k, m = 0, n;
    int j = i;
    if (expr[i] == '+')
    {
        while (expr[j] != '\0')
        {
            expr[j] = expr[j + 1];
            j++;
        }
    }
    else
    {
        while (expr[j] == expr[i])
        {
            j++;
        }
        k = i;
        if ((j - i) % 2 != 0) 
        {
            k++;
            m = 1;
        }
        while(expr[j] != '\0')
        {
            expr[k] = expr[j];
            k++;
            j++;
        }
        expr[k] = '\0';

        if (m)
        {
            n = i + 1;
            if (expr[i + 1] >= '0' && expr[i + 1] <= '9')
            {
                while (expr[n] >= '0' && expr[n] <= '9') n++;
                n--;
            }
            else
            {
                n++;
                int k_br = 1;
                while (k_br != 0)
                {
                    if (expr[n] == '(') k_br++;
                    else if (expr[n] == ')') k_br--;
                    n++;
                }
                n--;
            }

            for (j = k; j > n; j--)
            {
                expr[j+2] = expr[j];
            }
            expr[n + 2] = ')';
            for (j = n + 1; j >= i + 1; j--)
            {
                expr[j] = expr[j - 1];
            }
            expr[i] = '(';

        }

    }

    return m;
}


bool check_expr (unsigned char* expr)
{
    //0 - ok, 1 - err
    int i = 1;
    if (!check_brackets(expr)) return 1;
    if (expr[0] == '+' || expr[0] == '-')
    {
        if (isunary(expr, 0))
        {
            if(remove_unary(expr, 0)) i = 2;
        }
    }
    else if ((expr[0] >= '0' && expr[0] <= '9') || expr[0] == '(') {}
    else return 1;

    while (expr[i] != '\0')
    {
        if (expr[i] >= '0' && expr[i] <= '9')
        {
            if (!(expr[i - 1] == '-' || expr[i - 1] == '+' || expr[i - 1] == '*' || expr[i - 1] == '/' || expr[i - 1] == '(' || (expr[i - 1] >= '0' && expr[i - 1] <= '9'))) return 1;
        }
        else if (expr[i] == '-' || expr[i] == '+')
        {
            if (!isunary(expr, i))
            {
                if (!(expr[i - 1] == ')' || (expr[i - 1] >= '0' && expr[i - 1] <= '9'))) return 1;
            }
            else
            {
                if(remove_unary(expr, i)) i++;
            }
        }
        else if (expr[i] == '*' || expr[i] == '/' || expr[i] == ')')
        {
            if (!(expr[i - 1] == ')' || (expr[i - 1] >= '0' && expr[i - 1] <= '9'))) return 1;
        }
        else if (expr[i] == '(')
        {
            if (!(expr[i - 1] == '+' || expr[i - 1] == '-' || expr[i - 1] == '*' || expr[i - 1] == '/' || expr[i - 1] == '(')) return 1;
        }
        else return 1;
        i++;
    }
    if (!(expr[i - 1] == ')' || (expr[i - 1] >= '0' && expr[i - 1] <= '9'))) return 1;
    return 0;
}


bool ovf_add (int x, int y, int* res)
{
    if (x > 0 && y > INT_MAX - x) return 1;
    if (x < 0 && y < INT_MIN - x) return 1;
    *res = x + y;
    return 0;
}


bool ovf_sub (int x, int y, int* res)
{
    if (x < 0 && y > INT_MAX + x) return 1;
    if (x > 0 && y < INT_MIN + x) return 1;
    *res = x - y;
    return 0;
}

bool ovf_mul (int x, int y, int* res)
{
/*	if (y > 0 && x > INT_MAX / y) return 1;
    if (y > 0 && x < INT_MIN / y) return 1;
    if (y < 0 && x > INT_MIN / y) return 1;
    if (y < 0 && x < INT_MAX / y) return 1;
*/
	int check_max = 2147483647 / y;
	int check_min = -2147483647 / y;
    if (y > 0 && x > check_max) return 1;
    if (y > 0 && x < check_min) return 1;
    if (y < 0 && x > check_min) return 1;
    if (y < 0 && x < check_max) return 1;

    *res = x * y;
    return 0;
}


unsigned char* calc (unsigned char* a, unsigned char* b, char sign)
{
	unsigned char a1[COM_LIMIT];
	unsigned char a2[COM_LIMIT];
	unsigned char b1[COM_LIMIT];
	unsigned char b2[COM_LIMIT];
	char signa, signb;
	int res = 0;
    int cur_a = 0, cur_b = 0;
    const char error[2] = {'e', '\0'};
    unsigned char* er = (unsigned char*)error;
	bool ovf = 0;

	remove_brackets(a);
    if (!isnum(a))
	{
		signa = separate(a, a1, a2);
		if (signa != ' ')
		{
			a = calc(a1, a2, signa);
            if (strcmp(a, error) == 1) return(er);
		}
	}
    cur_a = strtoi(a, &ovf);
    if (ovf) goto ovf;


	remove_brackets(b);
    if (!isnum(b))
	{
		signb = separate(b, b1, b2);
		if (signb != ' ')
		{
			b = calc(b1, b2, signb);
            if (strcmp(b, error) == 1) return(er);
		}
	}
    cur_b = strtoi(b, &ovf);
    if (ovf) goto ovf;

    if (sign == '+')
	{
		//res = cur_a + cur_b;
        ovf = ovf_add(cur_a, cur_b, &res);
	}
	else if (sign == '-')
	{
		//res = cur_a - cur_b;
        ovf = ovf_sub(cur_a, cur_b, &res);
	}
	else if (sign == '/')
	{
		if (cur_b == 0)
        {
        	print_string(COLOR, "Error: division by 0", str_number);
            return(er);
        }
        res = cur_a / cur_b;
	}
	else if (sign == '*')
	{
		//res = cur_a * cur_b;
        ovf = ovf_mul(cur_a, cur_b, &res);
	}
ovf:
    if (ovf)
    {
    	print_string(COLOR, "Error: integer overflow", str_number);
        return(er);
    }
    	//print_string(COLOR, (const char*)itostr(res), str_number);
    	return(itostr(res));

}

extern "C" int kmain()
{ 
    const char* hello = "Welcome to CalcOS! (gcc edition/AT&T syntax)";

	intr_disable();
	intr_init();
	keyb_init();
	intr_start();
	intr_enable();

	color_paint();	
	print_string(COLOR, hello, str_number);
	print_hash();

	cmnd_enabled = 1;

    while(1)
    {
        asm("hlt");
    }

    return 0;
}
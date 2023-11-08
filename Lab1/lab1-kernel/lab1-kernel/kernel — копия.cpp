extern "C" int kmain();
__declspec(naked) void startup()
{
	__asm {
		call kmain;
	}
}

#define VIDEO_BUF_PTR (0xb8000)
#define IDT_TYPE_INTR (0x0E)
#define IDT_TYPE_TRAP (0x0F)
#define GDT_CS (0x8)
#define PIC1_PORT (0x20)
#define CURSOR_PORT (0x3D4)
#define VIDEO_WIDTH (80)
#define NULL 0x00

typedef void (*intr_handler)();
void on_key(unsigned int);
void clear_screen();
void command_handler();
void read_data(char *);
void shutdown();
void print_symbol(char, int, int);
void print_string(int, const char *, unsigned int);
void init_dict();
int translate();
void move(int);
int strcmp_mass(int j);
void write_translate(int);
void stat();
void default_intr_handler();
void intr_reg_handler(int, unsigned short, unsigned short, intr_handler);
void intr_init();
void intr_start();
void intr_enable();
void intr_disable();
static inline unsigned char inb(unsigned short);
static inline void outb(unsigned short, unsigned char);
int strcmp_one(const char *);
int strcmp(const char *, const char *);
void keyb_process_keys();
void keyb_handler();
void keyb_init();
void cursor_moveto(unsigned int, unsigned int);
static inline void outw(unsigned int, unsigned int);
char get_char(unsigned char);
int _rand();
int find_pos(char l);
int anyword();
char hours, mins, secs;
char letters[27];
int max_loaded_words;
int line = 0;
int column = 0;
int MAX_WORDS = 50;
char codes[] = {
	0, // error code
	0, // esc
	'1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=',
	0, // backspace
	0, // tab
	'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']',
	' ', // enter
	0,	 // ctrl
	'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', '<', '>', '+',
	0, // l shift
	'\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',
	0,	 // r shift
	'*', // numpad *
	0,	 // alt
	' ', // space
};
char *words_en[50];
char *words_sp[50];
char *loaded_words_en[50];
char *loaded_words_sp[50];

void print_string(int color, const char *ptr, unsigned int strnum)
{
	unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * strnum;
	while (*ptr)
	{
		video_buf[0] = (unsigned char)*ptr;
		video_buf[1] = color;
		video_buf += 2;
		ptr++;
		column++;
	}
}

// Структура описывает данные об обработчике прерывания
#pragma pack(push, 1) // Выравнивание членов структуры запрещено
struct idt_entry
{
	unsigned short base_lo;	 // Младшие биты адреса обработчика
	unsigned short segm_sel; // Селектор сегмента кода
	unsigned char always0;	 // Этот байт всегда 0
	unsigned char flags;	 // Флаги тип. Флаги: P, DPL, Типы - это константы - IDT_TYPE...
	unsigned short base_hi;	 // Старшие биты адреса обработчика
};
// Структура, адрес которой передается как аргумент команды lidt
struct idt_ptr
{
	unsigned short limit;
	unsigned int base;
};
#pragma pack(pop)

struct idt_entry g_idt[256];

struct idt_ptr g_idtp; // ������ ���������� ����������.

__declspec(naked) void default_intr_handler()
{
	__asm {
		pusha
	}
	// ... (реализация обработки)
	__asm
	{
		popa;
		iretd
	}
}

void intr_start()
{
	int idt_count = sizeof(g_idt) / sizeof(g_idt[0]);
	g_idtp.base = (unsigned int)(&g_idt[0]);
	g_idtp.limit = (sizeof(struct idt_entry) * idt_count) - 1;
	__asm {
		lidt g_idtp
	}
	//__lidt(&g_idtp);
}

void intr_enable()
{
	__asm sti;
}
void intr_disable()
{
	__asm cli;
}

void intr_reg_handler(int num, unsigned short segm_sel, unsigned short flags, intr_handler hndlr)
{
	unsigned int hndlr_addr = (unsigned int)hndlr;
	g_idt[num].base_lo = (unsigned short)(hndlr_addr & 0xFFFF);
	g_idt[num].segm_sel = segm_sel;
	g_idt[num].always0 = 0;
	g_idt[num].flags = flags;
	g_idt[num].base_hi = (unsigned short)(hndlr_addr >> 16);
}

void intr_init()
{
	int i;
	int idt_count = sizeof(g_idt) / sizeof(g_idt[0]);
	for (i = 0; i < idt_count; i++)
		intr_reg_handler(i, GDT_CS, 0x80 | IDT_TYPE_INTR,
						 default_intr_handler);
}

__inline unsigned char inb(unsigned short port)
{
	unsigned char data;
	__asm {
		push dx
		mov dx, port
		in al, dx
		mov data, al
		pop dx
	}
	return data;
}

__inline void outb(unsigned short port, unsigned char data)
{
	__asm {
		push dx
		mov dx, port
		mov al, data
		out dx, al
		pop dx
	}
}

int strcmp_one(const char *str)
{
	int i;
	unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * line + 4;
	for (i = 0; str[i] != '\0'; i++)
	{
		if (str[i] > *(video_buf + i * 2))
			return 1;
		else if (str[i] < *(video_buf + i * 2))
			return -1;
	}
	return 0;
}

int strcmp(const char *str1, const char *str2)
{
	int i;
	for (i = 0; str1[i] != '\0' && str2[i] != '\0'; i++)
	{
		if (str1[i] > str2[i])
			return 1;
		else if (str1[i] < str2[i])
			return -1;
	}
	return 0;
}

int strcmp_mass(int j)
{
	int i;
	unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * line + 24;
	for (i = 0; loaded_words_en[j][i] != '\0'; i++)
	{
		if (loaded_words_en[j][i] > *(video_buf + i * 2))
		{
			return 1;
		}
		else if (loaded_words_en[j][i] < *(video_buf + i * 2))
		{
			return -1;
		}
	}
	return 0;
}

void on_key(unsigned int scan_code)
{
	if (scan_code == 28)
	{
		command_handler();
		print_string(0x07, "> ", ++line);
		cursor_moveto(line, 2);
		print_string(0x07, "", line);
		return;
	}
	if (scan_code == 14)
	{
		if (column <= 2)
		{
			return;
		}
		unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
		video_buf += 80 * 2 * line + (column - 1) * 2;
		video_buf[0] = '\0';
		cursor_moveto(line, column - 1);
		return;
	}
	if (scan_code > 57)
	{
		return;
	}
	print_symbol(get_char(scan_code), line, column);
}

void keyb_process_keys()
{
	// Проверка что буфер PS/2 клавиатуры не пуст (младший бит присутствует)
	if (inb(0x64) & 0x01)
	{
		unsigned char scan_code;
		unsigned char state;
		scan_code = inb(0x60); // Считывание символа с PS/2 клавиатуры
		if (scan_code < 128)   // Скан-коды выше 128 - это отпускание клавиши
			on_key(scan_code);
	}
}

__declspec(naked) void keyb_handler()
{
	__asm pusha;
	// Обработка поступивших данных
	keyb_process_keys();
	// Отправка контроллеру 8259 нотификации о том, что прерывание обработано. Если не отправлять нотификацию, то контроллер не будет посылать новых сигналов о прерываниях до тех пор, пока ему не сообщать что прерывание обработано.
	outb(PIC1_PORT, 0x20);
	__asm {
		popa
		iretd
	}
}

#define PIC1_PORT (0x20)
void keyb_init()
{
	// Регистрация обработчика прерывания
	intr_reg_handler(0x09, GDT_CS, 0x80 | IDT_TYPE_INTR, keyb_handler); // segm_sel=0x8, P=1, DPL=0, Type=Intr
	// Разрешение только прерываний клавиатуры от контроллера 8259
	outb(PIC1_PORT + 1, 0xFF ^ 0x02); // 0xFF - все прерывания, 0x02 - бит IRQ1 (клавиатура).
									  // Разрешены будут только прерывания, чьи биты установлены в 0
}

void cursor_moveto(unsigned int strnum, unsigned int pos)
{
	if (strnum >= 24)
	{
		clear_screen();
		strnum = 0;
	}
	if (pos > 42)
	{
		unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
		video_buf += 80 * 2 * line + (column) * 2;
		video_buf[0] = '\0';
		pos--;
	}
	unsigned short new_pos = (strnum * VIDEO_WIDTH) + pos;
	outb(CURSOR_PORT, 0x0F);
	outb(CURSOR_PORT + 1, (unsigned char)(new_pos & 0xFF));
	outb(CURSOR_PORT, 0x0E);
	outb(CURSOR_PORT + 1, (unsigned char)((new_pos >> 8) & 0xFF));
	line = strnum;
	column = pos;
}

void read_data(char *pointer)
{
	unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
	char *buf;
	int i;
	buf = pointer;
	for (i = 0; i < 26; i++)
	{
		pointer[i] = (char)video_buf[0];
		video_buf += 2;
	}
	pointer[i] = '\0';
	pointer = buf;
}

// static inline void outw(unsigned int port, unsigned int data) {
//	__asm volatile ("outw %0, %w1" : : "a" (data), "d" (port));
// }
static inline void outw(unsigned int port, unsigned int data)
{
	__asm {
		push edx
		mov dx, word ptr[port]
		mov ax, word ptr[data]
		out dx, ax
		pop edx
	}
}

void clear_screen()
{
	unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
	for (int i = 0; i < 2000; i++)
	{
		video_buf[0] = (unsigned char)'\0';
		video_buf += 2;
	}
}

char get_char(unsigned char a)
{
	char result;
	result = codes[a];
	return result;
}

void print_symbol(char c, int str, int col)
{
	unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * str + 2 * col;
	video_buf[0] = (unsigned char)c;
	cursor_moveto(line, column + 1);
}

void move(int i)
{
	char *buf;
	buf = loaded_words_en[i - 1];
	loaded_words_en[i - 1] = loaded_words_en[i];
	loaded_words_en[i] = buf;
	buf = loaded_words_sp[i - 1];
	loaded_words_sp[i - 1] = loaded_words_sp[i];
	loaded_words_sp[i] = buf;
	return;
}

void write_translate(int i)
{
	int j = 0;
	unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * ++line;

	while (loaded_words_sp[i][j] != '\0')
	{
		video_buf[0] = (unsigned char)loaded_words_sp[i][j];
		video_buf += 2;
		column++;
		j++;
	}
}

int translate()
{
	int left = 0;
	int right = max_loaded_words - 1;
	int pointer;
	int search = 0;
	int check;

	for (int i = 0; i < max_loaded_words; i++)
	{
		if (!strcmp_mass(i))
		{
			search = 1;
			pointer = i;
			break;
		}
	}

	if (search)
	{
		write_translate(pointer);
	}
	else
	{
		print_string(0x07, "This word is unknown", ++line);
	}
	return 1;
}

void stat()
{
	char letter;
	char test[] = "Letter ' ':     words loaded";
	int count = 0, i;
	unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * line + 22;
	letter = (char)video_buf[0];
	for (i = 0; i < max_loaded_words; i++)
	{
		if (loaded_words_en[i][0] == letter)
		{
			count++;
		}
	}
	i = 14;
	if (count == 0)
	{
		test[i] = '0';
	}
	while (count > 0)
	{
		test[i] = (count % 10) + '0';
		// test[i] += '0';
		i--;
		count /= 10;
	}
	print_string(0x07, (const char *)test, ++line);
	print_symbol(letter, line, 8);
}

void command_handler()
{
	int check = 0;
	if (!strcmp_one("info"))
	{
		print_string(0x07, "DictOS is made by Ponomareva Anastasia, 4851004/00001, 2022", ++line);
		print_string(0x07, "GNU Assembly, YASM, gcc", ++line);
		print_string(0x07, "Available letters:", ++line);
		print_string(0x07, letters, ++line);
		return;
	}
	else if (!strcmp_one("dictinfo"))
	{
		char text1[] = "Words:         ", text2[] = "Loaded words:         ";
		int buf, i;
		print_string(0x07, "Dictionary: english -> spain", ++line);

		buf = MAX_WORDS * 2;
		i = 10;
		if (buf == 0)
		{
			text1[i] = '0';
		}
		while (buf > 0)
		{
			text1[i] = buf % 10;
			text1[i] += '0';
			i--;
			buf /= 10;
		}
		print_string(0x07, (const char *)text1, ++line);

		buf = max_loaded_words * 2;
		i = 15;
		if (buf == 0)
		{
			text2[i] = '0';
		}
		while (buf > 0)
		{
			text2[i] = buf % 10;
			text2[i] += '0';
			i--;
			buf /= 10;
		}
		print_string(0x07, (const char *)text2, ++line);

		return;
	}
	else if (!strcmp_one("translate"))
	{
		translate();
		return;
	}
	else if (!strcmp_one("wordstat"))
	{
		stat();
		return;
	}
	else if (!strcmp_one("shutdown"))
	{
		outw(0xB004, 0x2000);
		outw(0x604, 0x2000);
	}
	else if (!strcmp_one("anyword"))
	{
		anyword();
		return;
	}

	print_string(0x04, "Unknown command", ++line);
}
static int bcd_decimal(char bcd)
{
	return bcd - 6 * (bcd >> 4);
}
void time_manage()
{
	__asm {
		mov al, hours
		mov ch, al
		mov al, mins
		mov cl, al
		mov al, secs
		mov dh, al
	}
	hours = bcd_decimal(hours) + 3;
	mins = bcd_decimal(mins);
	secs = bcd_decimal(secs);
}
int start, end;

int anyword()
{
	int left = 0;
	int right = max_loaded_words - 1;
	int pointer = NULL;
	int search = 0;
	int check;

	for (int i = 0; i < max_loaded_words; i++)
	{
		if (!strcmp_mass(i))
		{
			search = 1;
			pointer = i;
			break;
		}
	}
	int ran;
	// find_pos(l); // start & end
	if (pointer != NULL)
	{
		int c = find_pos(pointer);
		if (c == -1)
		{
			print_string(0x04, "No word starting with it!", ++line);
			return -1;
		}
		ran = _rand();
	}
	else
	{
		start = 1;
		end = MAX_WORDS + 1;
		ran = _rand();
	}
	print_string(0x07, words_en[ran], ++line);
	print_string(0x07, words_sp[ran], ++line);
}

int find_pos(char l)
{
	for (int i = 0; i < MAX_WORDS; i++)
	{
		if (words_en[i][0] == l)
		{
			start = i;
		}
		else
		{
			return -1;
		}
	}
	for (int i = 0; i < MAX_WORDS; i++)
	{
		if (words_en[i][0] != start)
		{
			end = i;
		}
	}
}
int _rand()
{

	int randSeed = int(hours) * int(mins) * int(secs);
	int linear = (295477 * randSeed) % (end - start);
	linear += 1;
	int finalRand = start - 1 + linear;
	hours *= 8719;
	mins *= 1209;
	secs *= 8399;
	return finalRand;
}
void init_dict()
{
	words_en[0] = (char *)"hello";
	words_sp[0] = (char *)"hola";
	words_en[1] = (char *)"noodles";
	words_sp[1] = (char *)"fideos";
	words_en[2] = (char *)"good";
	words_sp[2] = (char *)"bien";
	words_en[3] = (char *)"bad";
	words_sp[3] = (char *)"malo";
	words_en[4] = (char *)"city";
	words_sp[4] = (char *)"ciudad";
	words_en[5] = (char *)"village";
	words_sp[5] = (char *)"pueblo";
	words_en[6] = (char *)"dreamer";
	words_sp[6] = (char *)"sonador";
	words_en[7] = (char *)"car";
	words_sp[7] = (char *)"coche";
	words_en[8] = (char *)"music";
	words_sp[8] = (char *)"sica";
	words_en[9] = (char *)"guitar";
	words_sp[9] = (char *)"guitarra";
	words_en[10] = (char *)"road";
	words_sp[10] = (char *)"careterra";
	words_en[11] = (char *)"rum";
	words_sp[11] = (char *)"ron";
	words_en[12] = (char *)"world";
	words_sp[12] = (char *)"mundo";
	words_en[13] = (char *)"universe";
	words_sp[13] = (char *)"universo";
	words_en[14] = (char *)"theory";
	words_sp[14] = (char *)"teoria";
	words_en[15] = (char *)"science";
	words_sp[15] = (char *)"ciencia";
	words_en[16] = (char *)"computer";
	words_sp[16] = (char *)"ordenador";
	words_en[17] = (char *)"security";
	words_sp[17] = (char *)"seguridad";
	words_en[18] = (char *)"army";
	words_sp[18] = (char *)"militar";
	words_en[19] = (char *)"police";
	words_sp[19] = (char *)"policial";
	words_en[20] = (char *)"game";
	words_sp[20] = (char *)"juego";
	words_en[21] = (char *)"videogame";
	words_sp[21] = (char *)"videojuegos";
	words_en[22] = (char *)"football";
	words_sp[22] = (char *)"futbol";
	words_en[23] = (char *)"code";
	words_sp[23] = (char *)"codificar";
	words_en[24] = (char *)"vein";
	words_sp[24] = (char *)"vena";
	words_en[25] = (char *)"rainbow";
	words_sp[25] = (char *)"arco";
	words_en[26] = (char *)"six";
	words_sp[26] = (char *)"seis";
	words_en[27] = (char *)"siege";
	words_sp[27] = (char *)"asedio";
	words_en[28] = (char *)"echo";
	words_sp[28] = (char *)"eco";
	words_en[29] = (char *)"demon";
	words_sp[29] = (char *)"demonio";
	words_en[30] = (char *)"dawn";
	words_sp[30] = (char *)"amanecer";
	words_en[31] = (char *)"human";
	words_sp[31] = (char *)"humano";
	words_en[32] = (char *)"battleship";
	words_sp[32] = (char *)"acorazado";
	words_en[33] = (char *)"helicopter";
	words_sp[33] = (char *)"helicopter";
	words_en[34] = (char *)"goodbye";
	words_sp[34] = (char *)"despedir";
	words_en[35] = (char *)"farewell";
	words_sp[35] = (char *)"adios";
	words_en[36] = (char *)"summer";
	words_sp[36] = (char *)"verano";
	words_en[37] = (char *)"sun";
	words_sp[37] = (char *)"sol";
	words_en[38] = (char *)"end";
	words_sp[38] = (char *)"final";
	words_en[39] = (char *)"infinity";
	words_sp[39] = (char *)"infinito";
	words_en[40] = (char *)"departure";
	words_sp[40] = (char *)"salida";
	words_en[41] = (char *)"soldier";
	words_sp[41] = (char *)"soldado";
	words_en[42] = (char *)"ricochet";
	words_sp[42] = (char *)"rebote";
	words_en[43] = (char *)"never";
	words_sp[43] = (char *)"nunca";
	words_en[44] = (char *)"dream";
	words_sp[44] = (char *)"sueno";
	words_en[45] = (char *)"skys";
	words_sp[45] = (char *)"cielo";
	words_en[46] = (char *)"star";
	words_sp[46] = (char *)"estrella";
	words_en[47] = (char *)"leader";
	words_sp[47] = (char *)"lider";
	words_en[48] = (char *)"darkness";
	words_sp[48] = (char *)"oscuridad";
	words_en[49] = (char *)"fight";
	words_sp[49] = (char *)"luchar";

	int i = 0, j = 0, k = 0;

	for (i = 0; i < 26; i++)
	{
		if (letters[i] != ' ')
		{
			for (j = 0; j < MAX_WORDS; j++)
			{
				if (words_en[j][0] == letters[i])
				{
					loaded_words_en[k] = words_en[j];
					loaded_words_sp[k] = words_sp[j];
					k++;
				}
			}
		}
	}
	max_loaded_words = k;
	int check = 1;

	while (check)
	{
		check = 0;
		for (i = 1; i < max_loaded_words; i++)
		{
			if (loaded_words_en[i - 1][0] == loaded_words_en[i][0])
			{
				j = 1;
				while (loaded_words_en[i - 1][j] == loaded_words_en[i][j])
				{
					j++;
				}
				if (loaded_words_en[i - 1][j] < loaded_words_en[i][j])
				{
					check = 1;
					move(i);
				}
			}
			else if (loaded_words_en[i - 1][0] < loaded_words_en[i][0])
			{
				check = 1;
				move(i);
			}
		}
	}
}
/*
	const char info[][50] = {
	   // "-------------------------------------------",
		"#####~~######~~####~~######~~####~~~####~", //1
		"##~~##~~~##~~~##~~##~~~##~~~##~~##~##~~~~", //2
		"##~~##~~~##~~~##~~~~~~~##~~~##~~##~~####~", //3
		"##~~##~~~##~~~##~~##~~~##~~~##~~##~~~~~##", //4
		"#####~~######~~####~~~~##~~~~####~~~####~", //5
		"-----------------TYPE-help-----------------"  //6
	};

*/
const char *g_test = "This is test string.";

extern "C" int kmain()
{
	read_data(letters);
	init_dict();
	clear_screen();
	cursor_moveto(1, 0);
	const char *welcome_string = "Hello! DictOS is here :)";
	print_string(0x04, welcome_string, 0);
	print_string(0x04, letters, 1);
	print_string(0x04, g_test, 2);
	cursor_moveto(1, 0);
	print_string(0x07, "> ", line);
	cursor_moveto(1, 2);
	intr_disable();
	intr_init();
	keyb_init();
	intr_start();
	intr_enable();
	while (1)
	{
		__asm {
			hlt
		}
	}
	return 0;
}

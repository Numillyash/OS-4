extern "C" int kmain();
__declspec(naked) void startup()
{
	__asm {
        call kmain;
	}
}

#define VIDEO_BUF_PTR (0xb8000)
#define CURSOR_PORT (0x3D4)
#define VIDEO_WIDTH (80) // Ширина текстового экрана
#define IDT_TYPE_INTR (0x0E)
#define IDT_TYPE_TRAP (0x0F) // Селектор секции кода, установленный загрузчиком ОС
#define GDT_CS (0x8)
#define PIC1_PORT (0x20)

void keyb_init();
void intr_init();
void intr_start();
void intr_enable();
void intr_disable();
void init_dict();

void out_str(int color, const char *ptr, unsigned int strnum);
void out_symbol(char c, int str, int col);
void print_word(int i, unsigned int strnum);
void print_translate(int num);

void on_key(unsigned int scan_code);
void keyb_process_keys();

void handler_command();
int is_command(const char *vbaf, const char *comp);

void clear_sreen(int flag);
void change_xy(int Xline, int Ycolumn);

char *get_loaded_word(char *str);
int binary_search(int left, int right, char *target);

void read_data(char *pointer, int flag);
void itoa(int n, char *s);
void reverse(char s[]);
int strlen(char *str);
int is_letters_null();
int is_letter_push(char c);
int mystrcmp(const char *str1, const char *str2);
void lower(char *str);

// param
bool rshift = false;
bool lshift = false;
int line = 0;	// строка
int column = 0; // столбец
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
char shift_codes[58];
char letters[27];
char *words[500] = {'\0'};
int ticks = 0;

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
#pragma pack(push, 1) // Выравнивание членов структуры запрещено
struct idt_entry
{							 // Структура описывает данные об обработчике прерывания
	unsigned short base_lo;	 // Младшие биты адреса обработчика
	unsigned short segm_sel; // Селектор сегмента кода
	unsigned char always0;	 // Этот байт всегда 0
	unsigned char flags;	 // Флаги тип. Флаги: P, DPL, Типы - это константы - IDT_TYPE...
	unsigned short base_hi;	 // Старшие биты адреса обработчика
};
struct idt_ptr
{ // Структура, адрес которой передается как аргумент команды lidt
	unsigned short limit;
	unsigned int base;
};
#pragma pack(pop)
struct idt_entry g_idt[256]; // Реальная таблица IDT
struct idt_ptr g_idtp;		 // Описатель таблицы для команды lidt
// Пустой обработчик прерываний. Другие обработчики могут быть реализованы по этому шаблону
__declspec(naked) void default_intr_handler()
{
	__asm {
        pusha
	}

	__asm
	{
		popa
			iretd
	}
}
typedef void (*intr_handler)();
void intr_reg_handler(int num, unsigned short segm_sel, unsigned short flags, intr_handler hndlr)
{
	unsigned int hndlr_addr = (unsigned int)hndlr; // Младшие биты адреса обработчика
	g_idt[num].base_lo = (unsigned short)(hndlr_addr & 0xFFFF);
	g_idt[num].segm_sel = segm_sel;							 // Селектор сегмента кода
	g_idt[num].always0 = 0;									 // Этот байт всегда 0
	g_idt[num].flags = flags;								 // Флаги тип. Флаги: P, DPL, Типы - это константы - IDT_TYPE...
	g_idt[num].base_hi = (unsigned short)(hndlr_addr >> 16); //// Старшие биты адреса обработчика
}
__declspec(naked) void keyb_handler()
{
	__asm pusha;
	ticks++;
	// Обработка поступивших данных
	keyb_process_keys();
	// Отправка контроллеру 8259 нотификации о том, что прерывание
	/*обработано.Если не отправлять нотификацию, то контроллер не будет посылать
		новых сигналов о прерываниях до тех пор, пока ему не сообщать что
		прерывание обработано.*/
	outb(PIC1_PORT, 0x20);
	__asm {
        popa
        iretd
	}
}

void keyb_init()
{
	intr_reg_handler(9, GDT_CS, 0x80 | IDT_TYPE_INTR, keyb_handler); // Регистрация обработчика прерывания (segm_sel=0x8, P=1, DPL=0, Type=Intr)
	outb(PIC1_PORT + 1, 0xFF ^ 0x02);								 // Разрешение только прерываний клавиатуры от контроллера 8259 (0xFF - все прерывания, 0x02 - бит IRQ1 (клавиатура))
	// Разрешены будут только прерывания, чьи биты установлены в 0
}

void intr_init()
{
	// Функция инициализации системы прерываний: заполнение массива с адресами обработчиков
	int i;
	int idt_count = sizeof(g_idt) / sizeof(g_idt[0]);
	for (i = 0; i < idt_count; i++)
		intr_reg_handler(i, GDT_CS, 0x80 | IDT_TYPE_INTR,
						 default_intr_handler); // segm_sel=0x8, P=1, DPL=0, Type=Intr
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

void init_dict()
{
	words[0] = (char *)"able pystyy";
	words[1] = (char *)"about noin";
	words[2] = (char *)"above edell1";
	words[3] = (char *)"across poikki";
	words[4] = (char *)"add lis1t1";
	words[5] = (char *)"after j1lkeen";
	words[6] = (char *)"again uudelleen";
	words[7] = (char *)"against vastaan";
	words[8] = (char *)"ago sitten";
	words[9] = (char *)"air ilmaa";
	words[10] = (char *)"all kaikki";
	words[11] = (char *)"almost melkein";
	words[12] = (char *)"alone yksin";
	words[13] = (char *)"along pitkin";
	words[14] = (char *)"already jo";
	words[15] = (char *)"also my2s";
	words[16] = (char *)"although siit1 huolimatta";
	words[17] = (char *)"always aina";
	words[18] = (char *)"american amerikkalainen";
	words[19] = (char *)"among joukossa";
	words[20] = (char *)"and ja";
	words[21] = (char *)"animal el1in";
	words[22] = (char *)"animals el1imet";
	words[23] = (char *)"another toinen";
	words[24] = (char *)"answer vastaus";
	words[25] = (char *)"any mink1 tahansa";
	words[26] = (char *)"anything mit1 tahansa";
	words[27] = (char *)"apple omena";
	words[28] = (char *)"are ovat";
	words[29] = (char *)"area alueella";
	words[30] = (char *)"around noin";
	words[31] = (char *)"as kuten";
	words[32] = (char *)"asked kysyi";
	words[33] = (char *)"at klo";
	words[34] = (char *)"away pois";
	words[35] = (char *)"back takaisin";
	words[36] = (char *)"ball pallo";
	words[37] = (char *)"be olla";
	words[38] = (char *)"beautiful kaunis";
	words[39] = (char *)"became tuli";
	words[40] = (char *)"because koska";
	words[41] = (char *)"become tulla";
	words[42] = (char *)"been ollut";
	words[43] = (char *)"before ennen";
	words[44] = (char *)"began alkoi";
	words[45] = (char *)"begin alkaa";
	words[46] = (char *)"behind takana";
	words[47] = (char *)"being oleminen";
	words[48] = (char *)"below alla";
	words[49] = (char *)"bet veto";
	words[50] = (char *)"better paremmin";
	words[51] = (char *)"between v1lill1";
	words[52] = (char *)"big iso";
	words[53] = (char *)"black musta";
	words[54] = (char *)"blue sininen";
	words[55] = (char *)"boat vene";
	words[56] = (char *)"body kehon";
	words[57] = (char *)"book kirja";
	words[58] = (char *)"both molemmat";
	words[59] = (char *)"bottom pohja";
	words[60] = (char *)"box laatikko";
	words[61] = (char *)"boy poika";
	words[62] = (char *)"bring tuoda";
	words[63] = (char *)"brought toi";
	words[64] = (char *)"build rakentaa";
	words[65] = (char *)"built rakennettu";
	words[66] = (char *)"but mutta";
	words[67] = (char *)"by kirjoittaja";
	words[68] = (char *)"called nimelt11n";
	words[69] = (char *)"came tuli";
	words[70] = (char *)"can voi";
	words[71] = (char *)"cannot ei voi";
	words[72] = (char *)"cant ei voi";
	words[73] = (char *)"car auto";
	words[74] = (char *)"care hoito";
	words[75] = (char *)"carefully huolellisesti";
	words[76] = (char *)"carry kantaa";
	words[77] = (char *)"center keskusta";
	words[78] = (char *)"certain varma";
	words[79] = (char *)"change muuttaa";
	words[80] = (char *)"check tarkistaa";
	words[81] = (char *)"children lapset";
	words[82] = (char *)"city kaupunki";
	words[83] = (char *)"class luokkaa";
	words[84] = (char *)"close kiinni";
	words[85] = (char *)"cold kylm1";
	words[86] = (char *)"come tule";
	words[87] = (char *)"common yleinen";
	words[88] = (char *)"complete saattaa loppuun";
	words[89] = (char *)"could voisi";
	words[90] = (char *)"country maa";
	words[91] = (char *)"course tietenkin";
	words[92] = (char *)"cut leikata";
	words[93] = (char *)"damage vahingoittaa";
	words[94] = (char *)"dark tumma";
	words[95] = (char *)"day p1iv1";
	words[96] = (char *)"dear rakas";
	words[97] = (char *)"deep syv1";
	words[98] = (char *)"did teki";
	words[99] = (char *)"different eri";

	// Sort
}

void init_shift()
{
	shift_codes[0] = 0;
	shift_codes[1] = 0;
	shift_codes[2] = '!';
	shift_codes[3] = '@';
	shift_codes[4] = '#';
	shift_codes[5] = '$';
	shift_codes[6] = '%';
	shift_codes[7] = '^';
	shift_codes[8] = '&';
	shift_codes[9] = '*';
	shift_codes[10] = '(';
	shift_codes[11] = ')';
	shift_codes[12] = '_';
	shift_codes[13] = '+';
	shift_codes[14] = 0;
	shift_codes[15] = 0;
	shift_codes[16] = 'Q';
	shift_codes[17] = 'W';
	shift_codes[18] = 'E';
	shift_codes[19] = 'R';
	shift_codes[20] = 'T';
	shift_codes[21] = 'Y';
	shift_codes[22] = 'U';
	shift_codes[23] = 'I';
	shift_codes[24] = 'O';
	shift_codes[25] = 'P';
	shift_codes[26] = '{';
	shift_codes[27] = '}';
	shift_codes[28] = 0;
	shift_codes[29] = 0;
	shift_codes[30] = 'A';
	shift_codes[31] = 'S';
	shift_codes[32] = 'D';
	shift_codes[33] = 'F';
	shift_codes[34] = 'G';
	shift_codes[35] = 'H';
	shift_codes[36] = 'J';
	shift_codes[37] = 'K';
	shift_codes[38] = 'L';
	shift_codes[39] = ':';
	shift_codes[40] = '\"';
	shift_codes[41] = '~';
	shift_codes[42] = 0;
	shift_codes[43] = '|';
	shift_codes[44] = 'Z';
	shift_codes[45] = 'X';
	shift_codes[46] = 'C';
	shift_codes[47] = 'V';
	shift_codes[48] = 'B';
	shift_codes[49] = 'N';
	shift_codes[50] = 'M';
	shift_codes[51] = '<';
	shift_codes[52] = '>';
	shift_codes[53] = '?';
	shift_codes[54] = 0;
	shift_codes[55] = 0;
	shift_codes[56] = 0;
	shift_codes[57] = ' ';
}

void out_str(int color, const char *ptr, unsigned int strnum)
{
	unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * strnum;
	while (*ptr)
	{
		video_buf[0] = (unsigned char)*ptr; // Символ (код)
		video_buf[1] = color;				// Цвет символа и фона
		video_buf += 2;
		ptr++;
		column++;
	}
}

void out_symbol(char c, int str, int col)
{
	unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * str + 2 * col;
	video_buf[0] = (unsigned char)c;
	change_xy(line, column + 1);
}

void print_word(int i, unsigned int strnum)
{
	unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * strnum;
	char *ptr = words[i];
	int j = 0;
	while (words[i][j] != '\0')
	{
		video_buf[0] = (unsigned char)words[i][j]; // Символ (код
		video_buf += 2;
		column++;
		j++;
	}
	column = 0;
}

void print_translate(int num, int flag)
{
	if (flag == 0)
		column = 0;
	char *ptr = words[num];
	while (*ptr != ' ')
		*ptr++;
	while (*ptr == ' ')
		*ptr++;
	while (*ptr)
	{
		if (*ptr == '1')
		{
			out_symbol(132, line, column);
		}
		if (*ptr == '2')
		{
			out_symbol(148, line, column);
		}
		if ((*ptr != ' ') && (*ptr != '1') && (*ptr != '2'))
		{
			out_symbol((char)*ptr, line, column);
		}
		*ptr++;
	}
	line++;
}

void on_key(unsigned int scan_code)
{
	if (scan_code == 28)
	{ // enter
		handler_command();
		out_str(0x07, "#", ++line);
		change_xy(line, 2);
		out_str(0x07, "", line);
		return;
	}
	if (scan_code == 14)
	{ // backspace
		if (column > 2)
		{
			unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
			video_buf += 80 * 2 * line + 2 * column;
			if (column != 0)
			{
				video_buf[0] = '\0';
				column--;
			}
			else
				line--;
			change_xy(line, column);
			return;
		}
		return;
	}
	if (scan_code == 42 && lshift == false)
	{
		lshift = true;
		return;
	}
	if (scan_code == 54 && rshift == false)
	{
		rshift = true;
		return;
	}
	if (scan_code > 57) // больше пробела пока пока
		return;
	if (lshift == false && rshift == false)
	{
		out_symbol(codes[scan_code], line, column);
	}
	else
	{
		out_symbol(shift_codes[scan_code], line, column);
	}
}

void shift_check(unsigned char scan_code)
{
	if (scan_code == 170)
	{
		lshift = false;
		return;
	}
	if (scan_code == 182)
	{
		rshift = false;
		return;
	}
}

void keyb_process_keys()
{
	ticks++;
	// Проверка что буфер PS/2 клавиатуры не пуст (младший бит присутствует)
	if (inb(0x64) & 0x01)
	{

		unsigned char scan_code;
		unsigned char state;
		scan_code = inb(0x60); // Считывание символа с PS/2 клавиатуры
		if (scan_code < 128)   // Скан-коды выше 128 - это отпускание клавиши
			on_key(scan_code);
		else
		{
			shift_check(scan_code);
		}
		char str[4] = {'\0'};
		itoa(scan_code, str);
		// out_str(0x07,(const char*)str, line++);
	}
}

void handler_command()
{
	char command[41];
	read_data(command, 1);
	line++;
	lower(command);
	if (is_command(command, "info") == 1)
	{
		if (line + 3 >= 24)
		{
			clear_sreen(1);
			clear_sreen(1);
			clear_sreen(1);
		}
		out_str(0x07, "Mitrashenkova Ulana, 4851001/10001", line++);
		column = 0;
		out_str(0x07, "translator: FASNM, compiler: ms c", line++);
		column = 0;
		out_str(0x07, letters, line++);
		column = 0;
	}
	else if (is_command(command, "dictinfo") == 1)
	{
		char text1[] = "Number of words: 500";
		char text2[] = "Number of loaded words:         ";
		init_dict();
		out_str(0x07, "Dictionary: en -> fin", line++);
		column = 0;
		char str[4] = {'\0'};
		char *ptr = get_loaded_word(str);
		int i = 25;
		while (*ptr)
		{
			text2[i] = *ptr;
			i++;
			ptr++;
		}
		if (line + 2 >= 24)
		{
			clear_sreen(1);
			clear_sreen(1);
		}
		out_str(0x07, (const char *)text1, line++);
		column = 0;
		out_str(0x07, (const char *)text2, line++);
		column = 0;
	}

	else if (is_command(command, "translate") == 1)
	{
		if (is_letters_null() == 0)
		{

			return;
		}
		char *ptr = (char *)command;
		char word[30];
		while (*ptr != ' ')
			ptr++;
		while (*ptr == ' ')
			ptr++;
		int i = 0;
		while (*ptr)
		{
			word[i] = *ptr;
			ptr++;
			i++;
		}
		word[i] = '\0';
		lower(word);
		if (strlen(word) < 1 || command[9] != ' ')
		{
			return;
		}
		if (is_letter_push((char)word[0]) == 1)
		{
			int count = binary_search(0, 500, (char *)word);
			if (count != -1)
			{
				out_str(0x07, (const char *)word[count], line++);
				column = 0;
				print_translate(count, 0);
				return;
			}
			out_str(0x07, "No word into dict", line++);
			column = 0;
		}
	}

	else if (is_command(command, "wordstat") == 1)
	{
		if (is_letters_null() == 0)
		{
			// out_str(0x07, "Sorry, but you dont input the letter", line++); column = 0;
			return;
		}
		// out_symbol((char)command[strlen(command)-1], line++, column); column = 0;
		if (is_letter_push((char)command[strlen(command) - 1]) == 1)
		{
			if (command[strlen(command) - 1] > 122)
			{
				for (int i = 0; i < 51; i++)
					if (command[strlen(command) - 1] == shift_codes[i])
						command[strlen(command) - 1] = codes[i];
			}
			int count = 0;
			for (int i = 0; i < 500; i++)
			{
				if ((char)words[i][0] == (char)command[strlen(command) - 1])
					count++;
			}
			char str[4] = {'\0'};
			itoa(count, str);
			char str1[9] = "Letter '";
			char str2[3] = "':";
			char str3[14] = "words loaded.";
			char *ptr = str1;
			column = 0;
			while (*ptr)
			{
				out_symbol((char)*ptr, line, column);
				ptr++;
			}
			out_symbol((char)command[strlen(command) - 1], line, column);
			ptr = str2;
			while (*ptr)
			{
				out_symbol((char)*ptr, line, column);
				ptr++;
			}
			column++;
			ptr = str;
			while (*ptr)
			{
				out_symbol((char)*ptr, line, column);
				ptr++;
			}
			column++;
			ptr = str3;
			while (*ptr)
			{
				out_symbol((char)*ptr, line, column);
				ptr++;
			}
		}
	}

	else if (is_command(command, "anyword") == 1)
	{
		if (is_letters_null() == 0)
		{
			// out_str(0x07, "Sorry, but you dont input the letter", line++); column = 0;
			return;
		}

		if (command[7] != ' ')
		{
			int count = 0;
			int letter_count = 0;
			char let;

			for (int i = 0; i < 27; i++)
			{
				if (letters[i] != '_' && letters[i] != '\0')
				{
					letter_count++;
					if (letter_count == 1)
					{
						let = letters[i];
					}
				}
			}

			int beg = 0;
			int end = 0;

			for (int i = 0; i < 500; i++)
			{
				if (words[i][0] == let)
				{
					beg = i;
					break;
				}
			}

			for (int i = beg; i < 500; i++)
			{
				if (words[i][0] != let)
				{
					end = i - 1;
					break;
				}
			}
			count = ticks % (end - beg) + beg;
			column = 1;
			char *ptr = words[count];
			while (*ptr != ' ')
			{
				out_symbol((char)*ptr, line, column);
				ptr++;
			}
			column++;
			print_translate(count, 1);
		}
		else if (is_letter_push((char)command[strlen(command) - 1]) == 1)
		{
			if (command[strlen(command) - 1] > 122)
			{
				for (int i = 0; i < 51; i++)
					if (command[strlen(command) - 1] == shift_codes[i])
						command[strlen(command) - 1] = codes[i];
			}
			int beg = 0, end = 0;
			char let = (char)command[strlen(command) - 1];
			int i = 0;
			for (i = 0; i < 500; i++)
				if (words[i][0] == let)
					break;
			beg = i;
			for (i = beg; i < 500; i++)
				if (words[i][0] != let)
					break;
			end = i - 1;
			int count = ticks % (end - beg) + beg;
			char *ptr = words[count];
			column = 1;
			while (*ptr != ' ')
			{
				out_symbol((char)*ptr, line, column);
				ptr++;
			}
			column++;
			print_translate(count, 1);
		}
	}

	else if (is_command(command, "shutdown") == 1)
	{
		__asm {
            push dx
            mov dx, 0x604
            mov ax, 0x2000
            out dx, ax
            pop dx
		}
	}

	else
	{
		out_str(0x07, "Error :(", line++);
		column = 0;
	}
}
int is_command(const char *vbaf, const char *comp)
{
	int i = 0, flag = 0;
	;
	for (i = 0; comp[i] != '\0'; i++)
	{
		if (comp[i] != vbaf[i])
			return 0;
	}
	if (vbaf[i] == ' ' || vbaf[i] == '\0')
		return 1;
	else
		return 0;
}

void clear_sreen(int flag)
{
	if (flag == 0)
	{
		unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
		for (int i = 0; i < 2000; i++)
		{
			video_buf[0] = (unsigned char)'\0';
			video_buf[1] = 0x07;
			video_buf += 2;
		}
	}
	else
	{
		unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
		for (int j = 1; j < 25; j++)
		{
			for (int i = 0; i < VIDEO_WIDTH; i++)
			{
				*(video_buf + ((j - 1) * VIDEO_WIDTH + i) * 2) = *(video_buf + (j * VIDEO_WIDTH + i) * 2);
				(video_buf + ((j - 1) * VIDEO_WIDTH + i) * 2)[1] = 0x07;
			}
		}
		for (int i = VIDEO_WIDTH * 24; i < VIDEO_WIDTH * 25; i++)
			*(video_buf + i * 2) = '\0';

		line--;
		column = 1;
		out_symbol('#', line, 0);
	}
}

void change_xy(int Yline, int Xcolumn)
{
	if (Yline >= 24)
	{
		clear_sreen(1);
		Yline = line;
	}
	if (Xcolumn > 42)
	{
		unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
		video_buf += 80 * 2 * line + (column) * 2;
		video_buf[0] = '\0';
		Xcolumn--;
	}
	unsigned short new_pos = (Yline * VIDEO_WIDTH) + Xcolumn;
	outb(CURSOR_PORT, 0x0F);
	outb(CURSOR_PORT + 1, (unsigned char)(new_pos & 0xFF));
	outb(CURSOR_PORT, 0x0E);
	outb(CURSOR_PORT + 1, (unsigned char)((new_pos >> 8) & 0xFF));
	line = Yline;
	column = Xcolumn;
}

void read_data(char *pointer, int flag)
{
	if (flag == 0)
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
	else
	{
		int i;
		unsigned char *video_buf = (unsigned char *)VIDEO_BUF_PTR;
		video_buf += 80 * 2 * line + 4;
		char *buf;
		buf = pointer;
		for (i = 0; i < 40; i++) // -2
		{
			if ((char)video_buf[0] == '\0')
				break;
			pointer[i] = (char)video_buf[0];
			video_buf += 2;
		}
		pointer[i] = '\0';
		pointer = buf;
	}
}

char *get_loaded_word(char *str)
{
	int count = 0;
	int max = 0;
	for (int i = 0; i < 27; i++)
	{
		if (letters[i] != '_' && letters[i] != '\0')
		{
			for (int j = 0; j < 209; j++)
			{
				if (letters[i] == words[j][0])
					count++;
			}
			// out_symbol(letters[i], line++, column); column=0;
		}
	}

	itoa(count, str);
	return str;
}
int binary_search(int left, int right, char *target)
{
	while (left <= right)
	{
		int mid = (left + right) / 2;
		int comparison = mystrcmp((const char *)(words[mid]), (const char *)target);
		if (comparison == 0)
		{
			return mid;
		}
		else if (comparison < 0)
		{
			left = mid + 1;
		}
		else
		{
			right = mid - 1;
		}
	}

	return -1;
}

int strlen(char *str)
{
	int len = 0;
	while (*str)
	{
		len++;
		str++;
	}
	return len;
}

void reverse(char s[])
{
	int i, j;
	char c;

	for (i = 0, j = strlen(s) - 1; i < j; i++, j--)
	{
		c = s[i];
		s[i] = s[j];
		s[j] = c;
	}
}

void itoa(int n, char *s)
{
	int i, sign;

	if ((sign = n) < 0) /* записываем знак */
		n = -n;			/* делаем n положительным числом */
	i = 0;
	do
	{						   /* генерируем цифры в обратном порядке */
		s[i++] = n % 10 + '0'; /* берем следующую цифру */
	} while ((n /= 10) > 0);   /* удаляем */
	if (sign < 0)
		s[i++] = '-';
	s[i] = '\0';
	reverse(s);
}

int is_letters_null()
{
	int len = 0;
	for (int i = 0; i < 27; i++)
	{
		if (letters[i] != '_' && letters[i] != '\0')
			len++;
	}
	if (len == 0)
		return 0;
	else
		return 1;
}

int mystrcmp(const char *str1, const char *str2)
{
	while (*str1 != ' ')
	{
		// если символы отличаются или достигнут конец второй строки
		if (*str1 != *str2)
		{
			break;
		}

		// переход к следующей паре символов
		str2++;
		str1++;
	}

	if (*(const unsigned char *)str1 == ' ' && *(const unsigned char *)str2 == '\0')
		return 0;
	// вернуть разницу ASCII после преобразования `char*` в `unsigned char*`
	return *(const unsigned char *)str1 - *(const unsigned char *)str2;
}
int is_letter_push(char c)
{
	for (int i = 0; i < 27; i++)
	{
		if (c == letters[i])
			return 1;
	}
	return 0;
}
void lower(char *str)
{
	for (int j = 0; str[j] != '\0'; j++)
		for (int i = 0; i < 51; i++)
			if (str[j] == shift_codes[i])
				str[j] = codes[i];
}

extern "C" int kmain()
{
	const char *hello = "Welcome to DictOS ^^";
	read_data(letters, 0);
	clear_sreen(0);
	// out_str(0x07, (const char*)letters, 0); column = 1;
	out_str(0x07, hello, 0);
	column = 1;
	out_str(0x07, "#", 1);
	line++;
	init_dict();
	init_shift();
	change_xy(line, column);
	intr_disable();
	intr_init(); // иницилизации системы прерывания
	keyb_init();
	intr_start();  // регистрация таблицы дескрипторов
	intr_enable(); // включение прерывания;

	while (1)
	{
		ticks++;
		// Разрешение только прерываний клавиатуры от контроллера 8259
		outb(PIC1_PORT + 1, 0xFF ^ 0x02);
		__asm hlt;
	}
	return 0;
}
__asm("jmp kmain");
#define VIDEO_BUF_PTR (0xb8000)
#define IDT_TYPE_INTR (0x0E)
#define IDT_TYPE_TRAP (0x0F)
#define GDT_CS (0x8)			// Селектор секции кода, установленный загрузчиком ОС
#define PIC1_PORT (0x20)
#define CURSOR_PORT (0x3D4)
#define VIDEO_WIDTH (80)	    // Ширина текстового экрана

#define ERROR_CHAR 1
#define ERROR_OF 2
#define ERROR_ARG 3
#define MAX_INT 2147483647

#define SECYEAR 31536000//секунды в году
#define SECLYEAR 31622400//секунды в високосном году
#define DH 24
#define HM 60
#define HS 60

#define backspace 14
#define enter 28

const unsigned int secs_per_year[] = { SECYEAR,SECLYEAR };
char symbols[37] = "0123456789abcdefghijklmnopqrstuvwxyz";
char scanTable[] = { '\0', '\0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\0', '\0', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', '\0', 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', '<', '>', '+','\0', '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', '\0', '*', '\0', ' ', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '-', '\0', '\0', '\0', '+', '\0' };
int osColour = 0x07, line = 0, pos = 0;
//char month_days[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
//char week_days[7] = { 4,5,6,0,1,2,3 };
//Thu=4, Fri=5, Sat=6, Sun=0, Mon=1, Tue=2, Wed=3

struct date {
	unsigned short year;
	unsigned int month;
	unsigned int day;
	unsigned int hour;
	unsigned int min;
	unsigned int sec;
};

date return_val = {};

typedef void (*intr_handler)();
void default_intr_handler();
void intr_reg_handler(int num, unsigned short segm_sel, unsigned short flags, intr_handler hndlr);
void intr_init();
void intr_start();
void intr_enable();
void intr_disable();
static inline unsigned char inb(unsigned short port);
static inline void outb(unsigned short port, unsigned char data);
void keyb_init();
void keyb_handler();
void keyb_process_keys();
void cursor_moveto(unsigned int strnum, unsigned int pos);
void on_key(char scanCode);
void Backspace();
void Enter();
int strCmp(char* a, const char* b);
void out_str(int color, const char* ptr, unsigned int strnum);
void setColour(char col);
int strLen(char* a);
int Atoi(char* ptr, int length);
int Ctoi(char c);
unsigned long long Pow(int a, unsigned int b);
int getArg(char* c, int shift, int len, char* arg, int arg_len);
static const inline int is_leap(unsigned short y);
unsigned int days_per_month(int month, int leap);
long long div(long long a, int b);
long long mod(long long a, int b);
void info();
void clear();
void shutdown();
void nsconv(char* c);
void posixtime(char* s);
void wintime(char* s);

// Структура описывает данные об обработчике прерывания
struct idt_entry{
	unsigned short base_lo; // Младшие биты адреса обработчика
	unsigned short segm_sel; // Селектор сегмента кода
	unsigned char always0; // Этот байт всегда 0
	unsigned char flags; // Флаги тип. Флаги: P, DPL, Типы - это  константы - IDT_TYPE...
	unsigned short base_hi; // Старшие биты адреса обработчика
} __attribute__((packed)); // Выравнивание запрещено

// Структура, адрес которой передается как аргумент команды lidt
struct idt_ptr{
	unsigned short limit;
	unsigned int base;
} __attribute__((packed)); // Выравнивание запрещеноstruct idt_entry g_idt[256]; // Реальная таблица IDT
struct idt_ptr g_idtp; // Описатель таблицы для команды lidt

// Пустой обработчик прерываний. Другие обработчики могут быть реализованы  по этому шаблону
void default_intr_handler(){
	asm("pusha");
	asm("popa; leave; iret");
}

void intr_reg_handler(int num, unsigned short segm_sel, unsigned short flags, intr_handler hndlr){
	unsigned int hndlr_addr = (unsigned int)hndlr;
	g_idt[num].base_lo = (unsigned short)(hndlr_addr & 0xFFFF);
	g_idt[num].segm_sel = segm_sel;
	g_idt[num].always0 = 0;
	g_idt[num].flags = flags;
	g_idt[num].base_hi = (unsigned short)(hndlr_addr >> 16);
}

// Функция инициализации системы прерываний: заполнение массива с адресами обработчиков
void intr_init(){
	int i;
	int idt_count = sizeof(g_idt) / sizeof(g_idt[0]);
	for (i = 0; i < idt_count; i++) intr_reg_handler(i, GDT_CS, 0x80 | IDT_TYPE_INTR, default_intr_handler);
	// segm_sel=0x8, P=1, DPL=0, Type=Intr
}

void intr_start(){
	int idt_count = sizeof(g_idt) / sizeof(g_idt[0]);
	g_idtp.base = (unsigned int)(&g_idt[0]);
	g_idtp.limit = (sizeof(struct idt_entry) * idt_count) - 1;
	asm("lidt %0" : : "m" (g_idtp));
}

void intr_enable(){
	asm("sti");
}

void intr_disable(){
	asm("cli");
}

static inline unsigned char inb(unsigned short port){ // Чтение из порта
	unsigned char data;
	asm volatile ("inb %w1, %b0" : "=a" (data) : "Nd" (port));
	return data;
}

static inline void outb(unsigned short port, unsigned char data){ // Запись
	asm volatile ("outb %b0, %w1" : : "a" (data), "Nd" (port));
}
void keyb_init(){
	// Регистрация обработчика прерывания
	intr_reg_handler(0x09, GDT_CS, 0x80 | IDT_TYPE_INTR, keyb_handler);
	// segm_sel=0x8, P=1, DPL=0, Type=Intr
	// Разрешение только прерываний клавиатуры от контроллера 8259
	outb(PIC1_PORT + 1, 0xFF ^ 0x02); // 0xFF - все прерывания, 0x02 -бит IRQ1(клавиатура).
	// Разрешены будут только прерывания, чьи биты установлены в 0
}

void keyb_handler(){
	asm("pusha");
	// Обработка поступивших данных
	keyb_process_keys();
	// Отправка контроллеру 8259 нотификации о том, что прерывание  обработано
	outb(PIC1_PORT, 0x20);
	asm("popa; leave; iret");
}
void keyb_process_keys(){
	// Проверка что буфер PS/2 клавиатуры не пуст (младший бит присутствует)
	if (inb(0x64) & 0x01){
		unsigned char scan_code;
		unsigned char state;
		scan_code = inb(0x60); // Считывание символа с PS/2 клавиатуры
		if (scan_code < 128) // Скан-коды выше 128 - это отпускание клавиши
			on_key(scan_code);
	}
}
void cursor_moveto(unsigned int strnum, unsigned int pos){
	unsigned short new_pos = (strnum * VIDEO_WIDTH) + pos;
	outb(CURSOR_PORT, 0x0F);
	outb(CURSOR_PORT + 1, (unsigned char)(new_pos & 0xFF));
	outb(CURSOR_PORT, 0x0E);
	outb(CURSOR_PORT + 1, (unsigned char)((new_pos >> 8) & 0xFF));
}

void on_key(char scanCode) {
	if (line > 24) clear();
	switch (scanCode) {
		case backspace:
			Backspace();
			return;
		case enter:
			Enter();
			return;
		default:
			if (pos >= 40) return;
			unsigned char* video_buf = (unsigned char*)VIDEO_BUF_PTR + 2 * pos;
			video_buf += 80 * 2 * line;
			video_buf[0] = scanTable[scanCode];
			video_buf[1] = osColour;
			video_buf[2] = ' ';
			video_buf[3] = osColour;
			pos++;
			cursor_moveto(line, pos);
			if (pos == 80) {
				pos = 0;
				if (++line > 24) clear();
				cursor_moveto(line, pos);
			}
	}
}

void Backspace() {
	unsigned char* video_buf = (unsigned char*)VIDEO_BUF_PTR;
	video_buf += 2 * 80 * line + (pos - 1) * 2;
	if (pos == 0) {
		video_buf[0] = ' ';
		video_buf[1] = osColour;
		return;
	}
	pos--;
	video_buf[0] = ' ';
	video_buf[1] = osColour;
	cursor_moveto(line, pos);
}

void Enter() {
	char commandBuff[80];
	unsigned char* video_buf = (unsigned char*)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * line;
	int j = 0;
	while (j < 80) {
		commandBuff[j] = 0;
		j++;
	}
	for (int i = 0, j = 0; i < 80 * 2 - 2; i += 2, j++) {
		if (video_buf[i] >= ' ' && video_buf[i] <= '~') {
			commandBuff[j] = video_buf[i];
		}
		else {
			commandBuff[j] = '\0';
			break;
		}
	}

	++line;

	char Info[] = "info\0";
	char Shutdown[] = "shutdown\0";
	char Clear[] = "clear\0";
	char Nsconv[] = "nsconv\0";
	char Posixtime[] = "posixtime\0";
	char Wintime[] = "wintime\0";

	//out_str(osColour, commandBuff, ++line);

	if (strCmp(commandBuff, Info) == 0) {
		info();
	}
	else if (strCmp(commandBuff, Shutdown) == 0) {
		shutdown();
	}
	else if (strCmp(commandBuff, Clear) == 0) {
		clear();
		clear();
	}
	else if (strCmp(commandBuff, Nsconv) == 0) {
		nsconv(commandBuff);
	}
	else if (strCmp(commandBuff, Posixtime) == 0) {
		posixtime(commandBuff);
	}
	else if (strCmp(commandBuff, Wintime) == 0) {
		wintime(commandBuff);
	}
	else {
		out_str(osColour, "Error: unrecognized command", ++line);
		line++;
	}

	video_buf += 80 * 2 * line;
	video_buf[0] = ' ';
	video_buf[1] = osColour;
	pos = 0;
	if (line > 24) clear();
	cursor_moveto(line, pos);
}

int strCmp(char* a, const char* b){
	while (*a == ' ')* a++;
	while (*a && *b && *a++ == *b++);
	if ((*b == '\0' && (*a == '\0' || *a == ' '))) return 0;
	else return 1;
}

void out_str(int color, const char* ptr, unsigned int strnum){
	unsigned char* video_buf = (unsigned char*)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * strnum;
	while (*ptr){
		video_buf[0] = (unsigned char)* ptr; // Символ (код) 15
		video_buf[1] = color; // Цвет символа и фона
		video_buf += 2;
		ptr++;
	}
	line++;
	pos = 0;
	cursor_moveto(line, pos);
}
void setColour(char col) {
	switch (col) {
	case 1:
		osColour = 0x08; //Серый
		break;
	case 2:
		osColour = 0x07; //Белый
		break;
	case 3:
		osColour = 0x0E; //Желтый
		break;
	case 4:
		osColour = 0x01; //Синий
		break;
	case 5:
		osColour = 0x04; //Красный
		break;
	case 6:
		osColour = 0x02; //Зеленый
		break;
	default:
		osColour = 0x07;
		break;
	}
}

int strLen(char* a){
	int len = 0;
	while (*a++) len++;
	return len;
}

int Atoi(char* ptr, int length) {
	int i;
	int num = 0;
	for (i = 0; i < length; i++) {
		num *= 10;
		num += ptr[i] - '0';
	}
	return num;
}

int Ctoi(char c) {
	for (int i = 0; i < 37; i++) if (symbols[i] == c) return i;
	return -1;
}

unsigned long long Pow(int a, unsigned int b) {
	unsigned long long c = 1;
	while (b--) c *= a;
	return c;
}

int getArg(char* c, int shift, int len, char* arg, int arg_len) {
	int i = shift;

	while (c[i] != ' ' && i < len) i++;
	int len_arg = i - shift;

	for (int k = 0; k < len_arg; k++) {
		arg[k] = c[k + shift];
	}
	return len_arg;
}

static const inline int is_leap(unsigned short y) {
	return (((((y) % 4) == 0 && ((y) % 100) != 0) || ((y) % 400) == 0));
}

unsigned int days_per_month(int month, int leap) {
	return (28 + (month + month / 8) % 2 + 2 % month + 2 * (1 / month) + ((month == 2) && leap));//количество дней в месяце 
}

long long div(long long a, int b){
	long long quot = 0, rem = 0;
	long long i = a - b;
	while (i >= 0){
		quot++;
		rem = i;
		i -= b;
	}
	return quot;
}

long long mod(long long a, int b) {
	long long quot = 0, rem = 0;
	long long i = a - b;
	while (i >= 0) {
		quot++;
		rem = i;
		i -= b;
	}
	return rem;
}

////////////////////////////////////////////////////////Команды для работы с OS
void info() {
	out_str(osColour, "Developer: Tiulenev Mark", ++line);
	out_str(osColour, "Assembler translator: YASM", ++line);
	out_str(osColour, "Syntaxis: Intel", ++line);
	out_str(osColour, "Compiler: GCC", ++line);
	line++;
}

void clear() {
	unsigned char* video_buf = (unsigned char*)VIDEO_BUF_PTR;
	for (int i = 0; i < 80 * 2 * 24; i++, video_buf += 2) {
		video_buf[0] = 0; // Символ (код)
		video_buf[1] = osColour; // Цвет символа и фона
	}
	line = 0;
	pos = 0;
}

void shutdown(){
	asm volatile ("outw %w0, %w1" : : "a" (0x2000), "Nd"(0x604)); 
}

void nsconv(char* c) {
	char num_src[80] = { '\0' };
	char base_src[3] = { '\0' };
	char num_dst[80] = { '\0' };
	char base_dst[3] = { '\0' };
	char err_arg[80] = { '\0' };

	int length = strLen(c);
	int err = 0;
	int shift = 7;
	int num_src_len = getArg(c, shift, length, num_src, 80);

	shift += num_src_len + 1;
	int base_src_len = getArg(c, shift, length, base_src, 3);

	shift += base_src_len + 1;
	int base_dst_len = getArg(c, shift, length, base_dst, 3);

	shift += base_dst_len + 1;
	int err_len = getArg(c, shift, length, err_arg, 80);

	if (num_src[0] == '\0' || base_src[0] == '\0' || base_dst[0] == '\0') {
		//printf("Incorrect number of arguments");
		out_str(osColour, "Incorrect number of arguments", ++line);
		line++;
		return;
	}

	if (err_len > 0) {
		err = ERROR_ARG;
		out_str(osColour, "Incorrect number of arguments", ++line);
		line++;
		return;
	}

	int bS = Atoi(base_src, base_src_len);
	int aS = Atoi(base_dst, base_dst_len);

	int num = 0;

	int numlen = num_src_len;
	int op;
	for (int i = 0; i < numlen; i++) {
		if (Ctoi(num_src[i]) >= bS) {
			err = ERROR_CHAR;
		}
		op = Ctoi(num_src[i]) * Pow(bS, numlen - i - 1);
		if (num > MAX_INT - op) {
			err = ERROR_OF;
		}
		num += op;
	}
	if (err == ERROR_CHAR) {
		//printf("Incorrect symbol");
		out_str(osColour, "Incorrect symbol", ++line);
		line++;
		return;
	}
	if (err == ERROR_OF) {
		//printf("Integer overflow");
		out_str(osColour, "Integer overflow", ++line);
		line++;
		return;
	}
	numlen = 0;
	int numcp = num;
	while (numcp /= aS) numlen++;

	for (int i = numlen; i >= 0; i--) {
		num_dst[i] = symbols[num % aS];
		num /= aS;
	}
	//printf("%s\n", num_dst);
	out_str(osColour, num_dst, ++line);
	line++;
}

//void posixtime(char* s) {
//	char num_src[80] = { '\0' };
//	char final_date[20] = { '\0' };
//	//char tmpBuf[30] = { '\0' };
//
//	char ntp_hour, ntp_minute, ntp_second, ntp_week_day, ntp_date, ntp_month, leap_days, leap_year_ind;
//	short temp_days;
//	int ntp_year, days_since_epoch, day_of_year;
//	char key;
//
//	int length = strLen(s);
//	int shift = 10;
//	int num_src_len = getArg(s, shift, length, num_src, 80);
//
//	if (num_src[0] == '\0') {
//		out_str(osColour, "Incorrect number of arguments", ++line);
//		return;
//	}
//
//	long long epoch = 0;
//	int numlen = num_src_len;
//	long long op;
//	for (int i = 0; i < numlen; i++) {
//		op = Ctoi(num_src[i]) * Pow(10, numlen - i - 1);
//		epoch += op;
//	}
//	//out_str(osColour, itoa(epoch, tmpBuf), ++line);
//
//	leap_days = 0;
//	leap_year_ind = 0;
//
//	ntp_second = epoch % 60;
//	epoch /= 60;
//	ntp_minute = epoch % 60;
//	epoch /= 60;
//	ntp_hour = epoch % 24;
//	epoch /= 24;
//
//	days_since_epoch = epoch;      //number of days since epoch
//	ntp_week_day = week_days[days_since_epoch % 7];  //Calculating WeekDay
//
//	ntp_year = 1970 + (days_since_epoch / 365); // ball parking year, may not be accurate!
//
//	int i;
//	for (i = 1972; i < ntp_year; i += 4)      // Calculating number of leap days since epoch/1970
//		if (((i % 4 == 0) && (i % 100 != 0)) || (i % 400 == 0)) leap_days++;
//
//	ntp_year = 1970 + ((days_since_epoch - leap_days) / 365); // Calculating accurate current year by (days_since_epoch - extra leap days)
//	day_of_year = ((days_since_epoch - leap_days) % 365) + 1;
//
//
//	if (((ntp_year % 4 == 0) && (ntp_year % 100 != 0)) || (ntp_year % 400 == 0)){
//		month_days[1] = 29;     //February = 29 days for leap years
//		leap_year_ind = 1;    //if current year is leap, set indicator to 1 
//	}
//	else month_days[1] = 28; //February = 28 days for non-leap years 
//
//	temp_days = 0;
//
//	for (ntp_month = 0; ntp_month <= 11; ntp_month++){ //calculating current Month
//		if (day_of_year <= temp_days) break;
//		temp_days = temp_days + month_days[ntp_month];
//	}
//
//	temp_days = temp_days - month_days[ntp_month - 1]; //calculating current Date
//	ntp_date = day_of_year - temp_days;
//
//	if (return_val.day > 9) {
//		final_date[1] = symbols[return_val.day % 10];
//		return_val.day /= 10;
//		final_date[0] = symbols[return_val.day % 10];
//	}
//	else {
//		final_date[0] = '0';
//		final_date[1] = symbols[return_val.day % 10];
//	}
//
//	if (return_val.month > 9) {
//		final_date[4] = symbols[return_val.month % 10];
//		return_val.day /= 10;
//		final_date[3] = symbols[return_val.month % 10];
//	}
//	else {
//		final_date[3] = '0';
//		final_date[4] = symbols[return_val.month % 10];
//	}
//
//	for (int i = 9; i >= 6; i--) {
//		final_date[i] = symbols[return_val.year % 10];
//		return_val.year /= 10;
//	}
//
//	if (return_val.hour > 9) {
//		final_date[12] = symbols[ntp_hour % 10];
//		return_val.day /= 10;
//		final_date[11] = symbols[ntp_hour % 10];
//	}
//	else {
//		final_date[11] = '0';
//		final_date[12] = symbols[ntp_hour % 10];
//	}
//
//	if (return_val.min > 9) {
//		final_date[15] = symbols[ntp_minute % 10];
//		ntp_minute /= 10;
//		final_date[14] = symbols[ntp_minute % 10];
//	}
//	else {
//		final_date[14] = '0';
//		final_date[15] = symbols[ntp_minute % 10];
//	}
//
//	if (return_val.sec > 9) {
//		final_date[18] = symbols[ntp_second % 10];
//		ntp_second /= 10;
//		final_date[17] = symbols[ntp_second % 10];
//	}
//	else {
//		final_date[17] = '0';
//		final_date[18] = symbols[ntp_second % 10];
//	}
//	out_str(osColour, final_date, ++line);
//	line++;
//
//}

void posixtime(char* s) {
	char num_src[80] = { '\0' };
	char final_date[20] = { '\0' };
	//char tmpBuf[30] = { '\0' };
	char err_arg[80] = { '\0' };

	int length = strLen(s);
	int shift = 10;
	int num_src_len = getArg(s, shift, length, num_src, 80);

	int i = 0;
	while (i != num_src_len) {
		if (num_src[i] >= 'a' && num_src[i] <= 'z') {
			out_str(osColour, "Incorrect argument", ++line);
			line++;
			return;
		}
		i++;
	}

	shift += num_src_len + 1;
	int err_len = getArg(s, shift, length, err_arg, 80);

	if (err_len > 0) {
		out_str(osColour, "Incorrect number of arguments", ++line);
		line++;
		return;
	}

	if (num_src[0] == '\0') {
		out_str(osColour, "Incorrect number of arguments", ++line);
		line++;
		return;
	}

	long long epoch = 0;
	int numlen = num_src_len;
	//out_str(osColour, itoa(numlen, tmpBuf), ++line);
	long long op;
	for (int i = 0; i < numlen; i++) {
		op = Ctoi(num_src[i]) * Pow(10, numlen - i - 1);
		epoch += op;
	}

	//out_str(osColour, itoa(epoch, tmpBuf), ++line);
	return_val.year = 0;
	return_val.month = 0;
	return_val.day = 0;
	return_val.hour = 0;
	return_val.min = 0;
	return_val.sec = 0;

	int years_passed = 0;
	for (years_passed;; years_passed++) {
		int is_current_leap = is_leap(1970 + years_passed);
		//if (epoch / secs_per_year[is_current_leap] == 0) break;
		if (div(epoch, secs_per_year[is_current_leap]) == 0) break;
		epoch -= secs_per_year[is_current_leap];
	}
	return_val.year = years_passed + 1970;

	int leap = is_leap(return_val.year);
	int months = 1;
	//for (months; (epoch / (days_per_month(months, leap) * DH * HM * HS)); (epoch) -= (days_per_month(months, leap) * DH * HM * HS), months++);//как для лет, но для месяцев
	for (months; div(epoch, (days_per_month(months, leap) * DH * HM * HS)); (epoch) -= (days_per_month(months, leap) * DH * HM * HS), months++);//как для лет, но для месяцев
	return_val.month = months;

	//int day = epoch / (DH * HM * HS);
	int day = div(epoch, (DH * HM * HS));
	epoch = epoch - day * DH * HM * HS;//то же что для года и месяца
	return_val.day = day + 1;

	//return_val.hour = (epoch / 3600);
	return_val.hour = div(epoch, 3600);
	epoch = epoch - return_val.hour * 3600;
	//return_val.min = (epoch / 60);
	return_val.min = div(epoch, 60);
	return_val.sec = epoch - return_val.min * 60;

	final_date[2] = '.';
	final_date[5] = '.';
	final_date[10] = ' ';
	final_date[13] = ':';
	final_date[16] = ':';

	if (return_val.day > 9) {
		final_date[1] = symbols[return_val.day % 10];
		return_val.day /= 10;
		final_date[0] = symbols[return_val.day % 10];
	}
	else {
		final_date[0] = '0';
		final_date[1] = symbols[return_val.day % 10];
	}

	if (return_val.month > 9) {
		final_date[4] = symbols[return_val.month % 10];
		return_val.month /= 10;
		final_date[3] = symbols[return_val.month % 10];
	}
	else {
		final_date[3] = '0';
		final_date[4] = symbols[return_val.month % 10];
	}

	for (int i = 9; i >= 6; i--) {
		final_date[i] = symbols[return_val.year % 10];
		return_val.year /= 10;
	}

	if (return_val.hour > 9) {
		final_date[12] = symbols[return_val.hour % 10];
		return_val.hour /= 10;
		final_date[11] = symbols[return_val.hour % 10];
	}
	else {
		final_date[11] = '0';
		final_date[12] = symbols[return_val.hour % 10];
	}

	if (return_val.min > 9) {
		final_date[15] = symbols[return_val.min % 10];
		return_val.min /= 10;
		final_date[14] = symbols[return_val.min % 10];
	}
	else {
		final_date[14] = '0';
		final_date[15] = symbols[return_val.min % 10];
	}

	if (return_val.sec > 9) {
		final_date[18] = symbols[return_val.sec % 10];
		return_val.sec /= 10;
		final_date[17] = symbols[return_val.sec % 10];
	}
	else {
		final_date[17] = '0';
		final_date[18] = symbols[return_val.sec % 10];
	}
	out_str(osColour, final_date, ++line);
	line++;
}

void wintime(char* s) {
	char num_src[80] = { '\0' };
	char final_date[20] = { '\0' };
	char err_arg[80] = { '\0' };

	int length = strLen(s);
	int shift = 8;
	int num_src_len = getArg(s, shift, length, num_src, 80);

	int i = 0;
	while (i != num_src_len) {
		if (num_src[i] >= 'a' && num_src[i] <= 'z') {
			out_str(osColour, "Incorrect argument", ++line);
			line++;
			return;
		}
		i++;
	}

	shift += num_src_len + 1;
	int err_len = getArg(s, shift, length, err_arg, 80);

	if (err_len > 0) {
		out_str(osColour, "Incorrect number of arguments", ++line);
		line++;
		return;
	}

	if (num_src[0] == '\0') {
		out_str(osColour, "Incorrect number of arguments", ++line);
		line++;
		return;
	}

	long long epoch = 0;
	int numlen = num_src_len;
	long long op;
	for (int i = 0; i < numlen - 7; i++) {
		op = Ctoi(num_src[i]) * Pow(10, numlen - i - 8);
		epoch += op;
		//out_str(osColour, itoa(epoch, tmpBuf), ++line);
	}

	//out_str(osColour, itoa(epoch, tmpBuf), ++line);
	//epoch = div(epoch, 10000000);
	//out_str(osColour, itoa(epoch, tmpBuf), ++line);

	return_val.year = 0;
	return_val.month = 0;
	return_val.day = 0;
	return_val.hour = 0;
	return_val.min = 0;
	return_val.sec = 0;

	int years_passed = 0;
	for (years_passed;; years_passed++) {
		int is_current_leap = is_leap(1601 + years_passed);
		//if (epoch / secs_per_year[is_current_leap] == 0) break;
		if (div(epoch, secs_per_year[is_current_leap]) == 0) break;
		epoch -= secs_per_year[is_current_leap];
	}
	return_val.year = years_passed + 1601;

	int leap = is_leap(return_val.year);
	int months = 1;
	//for (months; (epoch / (days_per_month(months, leap) * DH * HM * HS)); (epoch) -= (days_per_month(months, leap) * DH * HM * HS), months++);//как для лет, но для месяцев
	for (months; div(epoch, (days_per_month(months, leap) * DH * HM * HS)); (epoch) -= (days_per_month(months, leap) * DH * HM * HS), months++);//как для лет, но для месяцев
	return_val.month = months;

	//int day = epoch / (DH * HM * HS);
	int day = div(epoch, (DH * HM * HS));
	epoch = epoch - day * DH * HM * HS;//то же что для года и месяца
	return_val.day = day + 1;

	//return_val.hour = (epoch / 3600);
	return_val.hour = div(epoch, 3600);
	epoch = epoch - return_val.hour * 3600;
	//return_val.min = (epoch / 60);
	return_val.min = div(epoch, 60);
	return_val.sec = epoch - return_val.min * 60;

	final_date[2] = '.';
	final_date[5] = '.';
	final_date[10] = ' ';
	final_date[13] = ':';
	final_date[16] = ':';

	if (return_val.day > 9) {
		final_date[1] = symbols[return_val.day % 10];
		return_val.day /= 10;
		final_date[0] = symbols[return_val.day % 10];
	}
	else {
		final_date[0] = '0';
		final_date[1] = symbols[return_val.day % 10];
	}

	if (return_val.month > 9) {
		final_date[4] = symbols[return_val.month % 10];
		return_val.month /= 10;
		final_date[3] = symbols[return_val.month % 10];
	}
	else {
		final_date[3] = '0';
		final_date[4] = symbols[return_val.month % 10];
	}

	for (int i = 9; i >= 6; i--) {
		final_date[i] = symbols[return_val.year % 10];
		return_val.year /= 10;
	}

	if (return_val.hour > 9) {
		final_date[12] = symbols[return_val.hour % 10];
		return_val.hour /= 10;
		final_date[11] = symbols[return_val.hour % 10];
	}
	else {
		final_date[11] = '0';
		final_date[12] = symbols[return_val.hour % 10];
	}

	if (return_val.min > 9) {
		final_date[15] = symbols[return_val.min % 10];
		return_val.min /= 10;
		final_date[14] = symbols[return_val.min % 10];
	}
	else {
		final_date[14] = '0';
		final_date[15] = symbols[return_val.min % 10];
	}

	if (return_val.sec > 9) {
		final_date[18] = symbols[return_val.sec % 10];
		return_val.sec /= 10;
		final_date[17] = symbols[return_val.sec % 10];
	}
	else {
		final_date[17] = '0';
		final_date[18] = symbols[return_val.sec % 10];
	}
	out_str(osColour, final_date, ++line);
	line++;
}

extern "C" int kmain(){
	const char* hello = "Welcome to ConvertOS (gcc edition)!";
	line++;

	clear();
	char tmpColour = *(unsigned char*)(0xAA);
	setColour(tmpColour);
	out_str(osColour, hello, 0);
	
	intr_disable();
	intr_init();
	keyb_init();
	intr_start();
	intr_enable();

	while (1) asm("hlt");
	return 0;
}
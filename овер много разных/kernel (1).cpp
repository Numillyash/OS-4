extern "C" int kmain();
__declspec(naked) void startup()
{
    __asm call kmain;
}

#define COLOUR_CODE_ADDRESS 0x9000
#define IDT_TYPE_INTR 0x0E
#define PIC1_PORT 0x20
#define VIDEO_BUFFER_ADDRESS 0xb8000

#define CURSOR_PORT 0x3D4
#define VIDEO_WIDTH 80
#define GDT_CS 0x8

#define NUMBERS_START 0
#define NUMBERS_END 9
#define ALPHABET_START 10
#define ALPHABET_END 35

#define MAX_POSIX_TIME 2147483647
#define MAX_WIN_TIME 9223372036854775807

#define BACKSPACE 14
#define ENTER 28
#define SPACE 57

typedef short error;

void cmdExecuteCommand(void);
void keybLoadKeys(void);
void dispShiftLines(void);
void keybGetSymbol(unsigned char);
void keybProcessBackspace(void);
void keybProcessEnter(void);
void dispClearScreen(void);
void dispSetCursor(void);
void dispPutSymbol(const unsigned char);

enum ERROR_CODES
{
    ERROR_OVERFLOW = -20,
    ERROR_INVALID_SYMBOL,
    ERROR_INVALID_NUMERAL_SYSTEM,
    ERROR_INVALID_COMMAND,
    ERROR_OUT_OF_FORMAT_DATA,
    ERROR_INVALID_ARGUMENT,
    ERROR_SUCCESS = 0
};

const unsigned char CONVERT_APLPHABET[] = "0123456789abcdefghijklmnopqrstuvwxyz";
const unsigned char SUPPORTED_SYMBOLS[] = "\0\0001234567890\0\0\0\0qwertyuiop\0\0\0\0asdfghjkl\0\0\0\0\0zxcvbnm\0\0\0\0\0\0 ";

unsigned char timeStringTemplate[] = "00.00.0000 00:00:00";
unsigned char currentLine;
unsigned char currentColumn;

#pragma pack(push, 1)

struct idt_entry
{
    unsigned short base_lo;
    unsigned short segm_sel;
    unsigned char always0;
    unsigned char flags;
    unsigned short base_hi;
};

struct idt_ptr
{
    unsigned short limit;
    unsigned int base;
};

#pragma pack(pop)

struct idt_entry g_idt[256];
struct idt_ptr g_idtp;

__inline unsigned char inb(unsigned short port)
{
    unsigned char data;
    __asm
    {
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
    __asm
    {
        push dx
        mov dx, port
        mov al, data
        out dx, al
        pop dx
    }
}

__declspec(naked) void intrDefaultHandler()
{
    __asm pusha;

    __asm
    {
        popa
        iretd
    }
}

typedef void (*intr_handler)();

void intrRegHandler(int num, unsigned short segm_sel, unsigned short flags, intr_handler hndlr)
{
    unsigned int hndlr_addr = (unsigned int)hndlr;
    g_idt[num].base_lo = (unsigned short)(hndlr_addr & 0xFFFF);
    g_idt[num].segm_sel = segm_sel;
    g_idt[num].always0 = 0;
    g_idt[num].flags = flags;
    g_idt[num].base_hi = (unsigned short)(hndlr_addr >> 16);
}

void intrInitialize()
{
    for (int i = 0, idt_count = sizeof(g_idt) / sizeof(g_idt[0]); i < idt_count; i++)
        intrRegHandler(i, GDT_CS, 0x80 | IDT_TYPE_INTR, intrDefaultHandler);
}

void intrStart()
{
    int idt_count = sizeof(g_idt) / sizeof(g_idt[0]);
    g_idtp.base = (unsigned int)(&g_idt[0]);
    g_idtp.limit = (sizeof(struct idt_entry) * idt_count) - 1;
    __asm lidt g_idtp;
}

void intrEnable()
{
    __asm sti;
}

void intrDisable()
{
    __asm cli;
}

__declspec(naked) void keybHandler()
{
    __asm pusha;
    keybLoadKeys();
    outb(PIC1_PORT, 0x20);
    __asm
    {
        popa
        iretd
    }
}

void keybInitialize()
{
    intrRegHandler(0x09, GDT_CS, 0x80 | IDT_TYPE_INTR, keybHandler);
    outb(PIC1_PORT + 1, 0xFF ^ 0x02);
}

void keybLoadKeys()
{
    if (inb(0x64) & 0x01)
    {
        unsigned char scanCode = inb(0x60);
        if (scanCode <= 57)
            keybGetSymbol(scanCode);
    }
}

void keybGetSymbol(const unsigned char scanCode)
{
    switch (scanCode)
    {
    case BACKSPACE:
        keybProcessBackspace();
        break;
    case ENTER:
        keybProcessEnter();
        break;
    default:
        dispPutSymbol(SUPPORTED_SYMBOLS[scanCode]);
        break;
    }
}

void keybProcessBackspace()
{
    if (!currentColumn)
        return;
    else
    {
        unsigned char* videoBufferShift = (unsigned char*)VIDEO_BUFFER_ADDRESS + 2 * (VIDEO_WIDTH * currentLine + currentColumn);
        videoBufferShift[0] = 0;
        currentColumn--;
        dispSetCursor();
    }
}

void keybProcessEnter()
{
    unsigned char* videoBufferShift = (unsigned char*)VIDEO_BUFFER_ADDRESS + 2 * (VIDEO_WIDTH * currentLine + currentColumn);
    videoBufferShift[0] = currentColumn = 0;
    dispShiftLines();
    dispSetCursor();
    cmdExecuteCommand();
}

void dispSetCursor()
{
    unsigned char* videoBufferShift = (unsigned char*)VIDEO_BUFFER_ADDRESS + 2 * (VIDEO_WIDTH * currentLine + currentColumn);
    videoBufferShift[0] = ' ';

    unsigned short new_pos = (currentLine * VIDEO_WIDTH) + currentColumn;
    outb(CURSOR_PORT, 0x0F);
    outb(CURSOR_PORT + 1, (unsigned char)(new_pos & 0xFF));
    outb(CURSOR_PORT, 0x0E);
    outb(CURSOR_PORT + 1, (unsigned char)((new_pos >> 8) & 0xFF));
}

void dispPutLine(unsigned char *outputLine)
{
    unsigned char *videoBufferShift = (unsigned char *)VIDEO_BUFFER_ADDRESS + 2 * VIDEO_WIDTH * currentLine;
    while (*outputLine)
    {
        videoBufferShift[0] = *outputLine;
        videoBufferShift += 2;
        outputLine++;
    }
    currentColumn = 0;
    dispShiftLines();
    dispSetCursor();
}

void dispPutSymbol(const unsigned char outputSymbol)
{
    if (currentColumn == 40)
        return;
    unsigned char *videoBufferShift = (unsigned char *)VIDEO_BUFFER_ADDRESS + 2 * (VIDEO_WIDTH * currentLine + currentColumn);
    videoBufferShift[0] = outputSymbol;
    currentColumn++;
    dispSetCursor();
}

void dispShiftLines()
{
    if (currentLine == 23)
    {
        unsigned char* videoBufferShift = (unsigned char*)VIDEO_BUFFER_ADDRESS;
        for (unsigned char i = 0; i < currentLine; i++, videoBufferShift += 2 * VIDEO_WIDTH)
            for (unsigned char j = 0; j < 2 * VIDEO_WIDTH; j += 2)
                videoBufferShift[j] = videoBufferShift[2 * VIDEO_WIDTH + j];
        for (unsigned char i = 0; i < 2 * VIDEO_WIDTH; i += 2)
            videoBufferShift[i] = 0;
    }
    else
        currentLine++;
}

void dispClearScreen()
{
    unsigned char* videoBufferShift = (unsigned char*)VIDEO_BUFFER_ADDRESS;
    for (unsigned short i = 0; i < 48 * VIDEO_WIDTH; i += 2)
        videoBufferShift[i] = 0;
    currentLine = currentColumn = 0;
    dispSetCursor();
}

void dispInitializeColour()
{
    unsigned char currentColour = 0;
    switch (*(unsigned char*)COLOUR_CODE_ADDRESS)
    {
    case 0x01:
        currentColour = 0x04;
        break;
    case 0x02:
        currentColour = 0x02;
        break;
    case 0x03:
        currentColour = 0x01;
        break;
    case 0x04:
        currentColour = 0x0E;
        break;
    case 0x06:
        currentColour = 0x08;
        break;
    default:
        currentColour = 0x07;
        break;
    }
    unsigned char* videoBufferShift = (unsigned char*)VIDEO_BUFFER_ADDRESS;
    for (unsigned short i = 1; i < 48 * VIDEO_WIDTH; i += 2)
        videoBufferShift[i] = currentColour;
}

int spConvertStringToNumberMOD(const unsigned char* numberString, const unsigned char convertLimit, short* pModNumber)
{
    *pModNumber = (short)numberString[convertLimit - 1] - 48;
    if (convertLimit > 1)
        *pModNumber += 10 * ((short)numberString[convertLimit - 2] - 48);
    int actionResult = 0;
    for (unsigned char i = 0; i < convertLimit - 2 && actionResult >= 0; i++)
        actionResult = 10 * actionResult + ((int)numberString[i] - 48);
    return actionResult;
}

int spConvertStringToNumberSize32(const unsigned char*numberString, const unsigned char convertLimit)
{
    int actionResult = 0;
    for (unsigned char i = 0; i < convertLimit && actionResult >= 0; i++)
        actionResult = 10 * actionResult + ((int)numberString[i] - 48);
    return actionResult;
}

int spConvertStringToNumberNS(const unsigned char* numberString, const unsigned char convertLimit, const unsigned char numeralSystem)
{
    int actionResult = 0;
    for (unsigned char i = 0, j = 0; i < convertLimit && actionResult >= 0; i++, j = 0)
    {
        while (j < numeralSystem && numberString[i] != CONVERT_APLPHABET[j++]);
        if (numberString[i] != CONVERT_APLPHABET[--j])
            return ERROR_INVALID_NUMERAL_SYSTEM;
        actionResult = numeralSystem * actionResult + j;
    }
    return actionResult;
}

error spCheckSupportedSymbol(const unsigned char supportedSymbol, const unsigned char lowerBorder, const unsigned char higherBorder)
{
    for (unsigned char i = lowerBorder; i <= higherBorder; i++)
        if (supportedSymbol == CONVERT_APLPHABET[i])
            return ERROR_SUCCESS;
    return ERROR_INVALID_SYMBOL;
}

error spCompareStringsLimited(const unsigned char *firstString, const unsigned char *secondString, const unsigned char comparisonLimit)
{
    for (unsigned char i = 0; i < comparisonLimit; i++)
        if (firstString[i] != secondString[i])
            return ERROR_INVALID_COMMAND;
    return ERROR_SUCCESS;
}

void cmdClearScreen()
{
    dispClearScreen();
}

void cmdShutDown()
{
    __asm
    {
        push dx
        mov dx, 0x604
        mov ax, 0x2000
        out dx, ax
        pop dx
    }
}

void cmdReboot()
{
    __asm
    {
        mov dx, 0xCF9
        mov al, 0xFF
        out dx, al
    }
}

void cmdShowInfo()
{
    dispPutLine((unsigned char*)"Bezborodov Pavel, 4851004/90002, IKiZI, SPbSTU, 15.02.2021");
    dispPutLine((unsigned char*)"Microsoft C compiler | YASM, AT&T");
    dispPutLine((unsigned char*)"Selected console colour is:");
    switch (*(unsigned char*)COLOUR_CODE_ADDRESS)
    {
    case 0x01:
        dispPutLine((unsigned char*)"Red");
        break;
    case 0x02:
        dispPutLine((unsigned char*)"Green");
        break;
    case 0x03:
        dispPutLine((unsigned char*)"Blue");
        break;
    case 0x04:
        dispPutLine((unsigned char*)"Yellow");
        break;
    case 0x06:
        dispPutLine((unsigned char*)"Gray");
        break;
    default:
        dispPutLine((unsigned char*)"White");
        break;
    }
}

error cmdShowTime(unsigned char *baseShift, const unsigned short firstYear)
{
    if (*baseShift == '\0')
        return ERROR_INVALID_ARGUMENT;

    unsigned short distributedTime[6] = { 1, 1, firstYear, 0, 0, 0 };
    unsigned char* newShift = baseShift;
    error actionResult = ERROR_SUCCESS;

    do
        actionResult = spCheckSupportedSymbol(*newShift++, NUMBERS_START, NUMBERS_END);
    while (actionResult == ERROR_SUCCESS);

    if (*(newShift - 1) != '\0')
        return ERROR_INVALID_SYMBOL;

    if (firstYear == 1601 && newShift - (baseShift + 1) <= 7)
        goto PRINT;

    short timeNumberMod = 0;
    int timeNumber = spConvertStringToNumberMOD(baseShift, firstYear == 1601 ? newShift - (baseShift + 1) - 7 : newShift - (baseShift + 1), &timeNumberMod);

    if (timeNumber < 0 || (firstYear != 1601 && (timeNumber > 21474836 || (timeNumber == 21474836 && timeNumberMod > 47))))
        return ERROR_OVERFLOW;

    if (firstYear == 1601 && (timeNumber > 157469184 || timeNumber == 157469184 && timeNumberMod >= 0))
        return ERROR_OUT_OF_FORMAT_DATA;

    for (; timeNumber > 0; distributedTime[2]++)
    {
        unsigned int yearSeconds = (distributedTime[2] % 4 == 0 && distributedTime[2] % 100 != 0) || (distributedTime[2] % 400 == 0) ? 316224 : 315360;
        if (timeNumber < yearSeconds)
            break;
        timeNumber -= yearSeconds;
    }

    if (!timeNumber && !timeNumberMod)
        goto PRINT;

    const int monthsSeconds[12] = { 26784, (distributedTime[2] % 4 == 0 && distributedTime[2] % 100 != 0) || (distributedTime[2] % 400 == 0) ? 25056 : 24192, 26784,
                             25920, 26784, 25920, 26784, 26784, 25920, 26784, 25920, 26784 };

    for (unsigned char i = 0; i < 12 && timeNumber > 0; i++, distributedTime[1]++)
    {
        if (timeNumber < monthsSeconds[i])
            break;
        timeNumber -= monthsSeconds[i];
    }

    if (!timeNumber && !timeNumberMod)
        goto PRINT;

    distributedTime[0] += timeNumber / 864;
    timeNumber %= 864;
    timeNumber = 100 * timeNumber + timeNumberMod;

    if (!timeNumber && !timeNumberMod)
        goto PRINT;

    for (unsigned short i = 3, divideNumber = 3600; timeNumber; divideNumber /= 60)
    {
        distributedTime[i++] += timeNumber / divideNumber;
        timeNumber %= divideNumber;
    }

PRINT:;

    const unsigned char stringTemplateShifts[6] = { 0, 3, 6, 11, 14, 17 };

    for (unsigned char i = 0; i < 6; i++)
        for (unsigned char j = 0, convertLimit = i == 2 ? 4 : 2; j < convertLimit; j++)
        {
            timeStringTemplate[stringTemplateShifts[i] + convertLimit - (j + 1)] = (unsigned char)(distributedTime[i] % 10 + 48);
            distributedTime[i] /= 10;
        }

    dispPutLine(timeStringTemplate);

    for (unsigned char i = 0; i < 6; i++)
        for (unsigned char j = 0, convertLimit = i == 2 ? 4 : 2; j < convertLimit; j++)
            timeStringTemplate[stringTemplateShifts[i] + j] = 48;

    return ERROR_SUCCESS;
}

error cmdConvertNumber(unsigned char* baseShift)
{
    if (*baseShift == '\0')
        return ERROR_INVALID_ARGUMENT;

    unsigned char* numberShifts[4];
    numberShifts[0] = baseShift;

    int actionResult = ERROR_SUCCESS;

    for (unsigned char i = 1; i < 4; i++)
    {
        numberShifts[i] = numberShifts[i - 1];
        if (i > 1)
            do
                actionResult = spCheckSupportedSymbol(*numberShifts[i]++, NUMBERS_START, NUMBERS_END);
        while (actionResult == ERROR_SUCCESS);
        else
            do
                actionResult = spCheckSupportedSymbol(*numberShifts[i]++, NUMBERS_START, ALPHABET_END);
        while (actionResult == ERROR_SUCCESS);
        if ((*(numberShifts[i] - 1) != ' ' && i != 3) || (i == 3 && *(numberShifts[i] - 1) != '\0'))
            return ERROR_INVALID_ARGUMENT;
    }

    unsigned char baseNumeralSystem = spConvertStringToNumberSize32(numberShifts[1], numberShifts[2] - (numberShifts[1] + 1));
    unsigned char newNumeralSystem = spConvertStringToNumberSize32(numberShifts[2], numberShifts[3] - (numberShifts[2] + 1));

    if (baseNumeralSystem < 2 || baseNumeralSystem > 36 || newNumeralSystem < 2 || newNumeralSystem > 36)
        return ERROR_INVALID_NUMERAL_SYSTEM;

    actionResult = spConvertStringToNumberNS(numberShifts[0], numberShifts[1] - (numberShifts[0] + 1), baseNumeralSystem);

    if (actionResult < 0)
        return actionResult == ERROR_INVALID_NUMERAL_SYSTEM ? actionResult : ERROR_OVERFLOW;

    int bufferConvertedNumber = actionResult;
    unsigned char digitCount = 0;
    while (bufferConvertedNumber /= newNumeralSystem)
        digitCount++;
    bufferConvertedNumber = actionResult;

    unsigned char stringNumber[] = { "\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" };

    for (unsigned char i = 0; i <= digitCount; i++)
    {
        stringNumber[digitCount - i] = CONVERT_APLPHABET[bufferConvertedNumber % newNumeralSystem];
        bufferConvertedNumber /= newNumeralSystem;
    }

    dispPutLine(stringNumber);

    return ERROR_SUCCESS;
}

void cmdPrintError(error actionResult)
{
    switch (actionResult)
    {
    case ERROR_OVERFLOW:
        dispPutLine((unsigned char*)"Error: Integer overflow");
        break;
    case ERROR_INVALID_SYMBOL:
        dispPutLine((unsigned char*)"Error: Invalid argument symbol");
        break;
    case ERROR_INVALID_COMMAND:
        dispPutLine((unsigned char*)"Error: Invalid command");
        break;
    case ERROR_INVALID_NUMERAL_SYSTEM:
        dispPutLine((unsigned char*)"Error: Invalid numeral system");
        break;
    case ERROR_OUT_OF_FORMAT_DATA:
        dispPutLine((unsigned char*)"Error: Data is out of format. Max supported time is 31.12.2099 23:59:59");
        break;
    case ERROR_INVALID_ARGUMENT:
        dispPutLine((unsigned char*)"Error: Invalid command argument");
        break;
    default:
        break;
    }
}

void cmdExecuteCommand()
{
    unsigned char *videoBufferShift = (unsigned char *)VIDEO_BUFFER_ADDRESS + 2 * VIDEO_WIDTH * (currentLine - 1);
    unsigned char commandLine[] = { "\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" };
    for (unsigned char i = 0, j = 0; videoBufferShift[i] != '\0'; i += 2)
        commandLine[j++] = videoBufferShift[i];

    error actionResult = ERROR_SUCCESS;

    switch (*videoBufferShift)
    {
    case 'c':
        actionResult = spCompareStringsLimited(commandLine, (unsigned char*)"clear", 6);
        if (actionResult == ERROR_SUCCESS)
            cmdClearScreen();
        break;
    case 's':
        actionResult = spCompareStringsLimited(commandLine, (unsigned char*)"shutdown", 9);
        if (actionResult == ERROR_SUCCESS)
            cmdShutDown();
        break;
    case 'r':
        actionResult = spCompareStringsLimited(commandLine, (unsigned char*)"reboot", 7);
        if (actionResult == ERROR_SUCCESS)
            cmdReboot();
    case 'i':
        actionResult = spCompareStringsLimited(commandLine, (unsigned char*)"info", 5);
        if (actionResult == ERROR_SUCCESS)
            cmdShowInfo();
        break;
    case 'p':
        actionResult = spCompareStringsLimited(commandLine, (unsigned char*)"posixtime ", 10);
        if (actionResult == ERROR_SUCCESS)
            actionResult = cmdShowTime(commandLine + 10, 1970);
        break;
    case 'w':
        actionResult = spCompareStringsLimited(commandLine, (unsigned char*)"wintime ", 8);
        if (actionResult == ERROR_SUCCESS)
            actionResult = cmdShowTime(commandLine + 8, 1601);
        break;
    case 'n':
        actionResult = spCompareStringsLimited(commandLine, (unsigned char*)"nsconv ", 7);
        if (actionResult == ERROR_SUCCESS)
            actionResult = cmdConvertNumber(commandLine + 7);
        break;
    default:
        actionResult = ERROR_INVALID_COMMAND;
        break;
    }

    if (actionResult != ERROR_SUCCESS)
        cmdPrintError(actionResult);
}

extern "C" int kmain()
{
    dispInitializeColour();
    dispClearScreen();
    dispPutLine((unsigned char*)"Welcome to ConvertOS!");
    intrInitialize();
    intrStart();
    intrEnable();
    keybInitialize();
    while (1)
        __asm hlt;
    return 0;
}
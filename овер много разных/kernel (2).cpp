__asm("jmp kmain");

#define VIDEO_BUF_PTR (0xb8000)


void print_string(int color, const char* ptr, unsigned int strnum)
{
	unsigned char* video_buf = (unsigned char*)VIDEO_BUF_PTR;
	video_buf += 80 * 2 * strnum;
	while (*ptr)
	{
		video_buf[0] = (unsigned char)*ptr;
		video_buf[1] = color;
		video_buf += 2;
		ptr++;

	}
}


extern "C" int kmain()
{
    const char* hello = "Welcome to CalcOS! (gcc edition/AT&T syntax)";
    print_string(0x07, hello, 0);

    while(1)
    {
        asm("hlt");
    }

    return 0;
}
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

int threads = 0, num = 0;		     //Количество потоков и раскладываемое число
volatile unsigned decompCount = 0;   //Количество разложений
volatile int tmpNum = 1;
HANDLE sem;							 //Семафор
CRITICAL_SECTION cs;				 //Критическая секция

void recF(int num, int currentNum, int ltS) {
	if (ltS <= 0 || currentNum < 0) return;
	if (currentNum == num) {
		EnterCriticalSection(&cs);
		decompCount++;
		LeaveCriticalSection(&cs);
		return;
	}
	int i = ltS;
	while (i < num){
		if (currentNum + i <= num) recF(num, currentNum + i, i);
		else return; 
		i++;
	}
}

DWORD WINAPI thread_entry(void* param) {
	int idx = (int)param;
	long prevV; 
	if (idx > num ) return 0;
	else if (threads > num) recF(num, idx, idx);
	else {
		WaitForSingleObject(sem, INFINITE);
		int i = 0;
		while (i < num / threads) {
			recF(num, tmpNum, tmpNum);
			tmpNum++;
			i++;
		}
		if (idx < num % threads) {
			recF(num, tmpNum, tmpNum);
			tmpNum++;
			ReleaseSemaphore(sem, 1, &prevV);
		}
		else ReleaseSemaphore(sem, 1, &prevV);
	}

	return 0;
}

int main() {
	FILE* file = fopen("input.txt", "r");
	fscanf(file, "%d", &threads);
	fscanf(file, "%d", &num);
	fclose(file);

	InitializeCriticalSection(&cs);
	sem = CreateSemaphore(0, 1, threads, 0);
	HANDLE* arrayofThreads = (HANDLE*)malloc(sizeof(HANDLE) * threads);

	for (int i = 0; i < threads; i++) arrayofThreads[i] = CreateThread(0, 0, thread_entry, (char*)0 + i, 0, 0); //Создание потоков и нахождение всех разложений 
	
	DWORD begin = GetTickCount();
	int j = 0;
	while (j < threads){             
		WaitForSingleObject(arrayofThreads[j], INFINITE);
		CloseHandle(arrayofThreads[j]);
		j++;
	}
	int decompTime = GetTickCount() - begin;  // Время, требующееся для нахождения всех разложений

	free(arrayofThreads);       //Освобождение памяти, семафора и критической секции
	CloseHandle(sem);
	DeleteCriticalSection(&cs);

	file = fopen("output.txt", "w");                          //Запись в файл output.txt исходных данных и количества разложений
	decompCount--;
	fprintf(file, "%d\n%d\n%u", threads, num, decompCount);
	fclose(file);

	file = fopen("time.txt", "w");                            //Запись в файл time.txt количества времени, потребововшегося для нахождения всех разложений
	fprintf(file, "%d", decompTime); 
	fclose(file);

	return 0;
}
#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <cstdint>
#include <cstring>
#include <vector>
#include <stdio.h>
#include <pthread.h>

#define THREAD_MAX_COUNT 64

using namespace std;

struct MERGE_SHIFT // Структура с указателем на начало блока для сортировки и\
его правой границей
{
	int32_t *sortShift;
	uint32_t sortSize;
};

vector<struct MERGE_SHIFT> mergeStack; // Стек границ

uint32_t POOL_SIZE = 0;					// Число потоков
uint32_t ARRAY_SIZE = 0;				// Размер массива
volatile uint32_t currentStackElem = 0; // Текущий последний элемент стека\
для определения уровня сортировки
pthread_mutex_t synchMutexAccess;		// Мьютекс доступа к стеку
pthread_mutex_t synchMutexQueue;		// Мьютекс очереди на уровень

int32_t *sortArray = NULL;				 // Сортируемый массив
pthread_t execThreads[THREAD_MAX_COUNT]; // Доступные для выполнения потоки

uint64_t srvGetTick(void);				   // Получить текущее время
void srvInitialize(void);				   // Инициализация потоков и элементов синхронизации
void srvDeinitialize(void);				   // Деинициализация потоков и элементов синхронизации, \
освобождение памяти
void algDefineMerges(int32_t *, uint32_t); // Определение диапазонов и занесение \
их на стек
void *algThreadExecution(void *);
void algMergeSort(int32_t *, uint32_t, bool);
void srvQuickSort(uint32_t, uint32_t);
uint32_t srvPartition(uint32_t, uint32_t);
int main(void);

uint64_t srvGetTick(void)
{
	struct timespec ts;
	uint64_t theTick = 0U;
	clock_gettime(CLOCK_REALTIME, &ts);
	theTick = ts.tv_nsec / 1000000;
	theTick += ts.tv_sec * 1000;
	return theTick;
}

void srvInitialize(void)
{
	pthread_mutex_init(&synchMutexAccess, 0);
	pthread_mutex_unlock(&synchMutexAccess);
	pthread_mutex_init(&synchMutexQueue, 0);
	pthread_mutex_unlock(&synchMutexQueue);

	memset(&execThreads, 0, sizeof(execThreads));
	for (uint8_t i = 0; i < POOL_SIZE; i++)
	{
		pthread_create(&execThreads[i], 0, algThreadExecution, 0);
	}
}

void srvDeinitialize(void)
{
	pthread_mutex_destroy(&synchMutexAccess);
	pthread_mutex_destroy(&synchMutexQueue);

	for (uint8_t i = 0; i < POOL_SIZE; i++)
	{
		pthread_join(execThreads[i], 0);
	}
}

void algDefineMerges(int32_t *sortArray, uint32_t sortSize)
{
	if (sortSize <= 1)
	{
		return;
	}

	uint32_t leftSize = sortSize / 2;
	uint32_t rightSize = sortSize - leftSize;

	if (sortSize > 512)
	{
		struct MERGE_SHIFT mergeStackElem = {sortArray, sortSize};
		mergeStack.push_back(mergeStackElem);
		algDefineMerges(sortArray + leftSize, rightSize);
		algDefineMerges(sortArray, leftSize);
	}
	else
	{
		algMergeSort(sortArray, sortSize, true);
	}
}

void *algThreadExecution(void *processParameter)
{
	while (true)
	{
		pthread_mutex_lock(&synchMutexQueue);

		if (mergeStack.size() < currentStackElem)
		{
			pthread_mutex_unlock(&synchMutexQueue);
			return 0;
		}
		struct MERGE_SHIFT mergeStackElem = mergeStack[currentStackElem--];
		while (mergeStack.back().sortSize != mergeStackElem.sortSize)
			;

		pthread_mutex_unlock(&synchMutexQueue);

		algMergeSort(mergeStackElem.sortShift, mergeStackElem.sortSize, false);

		pthread_mutex_lock(&synchMutexAccess);
		mergeStack.pop_back();
		pthread_mutex_unlock(&synchMutexAccess);
	}
}

void algMergeSort(int32_t *sortArray, uint32_t sortSize, bool isSmallSize)
{
	if (sortSize <= 1)
	{
		return;
	}

	const uint32_t leftSize = sortSize / 2;
	const uint32_t rightSize = sortSize - leftSize;

	if (isSmallSize)
	{
		algMergeSort(sortArray + leftSize, rightSize, isSmallSize);
		algMergeSort(sortArray, leftSize, isSmallSize);
	}

	uint32_t leftIndex = 0;
	uint32_t rightIndex = leftSize;
	uint32_t currentIndex = 0;
	int32_t *supportArray = new int32_t[sortSize];

	while (leftIndex < leftSize || rightIndex < sortSize)
	{
		if (sortArray[leftIndex] < sortArray[rightIndex])
		{
			supportArray[currentIndex++] = move(sortArray[leftIndex]);
			leftIndex++;
		}
		else
		{
			supportArray[currentIndex++] = move(sortArray[rightIndex]);
			rightIndex++;
		}

		if (leftIndex == leftSize)
		{
			copy(make_move_iterator(&sortArray[rightIndex]), make_move_iterator(&sortArray[sortSize]), &supportArray[currentIndex]);
			break;
		}
		if (rightIndex == sortSize)
		{
			copy(make_move_iterator(&sortArray[leftIndex]), make_move_iterator(&sortArray[leftSize]), &supportArray[currentIndex]);
			break;
		}
	}

	copy(make_move_iterator(supportArray), make_move_iterator(&supportArray[sortSize]), sortArray);
	delete[] supportArray;
}

void srvQuickSort(uint32_t lowBorder, uint32_t highBorder)
{
	if (lowBorder >= highBorder)
	{
		return;
	}

	uint32_t middleBorder = srvPartition(lowBorder, highBorder);
	srvQuickSort(middleBorder + 1, highBorder);
	srvQuickSort(lowBorder, middleBorder);
}

uint32_t srvPartition(uint32_t lowBorder, uint32_t highBorder)
{
	int32_t cmpNumber = mergeStack[lowBorder].sortSize;
	uint32_t lowIndex = lowBorder - 1;
	uint32_t highIndex = highBorder + 1;

	while (true)
	{
		while (++lowIndex < highBorder && mergeStack[lowIndex].sortSize > cmpNumber)
			;
		while (--highIndex > lowBorder && mergeStack[highIndex].sortSize < cmpNumber)
			;

		if (lowIndex >= highIndex)
		{
			return highIndex;
		}

		struct MERGE_SHIFT tempElem = mergeStack[lowIndex];
		mergeStack[lowIndex] = mergeStack[highIndex];
		mergeStack[highIndex] = tempElem;
	}
}

int main(void)
{
	FILE *inputFile = fopen("input.txt", "r");
	fscanf(inputFile, "%u%u", &POOL_SIZE, &ARRAY_SIZE);
	sortArray = new int32_t[ARRAY_SIZE];
	if (ARRAY_SIZE % 5 == 0)
	{
		for (uint32_t i = 0; i < ARRAY_SIZE; i += 5)
		{
			fscanf(inputFile, "%d%d%d%d%d", sortArray + i, sortArray + i + 1, sortArray + i + 2, sortArray + i + 3, sortArray + i + 4);
		}
	}
	else
	{
		for (uint32_t i = 0; i < ARRAY_SIZE; i++)
		{
			fscanf(inputFile, "%d", sortArray + i);
		}
	}
	fclose(inputFile);
	inputFile = NULL;

	uint64_t timeElapsed = 0;
	if (ARRAY_SIZE > 4096)
	{
		algDefineMerges(sortArray, ARRAY_SIZE);
		srvQuickSort(0, mergeStack.size() - 1);
		currentStackElem = mergeStack.size() - 1;

		srvInitialize();
		timeElapsed = srvGetTick();
		srvDeinitialize();
		timeElapsed = srvGetTick() - timeElapsed;
	}
	else
	{
		algMergeSort(sortArray, ARRAY_SIZE, true);
	}

	FILE *outputFile = fopen("output.txt", "w");
	fprintf(outputFile, "%u\n%u\n", POOL_SIZE, ARRAY_SIZE);
	if (ARRAY_SIZE % 5 == 0)
	{
		for (uint32_t i = 0; i < ARRAY_SIZE; i += 5)
		{
			fprintf(outputFile, "%d %d %d %d %d ", sortArray[i], sortArray[i + 1], sortArray[i + 2], sortArray[i + 3], sortArray[i + 4]);
		}
	}
	else
	{
		for (uint32_t i = 0; i < ARRAY_SIZE; i++)
		{
			fprintf(outputFile, "%d ", sortArray[i]);
		}
	}
	fclose(outputFile);
	outputFile = NULL;
	delete[] sortArray;

	FILE *timeFile = fopen("time.txt", "w");
	fprintf(timeFile, "%lu", timeElapsed);
	fclose(timeFile);
	timeFile = NULL;

	return 0;
}
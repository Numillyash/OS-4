#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>
#include <pthread.h>

pthread_mutex_t threadMutex;

volatile unsigned char zoneCurrent = 0;
unsigned char threadCount = 0;
unsigned long sortSize = 0, zoneSize = 0;
signed long *sortArray = NULL;

void msortAction(unsigned long zoneStart, unsigned long borderCenter, unsigned long zoneEnd)
{
	unsigned long sizeLeft = borderCenter - zoneStart + 1, sizeRight = zoneEnd - borderCenter;
	signed long* sortArrayLeft = new signed long[sizeLeft], * sortArrayRight = new signed long[sizeRight];

	for (unsigned long i = 0; i < sizeLeft; i++)
		sortArrayLeft[i] = sortArray[zoneStart + i];
	for (unsigned long j = 0; j < sizeRight; j++)
		sortArrayRight[j] = sortArray[borderCenter + 1 + j];

	unsigned long i = 0, j = 0, k = zoneStart;
	for (; i < sizeLeft && j < sizeRight; k++)
		if (sortArrayLeft[i] <= sortArrayRight[j])
			sortArray[k] = sortArrayLeft[i++];
		else
			sortArray[k] = sortArrayRight[j++];

	for (; i < sizeLeft; k++, i++)
		sortArray[k] = sortArrayLeft[i];
	for (; j < sizeRight; k++, j++)
		sortArray[k] = sortArrayRight[j];

	delete[] sortArrayLeft; 
	delete[] sortArrayRight;
	sortArrayRight = NULL;
	sortArrayLeft = NULL;
}

void msortSelection(unsigned long zoneStart, unsigned long zoneEnd)
{
	if (zoneStart >= zoneEnd)
		return;
	unsigned long borderCenter = (zoneStart + zoneEnd) / 2;
	msortSelection(zoneStart, borderCenter);
	msortSelection(borderCenter + 1, zoneEnd);
	msortAction(zoneStart, borderCenter, zoneEnd);
}

void hsortAction(signed long* sortArray, unsigned long heapRoot, unsigned long heapBottom)
{
	signed long heapMax;
	bool heapDone = false;
	while ((heapRoot * 2 <= heapBottom) && (!heapDone)) 
	{
		if (heapRoot * 2 == heapBottom)
		heapMax = heapRoot * 2;
		else if (sortArray[heapRoot * 2] > sortArray[heapRoot * 2 + 1])
		heapMax = heapRoot * 2;
		else
		heapMax = heapRoot * 2 + 1;

		if (sortArray[heapRoot] < sortArray[heapMax]) 
		{
		signed long swapElement = sortArray[heapRoot];
		sortArray[heapRoot] = sortArray[heapMax];
		sortArray[heapMax] = swapElement;
		heapRoot = heapMax;
		}
		else
		heapDone = true;
	}
}

void hsortSelection(signed long* sortArray, unsigned long sortSize) 
{
	for (unsigned long i = (sortSize / 2); i < 0xFFFFFFFF; i--)
		hsortAction(sortArray, i, sortSize - 1);
	for (unsigned long i = sortSize - 1; i > 0; i--)
	{
		signed long swapElement = sortArray[0];
		sortArray[0] = sortArray[i];
		sortArray[i] = swapElement;
		hsortAction(sortArray, 0, i - 1);
	}
}

void* myThreadFunction(void* emptyParameter)
{
	pthread_mutex_lock(&threadMutex);
	unsigned char numberThread = zoneCurrent++;
	pthread_mutex_unlock(&threadMutex);
	unsigned long zoneStart = zoneSize * numberThread, zoneEnd = zoneStart + zoneSize;
	if (zoneEnd > sortSize)
		zoneEnd = sortSize;

	hsortSelection(sortArray + zoneStart, zoneEnd - zoneStart);

	return 0;
}

bool isSorted(void)
{
	for (unsigned long i = 1; i < sortSize; i++)
		if (sortArray[i - 1] > sortArray[i])
			return false;
	return true;
}

int main(void)
{
	FILE* outputFile = fopen("input.txt", "r");
	fscanf(outputFile, "%hhu%lu", &threadCount, &sortSize);
	sortArray = new signed long[sortSize];
	for (unsigned long i = 0; i < sortSize; i++)
		fscanf(outputFile, "%ld", &sortArray[i]);
	fclose(outputFile);
	outputFile = NULL;

	outputFile = fopen("output.txt", "w");
	fprintf(outputFile, "%hhu\n%lu\n", threadCount, sortSize);
	fclose(outputFile);
	outputFile = NULL;

	threadCount = sortSize > 50000 ? 64 : 1;
	zoneSize = sortSize / threadCount + 1;

	pthread_mutex_init(&threadMutex, 0);
	pthread_t threadArray[64];
	memset(&threadArray, 0, sizeof(threadArray));
	for (unsigned char i = 0; i < threadCount; i++)
		pthread_create(threadArray + i, 0, myThreadFunction, 0);
	time_t outputTime = time(NULL);
	for (unsigned char i = 0; i < threadCount; i++)
		pthread_join(*(threadArray + i), 0);
	outputTime = time(NULL) - outputTime;
	pthread_mutex_destroy(&threadMutex);
	msortSelection(0, sortSize - 1);

	outputFile = fopen("output.txt", "a");
	for (unsigned long i = 0; i < sortSize; i++)
		fprintf(outputFile, "%ld ", sortArray[i]);
	fclose(outputFile);
	outputFile = NULL;

	outputFile = fopen("time.txt", "w");
	fprintf(outputFile, "%lu", outputTime);
	fclose(outputFile);
	outputFile = NULL;

	printf("%s\n", isSorted() ? "Sorted!" : "Not sorted");

	delete[] sortArray;
	sortArray = NULL;

	return 0;
}
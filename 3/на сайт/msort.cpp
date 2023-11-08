#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <cstdint>
#include <windows.h>

using namespace std;

uint8_t threadCount = 0, threadNumber = 0, sortPool = 0;
uint32_t sortStep = 0, sortSize = 0;
int32_t* sortArray = NULL;
HANDLE sortThreads[64];
HANDLE sortMutex;

void PerformMerge(int32_t lowEnd, int32_t midEnd, int32_t highEnd)
{
	int32_t* leftSortArray = new int32_t[midEnd - lowEnd + 1];
	int32_t* rightSortArray = new int32_t[highEnd - midEnd];

	int32_t midlowEnd = midEnd - lowEnd + 1, midhighEnd = highEnd - midEnd, i, j;
	for (i = 0; i < midlowEnd; i++)
		leftSortArray[i] = sortArray[i + lowEnd];
	for (j = 0; j < midhighEnd; j++)
		rightSortArray[j] = sortArray[j + midEnd + 1];

	int32_t k = lowEnd;
	i = j = 0;
	while (i < midlowEnd && j < midhighEnd)
		if (leftSortArray[i] <= rightSortArray[j])
			sortArray[k++] = leftSortArray[i++];
		else
			sortArray[k++] = rightSortArray[j++];
	while (i < midlowEnd)
		sortArray[k++] = leftSortArray[i++];
	while (j < midhighEnd)
		sortArray[k++] = rightSortArray[j++];

	delete[] leftSortArray;
	delete[] rightSortArray;
}

void SplitMerges(int32_t lowEnd, int32_t highEnd)
{
	if (lowEnd >= highEnd)
		return;
	int32_t midEnd = lowEnd + (highEnd - lowEnd) / 2;
	SplitMerges(lowEnd, midEnd);
	SplitMerges(midEnd + 1, highEnd);
	PerformMerge(lowEnd, midEnd, highEnd);
}

DWORD WINAPI MergeWithThread(void* emptyParameter)
{
	WaitForSingleObject(sortMutex, INFINITE);
	int32_t currentNumber = threadNumber++;
	ReleaseMutex(sortMutex);
	int32_t startPosition = currentNumber * sortStep;
	int32_t endPosition = startPosition + sortStep;
	if (endPosition > sortSize)
		endPosition = sortSize;
	SplitMerges(startPosition, endPosition - 1);
	return 0;
}

int main(void)
{
	FILE* operationFile = fopen("input.txt", "r");
	fscanf(operationFile, "%d%d", &threadCount, &sortSize);
	sortArray = new int32_t[sortSize];
	for (uint32_t i = 0; i < sortSize; i++)
		fscanf(operationFile, "%d", sortArray + i);
	fclose(operationFile);
	operationFile = NULL;

	sortPool = 1;
	for (uint32_t lowerDeg = 1; lowerDeg <= threadCount; lowerDeg <<= 1)
		sortPool = lowerDeg;
	sortStep = sortSize / sortPool + 1;

	int32_t executionTime = GetTickCount();
	sortMutex = CreateMutex(NULL, FALSE, NULL);
	memset(&sortThreads, 0, sizeof(sortThreads));
	for (uint8_t i = 0; i < sortPool; i++)
		sortThreads[i] = CreateThread(0, 0, MergeWithThread, 0, 0, 0);
	WaitForMultipleObjects(sortPool, sortThreads, TRUE, 1000);
	CloseHandle(sortMutex);
	SplitMerges(0, sortSize - 1);
	executionTime = GetTickCount() - executionTime;

	operationFile = fopen("output.txt", "w");
	fprintf(operationFile, "%d\n%d\n", threadCount, sortSize);
	for (uint32_t i = 0; i < sortSize; i++)
		fprintf(operationFile, "%d ", sortArray[i]);
	fclose(operationFile);
	operationFile = NULL;

	operationFile = fopen("time.txt", "w");
	fprintf(operationFile, "%d", executionTime);
	fclose(operationFile);
	operationFile = NULL;

	delete[] sortArray;
	return 0;
}
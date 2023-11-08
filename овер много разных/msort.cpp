#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

int threadsCounter = 0;
int N = 0, threads = 0;
int* arr, *arrRes, *arrtmp, tmpSize = 0;
HANDLE mutex;           //мутекс
HANDLE event;           //событие

void arrMerge(int* first, int* second, int first_size, int second_size, int* result) {
	int i = 0, j = 0, k = 0;
	for (; i < first_size && j < second_size;) {
		if (first[i] < second[j]) result[k++] = first[i++];
		else result[k++] = second[j++];
	}
	for (; i < first_size;) result[k++] = first[i++];
	for (; j < second_size;) result[k++] = second[j++];
}

// Процесс сортировки и слияния 
void merge(int *arr, int left, int mid, int right){
	int laCount = mid - left + 1; //Левая половина
	int raCount = right - mid;    //Правая половина

	//Вспомогательные подмассивы для сортировки
	int* lArray = (int*)malloc(sizeof(int) * laCount), * rArray = (int*)malloc(sizeof(int) * raCount);
	for (int i = 0; i < laCount; ++i) lArray[i] = arr[left + i];
	for (int j = 0; j < raCount; ++j) rArray[j] = arr[mid + 1 + j];

	int laIndex = 0, raIndex = 0; //Индексы подмассивов
	int maIndex = left; //Индекс основного массива

	//Слияние вспомогательных массивов в исходный
	while (laIndex < laCount && raIndex < raCount) {
		if (lArray[laIndex] <= rArray[raIndex]) {
			arr[maIndex] = lArray[laIndex];
			laIndex++;
		}
		else {
			arr[maIndex] = rArray[raIndex];
			raIndex++;
		}
		maIndex++;
	}
	
	//Копипование полученных массивов в исходный
	while (laIndex < laCount) {
		arr[maIndex] = lArray[laIndex];
		laIndex++;
		maIndex++;
	}
	
	while (raIndex < raCount) {
		arr[maIndex] = rArray[raIndex];
		raIndex++;
		maIndex++;
	}
	free(lArray);
	free(rArray);
}

//begin и end - крайние индексы подмассивов
void mergeSort(int *arr, int begin, int end){
	if (begin >= end) return; //Выход
	int mid = (begin + end) / 2;
	mergeSort(arr, begin, mid);
	mergeSort(arr, mid + 1, end);
	merge(arr, begin, mid, end);
}

DWORD WINAPI thread_entry(void* param) {
	int idx = (char*)param - (char*)0;	int length = N / threads;
	if(idx < threads - 1) mergeSort(arr, idx * length, ((idx * length) + length) - 1);
	else mergeSort(arr, idx * length, N - 1);
	WaitForSingleObject(mutex, INFINITE);

	int arrL = (idx < threads - 1) ? (length) : (N - length * idx);
	arrMerge(arrtmp, arr + (length * idx), tmpSize, arrL, arrRes);
	tmpSize += arrL;
	memcpy(arrtmp, arrRes, tmpSize * sizeof(int));

	threadsCounter++;
	if (threadsCounter == threads) SetEvent(event);
	ReleaseMutex(mutex);
	return 0;
}

int main(){
	//Инициализация переменных и считывание основных данных
	FILE* file = fopen("input.txt", "r");
	fscanf(file, "%d%d", &threads, &N);
	FILE* oFile = fopen("output.txt", "w");
	fprintf(oFile, "%d\n%d\n", threads, N);
	FILE* tFile = fopen("time.txt", "w");
	arr = (int*)malloc(sizeof(int) * N);
	arrRes = (int*)malloc(sizeof(int) * N);
	arrtmp = (int*)malloc(sizeof(int) * N);
	int tmp = 0;
	while (!feof(file)) {
		fscanf(file, "%d", arr + tmp);
		tmp++;
	}
	fclose(file);

	//Инициализация механизмов синхронизации и создание потоков 
	HANDLE* arrayofThreads = (HANDLE*)malloc(sizeof(HANDLE) * threads);
	mutex = CreateMutex(NULL, FALSE, NULL);
	event = CreateEvent(NULL, FALSE, FALSE, NULL);
	
	for (int i = 0; i < threads; i++) arrayofThreads[i] = CreateThread(0, 0, thread_entry, (void*)((char*)0 + i), 0, 0);
	DWORD begin = GetTickCount();
	WaitForSingleObject(event, INFINITE);
	DWORD decompTime = GetTickCount() - begin;

	//Получение результатов, вывод их в файлы.
	for (int i = 0; i < N; i++) fprintf(oFile, "%d ", arrtmp[i]);
	fprintf(tFile, "%d", decompTime);
	
	for (int i = 0; i < threads; i++) CloseHandle(arrayofThreads[i]);
	CloseHandle(mutex);
	CloseHandle(event);
	fclose(oFile);
	free(arr);
	free(arrtmp);
	free(arrRes);
	return 0;
}
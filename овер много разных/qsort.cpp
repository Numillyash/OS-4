#define _CRT_SECURE_NO_WARNINGS
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <string.h>

pthread_mutex_t mutex;
pthread_mutex_t tmpMutex;
pthread_cond_t cond;
pthread_t arrayofThreads[100];
int threads = 0, N = 0, threadsCounter = 0, tmpSize = 0;
int* arr, *arrtmp, *arrRes;
timespec start, end;

unsigned long to_ms(struct timespec* tm) { return ((unsigned long)tm->tv_sec * 1000 + (unsigned long)tm->tv_nsec / 1000000);}

void arrMerge(int* first, int* second, int first_size, int second_size, int* result) {
	int i = 0, j = 0, k = 0;
	for (; i < first_size && j < second_size;) {
		if (first[i] < second[j]) result[k++] = first[i++];
		else result[k++] = second[j++];
	}
	for (; i < first_size;) result[k++] = first[i++];
	for (; j < second_size;) result[k++] = second[j++];
}

void swap(int* a, int* b) {
	int t = *a;
	*a = *b;
	*b = t;
}

int partition(int *arr, int low, int high){
	int pivot = arr[high]; 
	int i = (low - 1); 

	for (int j = low; j <= high - 1; j++){
		if (arr[j] < pivot){
			i++; 
			swap(&arr[i], &arr[j]);
		}
	}
	swap(&arr[i + 1], &arr[high]);
	return (i + 1);
}

void qSort(int* arr, int low, int high) {
	if (low < high) {
		int pi = partition(arr, low, high);

		qSort(arr, low, pi - 1);
		qSort(arr, pi + 1, high);
	}
}


void* thread_entry(void* param) {
	int idx = (char*)param - (char*)0;	int length = N / threads;
	
	if (idx < threads - 1) qSort(arr, idx * length, ((idx * length) + length) - 1);
	else qSort(arr, idx * length, N - 1);
	pthread_mutex_lock(&mutex);
	//WaitForSingleObject(mutex, INFINITE);

	int arrL = (idx < threads - 1) ? (length) : (N - length * idx);
	arrMerge(arrtmp, arr + (length * idx), tmpSize, arrL, arrRes);
	tmpSize += arrL;
	memcpy(arrtmp, arrRes, tmpSize * sizeof(int));

	threadsCounter++;
	if (threadsCounter == threads) /*SetEvent(event);*/ pthread_cond_signal(&cond);
	pthread_mutex_unlock(&mutex);
	//ReleaseMutex(mutex);
}

int main() {
	//Инициализация переменных и считывание основных данных
	FILE* file = fopen("input.txt", "r");
	fscanf(file, "%d%d", &threads, &N);
	FILE* oFile = fopen("output.txt", "w");
	fprintf(oFile, "%d\n%d\n", threads, N);
	FILE* tFile = fopen("time.txt", "w");
	arr = (int*)malloc(sizeof(int) * N);
	pthread_mutex_init(&mutex, 0);
	pthread_cond_init(&cond, 0);
	unsigned long time = to_ms(&end) - to_ms(&start);

	pthread_mutex_init(&tmpMutex, 0);
	int tmp = 0;
	while (!feof(file)) {
		fscanf(file, "%d", arr + tmp);
		tmp++;
	}
	fclose(file);
	
	for (int i = 0; i < threads; i++) pthread_create(&arrayofThreads[i], 0, thread_entry, (void*)((char*)0 + i));
	pthread_mutex_lock(&tmpMutex);
	clock_gettime(CLOCK_REALTIME, &start);
	pthread_cond_wait(&cond, &tmpMutex);
	clock_gettime(CLOCK_REALTIME, &end);
	pthread_mutex_unlock(&tmpMutex);

	//Получение результатов, вывод их в файлы.
	for (int i = 0; i < N; i++) fprintf(oFile, "%d ", arrRes[i]);
	fprintf(tFile, "%d", time);

	pthread_mutex_destroy(&mutex);
	pthread_mutex_destroy(&tmpMutex);
	pthread_cond_destroy(&cond);
	fclose(oFile);
	fclose(tFile);
	free(arr);
	free(arrtmp);
	free(arrRes);
	return 0;
}
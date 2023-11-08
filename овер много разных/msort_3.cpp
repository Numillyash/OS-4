#define _CRT_SECURE_NO_WARNINGS

#include <cstring>
#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include <semaphore.h>
#define THREAD_MAX_COUNT 64

unsigned long thread_count;
unsigned long size;

int *array_ = NULL;
pthread_t threads[THREAD_MAX_COUNT];
pthread_mutex_t mtx;

unsigned char pool = 0;
unsigned long thread_div = 0;
int num = 0;

void *thread_merge_sort(void *);

void init(void)
{
	pthread_mutex_init(&mtx, 0);
	pthread_mutex_unlock(&mtx);

	memset(&threads, 0, sizeof(threads));
	for (unsigned char i = 0; i < pool; i++)
		pthread_create(&threads[i], 0, thread_merge_sort, 0);
}

void deinit(void)
{
	pthread_mutex_destroy(&mtx);

	for (unsigned char i = 0; i < pool; i++)
		pthread_join(threads[i], 0);
}

void merge(int32_t arr[], int l, int m, int r)
{
	int n1 = m - l + 1;
	int n2 = r - m;

	// Create temp arrays
	int *L = new int[n1];
	int *R = new int[n2];

	// Copy data to temp arrays L[] and R[]
	for (int i = 0; i < n1; i++)
		L[i] = arr[l + i];
	for (int j = 0; j < n2; j++)
		R[j] = arr[m + 1 + j];

	// Merge the temp arrays back into arr[l..r]

	// Initial index of first subarray
	int i = 0;

	// Initial index of second subarray
	int j = 0;

	// Initial index of merged subarray
	int k = l;

	while (i < n1 && j < n2)
	{
		if (L[i] <= R[j])
		{
			arr[k] = L[i];
			i++;
		}
		else
		{
			arr[k] = R[j];
			j++;
		}
		k++;
	}

	// Copy the remaining elements of
	// L[], if there are any
	while (i < n1)
	{
		arr[k] = L[i];
		i++;
		k++;
	}

	// Copy the remaining elements of
	// R[], if there are any
	while (j < n2)
	{
		arr[k] = R[j];
		j++;
		k++;
	}

	delete[] L;
	delete[] R;
}

// l is for left index and r is
// right index of the sub-array
// of arr to be sorted */
void mergeSort(int32_t arr[], int l, int r)
{
	if (l >= r)
		return;
	int m = l + (r - l) / 2;
	mergeSort(arr, l, m);
	mergeSort(arr, m + 1, r);
	merge(arr, l, m, r);
}

void extraMergeSort(int32_t arr[], int l, int r)
{
	if (l >= r)
		return;
	int m = l + (r - l) / 2;
	if (l - r >= thread_div)
	{
		extraMergeSort(arr, l, m);
		extraMergeSort(arr, m + 1, r);
	}
	merge(arr, l, m, r);
}

void *thread_merge_sort(void *arg)
{
	pthread_mutex_lock(&mtx);
	int nomer = num++;
	pthread_mutex_unlock(&mtx);
	int start = nomer * thread_div;
	int end = start + thread_div;
	if (end > size)
		end = size;

	mergeSort(array_, start, end - 1);
	return 0;
}

int main(void)
{
	FILE *file = fopen("input.txt", "r");
	fscanf(file, "%ld%ld", &thread_count, &size);
	array_ = new int[size];
	for (unsigned int i = 0; i < size; i++)
		fscanf(file, "%d", array_ + i);
	fclose(file);
	file = NULL;

	uint32_t power = 1;
	pool = 1;
	while (power <= thread_count)
	{
		pool = power;
		power <<= 1;
	}
	thread_div = size / pool + 1;

	unsigned long long time = clock();
	init();
	deinit();
	extraMergeSort(array_, 0, size - 1);
	time = (clock() - time) / (CLOCKS_PER_SEC / 1000);

	file = fopen("output.txt", "w");
	fprintf(file, "%ld\n%ld\n", thread_count, size);
	for (unsigned int i = 0; i < size; i++)
		fprintf(file, "%d ", array_[i]);
	fclose(file);
	file = fopen("time.txt", "w");
	fprintf(file, "%lld", time);
	fclose(file);
	file = NULL;

	delete[] array_;

	return 0;
}
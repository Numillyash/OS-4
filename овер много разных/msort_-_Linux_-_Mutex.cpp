#include <iostream>
#include <fstream>
#include <cstring>
#include <pthread.h>

using namespace std;

int thread_count;
int sz;
int pool;
int step;
int N;
int *arr = NULL;
pthread_t threads[64];
pthread_mutex_t M;

void *tms(void *);
void dm(int, int, int);
void sms(int, int);
void ems(int, int);

int main(void)
{
	fstream f1;
	f1.open("input.txt", istream::in);
	f1 >> thread_count;
	f1 >> sz;
	arr = new int[sz];
	for (int i = 0; i < sz; i++)
		f1 >> arr[i];
	f1.close();

	pool = 1;
	for (int lower = 1; lower <= thread_count; lower <<= 1)
		pool = lower;
	step = sz / pool + 1;

	unsigned long long tm = clock();
	pthread_mutex_init(&M, 0);
	memset(&threads, 0, sizeof(threads));
	for (int i = 0; i < pool; i++)
		pthread_create(&threads[i], 0, tms, 0);
	for (int i = 0; i < pool; i++)
		pthread_join(threads[i], 0);
	pthread_mutex_destroy(&M);
	ems(0, sz - 1);
	tm = (clock() - tm);

	fstream f2;
	f2.open("output.txt", ostream::out);
	f2 << thread_count << endl
	   << sz << endl;
	for (int i = 0; i < sz; i++)
		f2 << arr[i] << ' ';
	f2.close();
	fstream f3;
	f3.open("time.txt", ostream::out);
	f3 << 1000 * tm / CLOCKS_PER_SEC;
	f3.close();

	delete[] arr;

	return 0;
}

void dm(int low, int mid, int high)
{
	int *left = new int[mid - low + 1];
	int *right = new int[high - mid];

	int n1 = mid - low + 1, n2 = high - mid, i, j;

	for (i = 0; i < n1; i++)
		left[i] = arr[i + low];

	for (i = 0; i < n2; i++)
		right[i] = arr[i + mid + 1];

	int k = low;
	i = j = 0;

	while (i < n1 && j < n2)
		if (left[i] <= right[j])
			arr[k++] = left[i++];
		else
			arr[k++] = right[j++];

	while (i < n1)
		arr[k++] = left[i++];

	while (j < n2)
		arr[k++] = right[j++];
	delete[] left;
	delete[] right;
}

void sms(int l, int r)
{
	if (l >= r)
		return;
	int m = l + (r - l) / 2;
	sms(l, m);
	sms(m + 1, r);
	dm(l, m, r);
}

void ems(int le, int re)
{
	if (le >= re)
		return;
	int m = le + (re - le) / 2;
	//	if (re - le >= step)
	//	{
	ems(le, m);
	ems(m + 1, re);
	//	}
	dm(le, m, re);
}

void *tms(void *p)
{
	pthread_mutex_lock(&M);
	int n = N++;
	pthread_mutex_unlock(&M);
	int st = n * step;
	int en = st + step;
	if (en > sz)
		en = sz;
	sms(st, en - 1);
	return 0;
}
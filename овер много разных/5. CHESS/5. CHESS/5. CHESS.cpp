#define _CRT_SECURE_NO_WARNINGS
#include <Windows.h>
#include <stdio.h>

#include<time.h>

#include <list>

struct Task
{
	int x, y;
	int cnt_to_set;
};

int threads; // количество потоков
int n, l, k; // размер доски, сколько поставить коней, сколько коней уже стоит

bool** map; // доска с расставленными начальными к

CRITICAL_SECTION threads_cs;

std::list<Task*> queue;
CRITICAL_SECTION queue_cs;

int result = 0;
CRITICAL_SECTION result_cs;

HANDLE has_job,
result_is_in_processing;

void update_result(int val)
{
	EnterCriticalSection(&result_cs);
	result += val;
	LeaveCriticalSection(&result_cs);
}

int queue_size()
{
	int size = 0;
	EnterCriticalSection(&queue_cs);
	size = queue.size();
	LeaveCriticalSection(&queue_cs);
	return size;
}

void push_task(int x, int y, int cnt_to_set)
{
	Task* task = new Task;
	task->x = x;
	task->y = y;
	task->cnt_to_set = cnt_to_set;
	EnterCriticalSection(&queue_cs);
	queue.push_back(task);
	LeaveCriticalSection(&queue_cs);

	ReleaseSemaphore(has_job, 1, NULL);
}

Task pop_task()
{
	Task task = { 0, 0, 0 }, * pTask;
	EnterCriticalSection(&queue_cs);
	pTask = queue.front();
	queue.pop_front();
	LeaveCriticalSection(&queue_cs);

	task = *pTask;
	delete pTask;

	return task;
}

bool can_be_set(bool** map, int x, int y)
{
	int dxs[] = { 0, 0, 1, -1, 1, 1, -1, -1 };
	int dys[] = { 1, -1, 0, 0, 1, -1, 1, -1 };

	if (map[x][y]) return false;

	for (int i = 0; i < 8; i++)
	{
		int dx = dxs[i], dy = dys[i];

		for (int nx = x, ny = y; nx < n && ny < n && ny >= 0 && nx >= 0; nx += dx, ny += dy)
			if (map[nx][ny])
				return false;
	}
	return true;
}

int rec_check(bool** map, int cell, int cnt_to_set)
{
	if (cnt_to_set == 0)
		return 1;

	int res = 0;
	for (; cell < n * n; cell++)
		if (can_be_set(map, cell / n, cell % n))
		{
			map[cell / n][cell % n] = true;
			res += rec_check(map, cell + 1, cnt_to_set - 1);
			map[cell / n][cell % n] = false;
		}
	return res;
}

void exec_task(Task task)
{
	int x = task.x, y = task.y;
	int cnt_to_set = task.cnt_to_set;

	bool** curr_map = new bool* [n];
	for (int i = 0; i < n; i++)
	{
		curr_map[i] = new bool[n];
		memcpy(curr_map[i], map[i], n * sizeof(bool));
	}
	int res = 0;
	if (can_be_set(curr_map, x, y))
	{
		curr_map[x][y] = true;
		res = rec_check(curr_map, n * x + y, cnt_to_set - 1);
	}

	for (int i = 0; i < n; i++)
		delete[] curr_map[i];
	delete[] curr_map;

	update_result(res);
}

int working_threads = 0;

DWORD WINAPI thread_handler(void* params)
{
	while (1)
	{
		WaitForSingleObject(has_job, INFINITE);

		EnterCriticalSection(&threads_cs);
		working_threads++;
		LeaveCriticalSection(&threads_cs);


		Task task = pop_task();

		exec_task(task);

		int q_size = queue_size();

		EnterCriticalSection(&threads_cs);
		working_threads--;
		LeaveCriticalSection(&threads_cs);

		if (q_size == 0 && working_threads == 0)
		{
			ReleaseSemaphore(result_is_in_processing, 1, NULL);
		}
	}
}

int main()
{
	FILE* input = fopen("input.txt", "r");
	FILE* output = fopen("output.txt", "w");
	FILE* timeFile = fopen("time.txt", "w");

	if (!input || !output || !time)
		exit(-1);

	fscanf(input, "%d%d%d%d", &threads, &n, &l, &k);

	map = new bool* [n];
	for (int i = 0; i < n; i++)
	{
		map[i] = new bool[n];
		for (int j = 0; j < n; j++)
			map[i][j] = false;
	}
	for (int i = 0; i < k; i++)
	{
		int x, y;
		fscanf(input, "%d%d", &x, &y);
		map[x][y] = true;
	}

	has_job = CreateSemaphore(NULL, 0, LONG_MAX, NULL);
	result_is_in_processing = CreateSemaphore(NULL, 0, 1, NULL);

	InitializeCriticalSection(&queue_cs);
	InitializeCriticalSection(&result_cs);
	InitializeCriticalSection(&threads_cs);

	HANDLE* thread_handle = new HANDLE[threads];

	for (int i = 0; i < threads; i++)
	{
		thread_handle[i] = CreateThread(NULL, 0, thread_handler, NULL, NULL, NULL);
	}

	clock_t startTime = clock();

	for (int i = 0; i < n; i++)
		for (int j = 0; j < n; j++)
			push_task(i, j, l);

	WaitForSingleObject(result_is_in_processing, INFINITE);

	clock_t stopTime = clock();
	clock_t duration = stopTime - startTime;

	for (int i = 0; i < threads; i++)
	{
		CloseHandle(thread_handle[i]);
	}

	fprintf(output, "%d\n", result);
	fprintf(timeFile, "%d", duration * 1000 / CLOCKS_PER_SEC);

	delete[] thread_handle;

	_fcloseall();
}

#include <stdio.h>
#include <pthread.h>
#include <string.h>
#include <stdlib.h>
//#include <queue>

using namespace std;

int T, N, L, K, A;
pthread_t threads[64];
pthread_mutex_t M;
//queue<int> points;

void *tms(void *);
void dm(int, int, int);
void sms(int, int);
void ems(int, int);

int inp_arr[1000000];
volatile int Rear = 0;
volatile int Front = 0;

void enqueue(int insert_item)
{
	inp_arr[Rear++] = insert_item;
}

void dequeue()
{
	Front++;
}

void set_on_map(int **game_pool, int x, int y, int delta)
{
	for (int i = 0; i < N; i++)
	{
		game_pool[i][y] += delta;
		game_pool[x][i] += delta;
	}

	int X, Y;

	X = x + 2;
	Y = y + 1;
	if (X < N && Y < N && X >= 0 && Y >= 0)
		game_pool[X][Y] += delta;
	Y = y - 1;
	if (X < N && Y < N && X >= 0 && Y >= 0)
		game_pool[X][Y] += delta;

	X = x + 1;
	Y = y - 2;
	if (X < N && Y < N && X >= 0 && Y >= 0)
		game_pool[X][Y] += delta;
	Y = y + 2;
	if (X < N && Y < N && X >= 0 && Y >= 0)
		game_pool[X][Y] += delta;

	X = x - 1;
	Y = y + 2;
	if (X < N && Y < N && X >= 0 && Y >= 0)
		game_pool[X][Y] += delta;
	Y = y - 2;
	if (X < N && Y < N && X >= 0 && Y >= 0)
		game_pool[X][Y] += delta;

	X = x - 2;
	Y = y + 1;
	if (X < N && Y < N && X >= 0 && Y >= 0)
		game_pool[X][Y] += delta;
	Y = y - 1;
	if (X < N && Y < N && X >= 0 && Y >= 0)
		game_pool[X][Y] += delta;

	for (int i = x, j = y; i >= 0 && j >= 0 && i < N && j < N; i++, j++)
		game_pool[i][j] += delta;
	for (int i = x, j = y; i >= 0 && j >= 0 && i < N && j < N; i--, j++)
		game_pool[i][j] += delta;
	for (int i = x, j = y; i >= 0 && j >= 0 && i < N && j < N; i++, j--)
		game_pool[i][j] += delta;
	for (int i = x, j = y; i >= 0 && j >= 0 && i < N && j < N; i--, j--)
		game_pool[i][j] += delta;
}

void pathfinding(int **personal_array, int *count, int R, int C, int Set)
{
	if (Set == L)
	{
		(*count)++;
		return;
	}
	if (R >= N)
		return;
	for (int i = R; i < N; i++)
	{
		int j = 0;
		if (i == R)
			j = C;
		while (j < N)
		{
			if (personal_array[i][j] >= 0)
			{
				set_on_map(personal_array, i, j, -1);
				pathfinding(personal_array, count, i + 1, 0, Set + 1);
				set_on_map(personal_array, i, j, +1);
			}
			j++;
		}
	}
}

int main(void)
{
	A = 0;
	FILE *f1 = fopen("input.txt", "r");
	fscanf(f1, "%d%d%d%d", &T, &N, &L, &K);
	int **game_pool = (int **)calloc(N, sizeof(int *));
	for (int i = 0; i < N; i++)
		game_pool[i] = (int *)calloc(N, sizeof(int));
	for (int i = 0; i < K; i++)
	{
		int x, y;
		fscanf(f1, "%d%d", &x, &y);
		set_on_map(game_pool, x, y, -1);
	}
	fclose(f1);
	f1 = NULL;

	for (int i = 0; i < N; i++)
		for (int j = 0; j < N; j++)
			if (game_pool[i][j] >= 0)
			{
				enqueue(i);
				enqueue(j);
				//	points.push(i);
				//	points.push(j);
			}

	unsigned long long tm = clock();
	pthread_mutex_init(&M, 0);
	memset(&threads, 0, sizeof(threads));
	for (int i = 0; i < T; i++)
		pthread_create(&threads[i], 0, tms, game_pool);
	for (int i = 0; i < T; i++)
		pthread_join(threads[i], 0);
	pthread_mutex_destroy(&M);
	tm = (clock() - tm);

	f1 = fopen("output.txt", "w");
	fprintf(f1, "%d", A);
	fclose(f1);
	f1 = fopen("time.txt", "w");
	fprintf(f1, "%lld", 1000 * tm / CLOCKS_PER_SEC);
	fclose(f1);
	f1 = NULL;

	free(game_pool);

	return 0;
}

void *tms(void *p)
{
	int count = 0;
	int **true_array = (int **)p;
	int **personal_array = (int **)calloc(N, sizeof(int *));
	for (int i = 0; i < N; i++)
	{
		personal_array[i] = (int *)calloc(N, sizeof(N));
		for (int j = 0; j < N; j++)
			personal_array[i][j] = true_array[i][j];
	}

	while (true)
	{
		pthread_mutex_lock(&M);
		//if (points.size() == 0)
		if (Rear == Front)
		{
			A += count;
			pthread_mutex_unlock(&M);
			for (int i = 0; i < N; i++)
				free(personal_array[i]);
			free(personal_array);
			personal_array = NULL;
			return 0;
		}
		int R = inp_arr[Front];
		dequeue();
		int C = inp_arr[Front];
		dequeue();
		//		int R = points.front();
		//		points.pop();
		//		int C = points.front();
		//		points.pop();
		pthread_mutex_unlock(&M);
		set_on_map(personal_array, R, C, -1);
		pathfinding(personal_array, &count, R + 1, 0, 1);
		set_on_map(personal_array, R, C, +1);
	}
}
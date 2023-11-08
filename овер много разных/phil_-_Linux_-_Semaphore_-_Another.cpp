#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

using namespace std;

uint64_t GetTickCountMs()
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)(ts.tv_nsec / 1000000) + ((uint64_t)ts.tv_sec * 1000ull);
}

const unsigned char pcount = 5;

uint64_t timestart = GetTickCountMs();
uint64_t timeend = 0;
uint64_t timesleep = 0;

const unsigned char phil_iters[] = {1, 3, 5, 2, 4, 1, 3, 5, 2, 4};
pthread_t phil_threads[pcount];
sem_t phil_sems[pcount];

pthread_t slave_thread;

volatile unsigned char thread_num = 0;

void *slave_fun(void *threadParameter)
{
	for (unsigned char i = 0; i < pcount; i++)
		sem_wait(&phil_sems[i]);

	usleep(timesleep * 1000);

	for (unsigned char i = 0; GetTickCountMs() < timeend; i = (i + 1) % pcount)
	{
		sem_post(&phil_sems[i]);
		usleep(timesleep * 500);
		sem_wait(&phil_sems[i]);
	}

	for (unsigned char i = 0; i < pcount; i++)
		sem_post(&phil_sems[i]);
	return 0;
}

void *phil_fun(void *threadParameter)
{
	unsigned char num = thread_num++;

	while (true)
	{
		usleep(timesleep * 1000);
		sem_wait(&phil_sems[num]);
		if (GetTickCountMs() >= timeend)
		{
			sem_post(&phil_sems[num]);
			return 0;
		}

		printf("%lu:%u:T->E\n%lu:%u:T->E\n", GetTickCountMs() - timestart, phil_iters[2 * num], GetTickCountMs() - timestart, phil_iters[2 * num + 1]);
		usleep(timesleep * 1000);
		sem_post(&phil_sems[num]);
		printf("%lu:%u:E->T\n%lu:%u:E->T\n", GetTickCountMs() - timestart, phil_iters[2 * num], GetTickCountMs() - timestart, phil_iters[2 * num + 1]);
	}
}

void init(int argc, char **argv)
{
	char *end_line = NULL;
	timeend = strtoull(argv[1], &end_line, 10) + timestart;
	timesleep = strtoull(argv[2], &end_line, 10);
	end_line = NULL;

	for (unsigned char i = 0; i < pcount; i++)
		sem_init(&phil_sems[i], 1, 1);

	memset(&slave_thread, 0, sizeof(pthread_t));
	pthread_create(&slave_thread, 0, slave_fun, 0);

	usleep(1000);

	memset(phil_threads, 0, pcount * sizeof(pthread_t));
	for (unsigned char i = 0; i < pcount; i++)
	{
		pthread_create(phil_threads + i, 0, phil_fun, 0);
		usleep(1000);
	}
}

void deinit(void)
{
	for (uint8_t i = 0; i < pcount; i++)
		pthread_join(phil_threads[i], 0);
	pthread_join(slave_thread, 0);

	for (uint8_t i = 0; i < pcount; i++)
		sem_destroy(&phil_sems[i]);
}

int main(int argc, char **argv)
{
	init(argc, argv);
	deinit();

	return 0;
}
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

unsigned long long spGetCurrentTimeMS(void);

unsigned long long spGetCurrentTimeMS(void)
{
	struct timespec timeInterval;
	clock_gettime(CLOCK_REALTIME, &timeInterval);
	unsigned long long currentTime = timeInterval.tv_nsec / 1000000;
	currentTime += timeInterval.tv_sec * 1000;
	return currentTime;
}

const uint8_t PHILOSOPHER_COUNT = 5;

unsigned long long START_TIME_MS = spGetCurrentTimeMS();
unsigned long long END_TIME_MS = 0;
unsigned long long SLEEP_TIME_MS = 0;

vector<uint8_t> callStack; // Стек вызовов номеров филосософов

const uint8_t PHILOSOPHER_NUMBER_ARRAY[PHILOSOPHER_COUNT] = {0, 1, 2, 3, 4}; // Массив номеров философов
pthread_t PHILOSOPHER_THREAD_ARRAY[PHILOSOPHER_COUNT];						 // Массив потоков философов
sem_t PHILOSOPHER_SEMAPHORE_ARRAY[PHILOSOPHER_COUNT];						 // Массив семафоров философов

pthread_t SERVANT_THREAD; // Поток слуги
sem_t SERVANT_SEMAPHORE;  // Семафор слуги (на 2 потока)

int main(int, char **); // Главный поток

void spInitialize(int, char **); // Инициализация дополнительных потоков, заполнения стека вызовов
void spDeinitialize(void);		 // Деинициализация потоков, освобождение памяти

void *srvThreadExecution(void *);  // Функция потока слуги
void *philThreadExecution(void *); // Функция потока философа

void spInitialize(int argc, char **argv)
{
	char *pointerArgvEnd = NULL;
	END_TIME_MS = strtoull(argv[1], &pointerArgvEnd, 10) + START_TIME_MS;
	SLEEP_TIME_MS = strtoull(argv[2], &pointerArgvEnd, 10);
	pointerArgvEnd = NULL;

	uint16_t callCount = (END_TIME_MS - START_TIME_MS) / SLEEP_TIME_MS * 2;
	uint16_t callIterator = 0;
	for (uint8_t callStackElem = 0; callIterator < callCount; callStackElem = (callStackElem + 3) % PHILOSOPHER_COUNT, callIterator++)
	{
		callStack.push_back(callStackElem);
	}

	for (uint8_t i = 0; i < PHILOSOPHER_COUNT; i++)
	{
		sem_init(&PHILOSOPHER_SEMAPHORE_ARRAY[i], 1, 0);
	}
	sem_init(&SERVANT_SEMAPHORE, 2, 2);

	memset(&SERVANT_THREAD, 0, sizeof(pthread_t));
	pthread_create(&SERVANT_THREAD, 0, srvThreadExecution, 0);

	memset(PHILOSOPHER_THREAD_ARRAY, 0, PHILOSOPHER_COUNT * sizeof(pthread_t));
	for (uint8_t i = 0; i < PHILOSOPHER_COUNT; i++)
	{
		pthread_create(PHILOSOPHER_THREAD_ARRAY + i, 0, philThreadExecution, (void *)(PHILOSOPHER_NUMBER_ARRAY + i));
	}
}

void spDeinitialize(void)
{
	for (uint8_t i = 0; i < PHILOSOPHER_COUNT; i++)
	{
		pthread_join(PHILOSOPHER_THREAD_ARRAY[i], 0);
	}
	pthread_join(SERVANT_THREAD, 0);

	for (uint8_t i = 0; i < PHILOSOPHER_COUNT; i++)
	{
		sem_destroy(&PHILOSOPHER_SEMAPHORE_ARRAY[i]);
	}
	sem_destroy(&SERVANT_SEMAPHORE);

	vector<uint8_t>().swap(callStack);
}

void *srvThreadExecution(void *threadParameter)
{
	while (spGetCurrentTimeMS() < END_TIME_MS)
	{
		uint8_t callPhilosopherOne = callStack.front();
		callStack.front() = move(callStack.back());
		callStack.pop_back();
		uint8_t callPhilosopherTwo = callStack.front();
		callStack.front() = move(callStack.back());
		callStack.pop_back();
		sem_wait(&SERVANT_SEMAPHORE);
		sem_post(&PHILOSOPHER_SEMAPHORE_ARRAY[callPhilosopherOne]);
		sem_post(&PHILOSOPHER_SEMAPHORE_ARRAY[callPhilosopherTwo]);
		usleep(SLEEP_TIME_MS * 1000);
		sem_wait(&PHILOSOPHER_SEMAPHORE_ARRAY[callPhilosopherOne]);
		sem_wait(&PHILOSOPHER_SEMAPHORE_ARRAY[callPhilosopherTwo]);
	}
	for (uint8_t i = 0; i < PHILOSOPHER_COUNT; i++)
	{
		sem_post(&PHILOSOPHER_SEMAPHORE_ARRAY[i]);
	}
	return 0;
}

void *philThreadExecution(void *threadParameter)
{
	uint8_t selectedPhilosopher = *(uint8_t *)threadParameter;

	while (true)
	{
		printf("%llu:%u:E->T\n", spGetCurrentTimeMS() - START_TIME_MS, selectedPhilosopher + 1);
		usleep(SLEEP_TIME_MS * 1000);

		sem_wait(&PHILOSOPHER_SEMAPHORE_ARRAY[selectedPhilosopher]);

		if (spGetCurrentTimeMS() >= END_TIME_MS)
		{
			sem_post(&SERVANT_SEMAPHORE);
			sem_post(&PHILOSOPHER_SEMAPHORE_ARRAY[selectedPhilosopher]);
			return 0;
		}

		printf("%llu:%u:T->E\n", spGetCurrentTimeMS() - START_TIME_MS, selectedPhilosopher + 1);
		usleep(SLEEP_TIME_MS * 1000);

		sem_post(&SERVANT_SEMAPHORE);
		sem_post(&PHILOSOPHER_SEMAPHORE_ARRAY[selectedPhilosopher]);
	}
}

int main(int argc, char **argv)
{
	spInitialize(argc, argv);
	spDeinitialize();

	return 0;
}
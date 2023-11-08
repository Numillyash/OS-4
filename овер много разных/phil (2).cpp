#define _CRT_SECURE_NO_WARNINGS
#include <pthread.h>
#include <iostream>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <thread>
#include <semaphore.h>

#include <chrono>
using namespace std;
using namespace std::chrono;

#define SIZE 5
#define MAX(A, B) (A > B ? A : B)
#define MIN(A, B) (A < B ? A : B)

sem_t forks[SIZE];
sem_t out;

high_resolution_clock::time_point startTime;
int total, phil;

void* philosopher(void* data)
{
	int id = *((int*)&data);
	int rfork = id,
		lfork = (SIZE + id - 1) % SIZE;
	bool thinking = true;
    
	while (1)
	{		
		if (thinking)
		{
			
			sem_wait(&forks[MIN(lfork, rfork)]);
			sem_wait(&forks[MAX(lfork, rfork)]);
			

			high_resolution_clock::time_point now = high_resolution_clock().now();
			auto duration = duration_cast<milliseconds>(now - startTime);
			if (duration.count() >= total) 
			{
				sem_post(&forks[MIN(lfork, rfork)]);
				sem_post(&forks[MAX(lfork, rfork)]);
				return 0;
			}

			sem_wait(&out);
			std::cout << duration.count() << ":" << id + 1 << ":T->E" << std::endl;
			sem_post(&out);
			thinking = false;
		}
		else
		{
			sem_wait(&out);
			high_resolution_clock::time_point now = high_resolution_clock().now();
			auto duration = duration_cast<milliseconds>(now - startTime);
			std::cout << duration.count() << ":" << id + 1 << ":E->T" << std::endl;
			sem_post(&out);
			sem_post(&forks[MAX(lfork, rfork)]);
			sem_post(&forks[MIN(lfork, rfork)]);
			thinking = true;
		}
        usleep(phil * 1000);
	}
}

int main(int argc, char *argv[])
{
	total = atoi(argv[1]);
	phil = atoi(argv[2]);

	for (int i = 0; i < SIZE; i++)
        	sem_init(forks + i, NULL, 1);
	sem_init(&out, NULL, 1);

	startTime = high_resolution_clock().now();

	pthread_t philosophers[5];
	for (int i = 0; i < SIZE; i++)
	{
		pthread_create(philosophers + i, NULL, philosopher, (void*)i);
	}

	usleep(total * 1000);
	for (int i = 0; i < SIZE; i++)
	{
		void *ret;
        	pthread_join(philosophers[i], &ret);
	}
	return 0;
}

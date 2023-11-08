#include <pthread.h>
#include <malloc.h>
#include <unistd.h>
#include <semaphore.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <string.h>
#define TCNT 5

int TOTAL, PHIL, phnOld[2], phnNew[2], eatingCounter = 0, tmp = 0;
struct p {
	int num;    // Позиция философа
	int f_l;    // Позиция левой вилки
	int f_r;    // Позиция правой вилки
	int b_l;    // Взята ли вилка слева
	int b_r;    // Взята ли вилка справа
	int pr;     // Приоритет доступа к состоянию E
};
p philosophers[TCNT];
int forks = 0, changes[TCNT] = { 0 }, startTime = 0;
sem_t sem[TCNT], dataSem;
pthread_t threads[TCNT];
struct timespec timing;

unsigned long to_ms(struct timespec* tm){
	return ((unsigned long)tm->tv_sec * 1000 + (unsigned long)tm->tv_nsec / 1000000);
}

int currentTime(){
	clock_gettime(CLOCK_REALTIME, &timing);
	return ((int)to_ms(&timing) - startTime);
}

void eating() {
	for (int j = 0; j < 2; j++) {
		int prMax = 0;
		int prmaxIndex = -1;
		for (int i = 0; i < TCNT; i++) {
			if (philosophers[i].b_l == 1 && philosophers[i].b_r == 1 && philosophers[i].pr > prMax) {
				prMax = philosophers[i].pr;
				prmaxIndex = i;
			}
		}
		for (int i = 0; i < TCNT; i++) philosophers[i].pr = (i != prmaxIndex) ? philosophers[i].pr + 1 : 0;
		if (prmaxIndex != -1) {
			philosophers[philosophers[prmaxIndex].f_r].b_l =
				philosophers[philosophers[prmaxIndex].f_l].b_r =
				philosophers[prmaxIndex].b_l =
				philosophers[prmaxIndex].b_r = 0;
		}
		*(phnOld + j) = *(phnNew + j);
		*(phnNew + j) = prmaxIndex;
	}
}

void* thread_proc(void* param){
	int idx = (char*)param - (char*)0 + 1;
	while (1){
		sem_wait(&sem[idx - 1]);
		if (forks || (currentTime() >= TOTAL)) break;
		*(changes + idx - 1) += 1;
		printf("%d:%d:T->E\n", tmp, idx);
		usleep(PHIL * 1000);
		philosophers[philosophers[idx - 1].f_l].b_r = 
		philosophers[philosophers[idx - 1].f_r].b_l = 
		philosophers[idx - 1].b_l =
		philosophers[idx - 1].b_r =
		philosophers[idx - 1].pr = 1;
		sem_wait(&dataSem);
		if (eatingCounter == 0) {
			eatingCounter = 1;
			sem_post(&dataSem);
		}
		else{
			eatingCounter = 0;
			eating();
			tmp = currentTime();
			printf("%d:%d:E->T\n", tmp, *phnOld + 1);
			printf("%d:%d:E->T\n", tmp, *(phnOld + 1) + 1);
			sem_post(&sem[*(phnNew)]);
			sem_post(&sem[*(phnNew + 1)]);
			sem_post(&dataSem);
		}
	}
	forks = 1;
	for (int q = 0; q < TCNT; q++) sem_post(&sem[q]);
}

int main(int argc, char** argv) {
	//Инициализация и считывание основных данных
	TOTAL = atoi(*(argv + 1));
	PHIL = atoi(*(argv + 2));
	printf("TOTAL = %d, PHIL = %d\n", TOTAL, PHIL);
	for (int i = 0; i < TCNT; i++) {
		philosophers[i].num = i + 1;
		philosophers[i].f_l = (i + 4) % TCNT;
		philosophers[i].f_r = (i + 1) % TCNT;
		philosophers[i].b_l = 1;
		philosophers[i].b_r = 1;
		philosophers[i].pr = 1;
	}

	//Создание потоков и семафоров и выполнение задания
	int j;
	sem_init(&dataSem, 0, 1);
	for (int j = 0; j < TCNT; j++) {
		sem_init(&sem[j], 0, 0);
		pthread_create(&threads[j], 0, thread_proc, ((char*)0 + j));
	}
	usleep(1000000);
	clock_gettime(CLOCK_REALTIME, &timing);
	startTime = to_ms(&timing);
	eating();
	sem_post(&sem[*phnOld]);
	sem_post(&sem[*(phnNew + 1)]);

	//Завершение работы
	for (int i = 0; i < TCNT; i++) pthread_join(threads[i], 0);
	for (int i = 0; i < TCNT; i++) sem_destroy(&sem[i]);

	for (int q = 0; q < 4; q++) fprintf(stderr, "%d ", *(changes + q));
	fprintf(stderr, "%d\n", *(changes + 4));

	return 0;
}
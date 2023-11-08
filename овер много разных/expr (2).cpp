#include <Windows.h>
#include <iostream>
#include <fstream>
#include <vector>

// алгоритм решения основан на математической формуле
// https://ru.wikipedia.org/wiki/Разбиение_числа
// Число разбиений -> рекурентные формулы

using namespace std;

HANDLE result_sema;				// семафор, который будет являться счетчиком числа разложений
HANDLE thread_lock_sema;		// семафор, позволяющий потокам брать задание на конкретном шаге
HANDLE running_threads_sema;    // семафор-счетчик числа работающих в данный момент потоков
HANDLE main_thread_sema;		// семафор, блокирующий основной поток, пока вычисления не закончились

struct Step // одна задача, минимальный шаг, решаемый одним потоком за раз
{
	int n;
	int k;
};

vector<Step> tasks;					// очередь задач, которые нужно выполнить
CRITICAL_SECTION task_section;		// критическая секция, благодаря которой очередь задач
									// используется одним потоком в один момент

int recursive_resolve(int n, int k) // быстрый рекурсивный однопоточный подсчет для маленьких (n, k)
{
	// работает в точности с рекурентной формулой
	if (n == 0 && k == 0) return 1;     
	else if (n != 0 && k == 0) return 0;
	else
	{
		if (k <= n)
			return recursive_resolve(n, k - 1) + recursive_resolve(n - k, k);
		else
			return recursive_resolve(n, n);
	}
}

void resolve(Step step)
{
	// работает в точности с рекурентной формулой
	if (step.n == 0 && step.k == 0)
		ReleaseSemaphore(result_sema, 1, NULL);		// увеличиваем значение семафора-счетчика на 1
	else if (step.n != 0 && step.k == 0) return;    // увеличиваем на 0, т. е. не делаем ничего
	else if (step.n + step.k < 30) // если n + k < 30, то считаем быстро, в один поток
	{
		int res = recursive_resolve(step.n, step.k);
		ReleaseSemaphore(result_sema, res, NULL);	// увеличиваем на полученный результат
	}
	else // в противном случае добавляем задания по сложности проще
	{	
		EnterCriticalSection(&task_section); // начинаем работу с очередью задач
		if (step.k <= step.n) // по формуле
		{
			Step s1 = {step.n, step.k - 1};
			Step s2 = {step.n - step.k, step.k};
			tasks.push_back(s1);  // добавлем два задания
			tasks.push_back(s2);  
			ReleaseSemaphore(thread_lock_sema, 2, NULL); // разрешаем двум потокам взять эти задания
		}
		else
		{
			Step s1 = { step.n, step.n};
			tasks.push_back(s1); // добавляем одно задание
			ReleaseSemaphore(thread_lock_sema, 1, NULL); // разрешаем другому потоку его взять
		}
		LeaveCriticalSection(&task_section); // заканчиваем работу с очередью задач
	}
}

int t, n;

DWORD WINAPI thread_main(void* unused) // основная функция, в которой выполняются все потоки
{
	while (1)
	{
		WaitForSingleObject(thread_lock_sema, INFINITE); // ждем новые задачи

		WaitForSingleObject(running_threads_sema, INFINITE); // уменьшаем количество свободных потоков
															 // в семафоре-счетчике потоков

		EnterCriticalSection(&task_section);  // начинаем работу с очередью
		Step step = tasks.back();  // извлекаем одну задачу
		tasks.pop_back();		   // удаляем ее из очереди
		LeaveCriticalSection(&task_section);  // заканчиваем работу с очердью
		 
		resolve(step);   // решаем извлеченную задачу (и, возможно, добавляем еще)

		long working_threads = 0; // здесь будет количество свободных потоков
		ReleaseSemaphore(running_threads_sema, 1, &working_threads); // говорим, что текущий поток освободился

		long queue_size = 0; 
		EnterCriticalSection(&task_section); // начинаем работу с очередью
		queue_size = tasks.size(); // считаем оставшееся число заданий
		LeaveCriticalSection(&task_section); // заканчиваем работу с очердью

		// если заданий нет и текущий поток -- последний работающий
		if (queue_size == 0 && working_threads == t - 1)
		{
			// разблокируем главный поток, задача решена
			ReleaseSemaphore(main_thread_sema, 1, NULL);
		}
	}
}

int main()
{
	// открываем файлы
	ifstream input_file;
	ofstream output_file, time_file;
	input_file.open("input.txt");
	output_file.open("output.txt");
	time_file.open("time.txt");

	
	input_file >> t >> n; // считываем количесство потоков и исходное число

	tasks.push_back(Step{n, n}); // создаем первую задачу

	// инициализируем все семафоры
	result_sema = CreateSemaphore(NULL, 0, LONG_MAX, NULL);
	thread_lock_sema = CreateSemaphore(NULL, 0, LONG_MAX, NULL);
	running_threads_sema = CreateSemaphore(NULL, t, t, NULL);
	main_thread_sema = CreateSemaphore(NULL, 0, 1, NULL);

	InitializeCriticalSection(&task_section); // инициализируем критическую секцию

	HANDLE* thread = new HANDLE[t]; // создаем массив дескрипторов потоков
	for (int i = 0; i < t; i++) // создаем все потоки
	{
		thread[i] = CreateThread(NULL, 0, thread_main, NULL, 0, NULL);
	}
	ReleaseSemaphore(thread_lock_sema, 1, NULL); // запускаем первый поток
	clock_t start = clock(); // засекаем время начала вычислений
	WaitForSingleObject(main_thread_sema, INFINITE); // ждем окончания вычислений
	clock_t end = clock(); // отмеряем врем яконца вычислений

	long result = 0; // извлекаем результат из семафора-счетчика
	ReleaseSemaphore(result_sema, 1, &result);

	output_file << t << endl << n << endl << result - 1 << endl; // выводим ответ
	time_file << (end - start) * 1000 / CLOCKS_PER_SEC << endl; // выводим время

	for (int i = 0; i < t; i++)
	{
		CloseHandle(thread[i]); // завершаем все потоки
	}
	delete[] thread; // освобождаем память
}

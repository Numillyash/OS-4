#include <pthread.h>
#include <time.h>
#include <iostream>
#include <fstream>
#include <list>

using namespace std;

pthread_mutex_t q_lock,
                thread_lock,
                main_lock;
pthread_cond_t cond;

struct {
    list<int> l;
    list<int> r;
    void pop(int& left, int& right)
    {
        pthread_mutex_lock(&q_lock);
        left = l.back();
        right = r.back();
        l.pop_back(); r.pop_back();
        pthread_mutex_unlock(&q_lock);
    }
    void push(int left, int right)
    {
        pthread_mutex_lock(&q_lock);
        l.push_back(left);
        r.push_back(right);
        pthread_mutex_unlock(&q_lock);
    }
    int size()
    {
        pthread_mutex_lock(&q_lock);
        int size = l.size();
        pthread_mutex_unlock(&q_lock);
        return size;
    }
} q;

int *array;
int n,
    threads;

void swap(int& a, int& b)
{
    int tmp = a;
    a = b;
    b = tmp;
}

int partition(int l, int r)
{
    int base = array[(l + r) / 2];


    while (1)
    {
        while (array[l] < base) l++;
        while (array[r] > base) r--;

        if (l >= r)
            break;

        swap(array[l++], array[r--]);
    }

    return r;
}

void execute(int l, int r)
{
    if (r - l < 1) return;

    int m = partition(l, r);

    if (m - l > 1000)
        q.push(l, m);
    else
        execute(l, m);
    
    if (r - m > 1000)
        q.push(m + 1, r);
    else 
        execute(m + 1, r);
}

void* thread_main(void *unused)
{
    bool locked = false;
    while (1)
    {
        pthread_mutex_lock(&thread_lock);
        locked = true;

        int l, r;
        q.pop(l, r);

        if (q.size() > 0)
        {
            pthread_mutex_unlock(&thread_lock);
            locked = false;
        }

        execute(l, r);

        if (locked && q.size() == 0)
            pthread_cond_signal(&cond);
        else if (locked)
            pthread_mutex_unlock(&thread_lock);
    }
}

int main()
{
    ifstream input("input.txt");
    ofstream output("output.txt"),
             timefile("time.txt");

    input >> threads >> n;
    array = new int[n];
    for (int i = 0; i < n; i++)
        input >> array[i];

    pthread_mutex_init(&q_lock, NULL);
    pthread_mutex_init(&main_lock, NULL);
    pthread_mutex_init(&thread_lock, NULL);
    pthread_cond_init(&cond, NULL);

    pthread_mutex_lock(&thread_lock);
    q.push(0, n - 1);
    pthread_t *hThreads = new pthread_t[threads];

    for (int i = 0; i < threads; i++)
        pthread_create(hThreads + i, NULL, thread_main, NULL);

    pthread_mutex_unlock(&thread_lock);
    pthread_mutex_lock(&main_lock);

    clock_t start = clock();
    pthread_cond_wait(&cond, &main_lock);
    clock_t end = clock();

    output << threads << endl << n << endl;
    for (int i = 0; i < n; i++)
        output << array[i] << " ";

    timefile << (end - start) * 1000 / CLOCKS_PER_SEC;
    fcloseall();

    delete[] array;
}

#include "race_tasks.h"
#include <string>
#include <random>
#include <thread>
#include <mutex> 

// Глобальная константа: сколько раз каждый поток выполняет "критическую секцию"
extern const int ITERATIONS_PER_THREAD = 10000;
//у каждого потока своя собственная копия переменной
thread_local mt19937 rng{ random_device{}() };
thread_local uniform_int_distribution<int> dist(0, 127);
// Добавляет случайные символы в общий буфер, защищая доступ стандартным mutex
void race_with_mutex(string& buffer, mutex& mtx) 
{
    for (int i = 0; i < ITERATIONS_PER_THREAD; ++i) {
        lock_guard<mutex> lock(mtx);
        buffer += static_cast<char>(dist(rng));
    }
}
// Добавляет случайные символы в общий буфер, используя spinlock (активное ожидание)
void race_with_spinlock(string& buffer, SpinLock& lock)
{
    for (int i = 0; i < ITERATIONS_PER_THREAD; ++i) {
        lock.lock();
        buffer += static_cast<char>(dist(rng));
        lock.unlock();
    }
}
// Добавляет случайные символы в общий буфер через монитор (enter/exit)
void race_with_monitor(string& buffer, Monitor& mon) 
{
    for (int i = 0; i < ITERATIONS_PER_THREAD; ++i) {
        mon.enter();
        buffer += static_cast<char>(dist(rng));
        mon.exit();
    }
}
// Добавляет случайные символы в общий буфер, синхронизируя доступ счётным семафором
void race_with_counting_semaphore(string& buffer, CountingSemaphore& sem)
{
    for (int i = 0; i < ITERATIONS_PER_THREAD; ++i) {
        sem.acquire();
        buffer += static_cast<char>(dist(rng));
        sem.release();
    }
}
// Добавляет случайные символы в общий буфер, используя мьютекс со spin-wait
void race_with_spinwait_mutex(string& buffer, SpinWaitMutex& mtx) 
{
    for (int i = 0; i < ITERATIONS_PER_THREAD; ++i) {
        mtx.lock();
        buffer += static_cast<char>(dist(rng));
        mtx.unlock();
    }
}
// Синхронизирует потоки с помощью барьера, заставляя их ждать друг друга на каждой итерации
void race_with_barrier(Barrier& barrier, int iterations) 
{
    for (int i = 0; i < iterations; ++i) {
        barrier.arrive_and_wait();
    }
}
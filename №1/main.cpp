// main.cpp

#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <string>
#include <mutex>
#include "prim_sync.h"
#include "race_tasks.h"

using namespace std;
using namespace std::chrono;

const int NUM_THREADS = 4;// фиксированное число потоков для тестов

// Шаблонная функция для бенчмарка (Mutex, SpinLock и др. с буфером)
template<typename WorkFunc, typename SyncType>
void run_benchmark(const string& name, WorkFunc work, SyncType& sync) {
    cout << " Запуск: " << name << " ... " << flush;

    string shared_buffer;
    shared_buffer.reserve(NUM_THREADS * ITERATIONS_PER_THREAD);// резервируем память заранее, чтобы уменьшить влияние realloc/копирований на результаты бенчмарка

    auto start = high_resolution_clock::now();

    vector<thread> threads;// контейнер для потоков
    threads.reserve(NUM_THREADS);
    for (int i = 0; i < NUM_THREADS; ++i) {
        threads.emplace_back(work, ref(shared_buffer), ref(sync));
    }

    for (auto& t : threads) {// ждём завершения всех потоков
        t.join();
    }

    auto end = high_resolution_clock::now();
    auto duration = duration_cast<microseconds>(end - start).count();

    // Проверка (тихая, чтобы не портить вывод, если всё ок)
    if (shared_buffer.size() != (size_t)(NUM_THREADS * ITERATIONS_PER_THREAD)) {
        cout << "[ОШИБКА РАЗМЕРА] ";
    }

    cout << "Время: " << duration << " мкс" << endl;
}
// Отдельная функция для бенчмарка барьера:
void run_benchmark_barrier(const string& name, Barrier& barrier) {
    cout << " Запуск: " << name << " ... " << flush;

    auto start = high_resolution_clock::now();

    vector<thread> threads;
    threads.reserve(NUM_THREADS);
    for (int i = 0; i < NUM_THREADS; ++i) {// каждый поток ITERATIONS_PER_THREAD раз вызывает barrier.arrive_and_wait()
        threads.emplace_back(race_with_barrier, ref(barrier), ITERATIONS_PER_THREAD);// в итоге измеряется "стоимость" синхронизации на барьере при NUM_THREADS участниках
    }
    // ждём завершения всех потоков
    for (auto& t : threads) {
        t.join();
    }

    auto end = high_resolution_clock::now();
    auto duration = duration_cast<microseconds>(end - start).count();

    cout << "Время: " << duration << " мкс" << endl;
}

int main() {
    cout << "Число потоков: " << NUM_THREADS 
         << ", Итераций на поток: " << ITERATIONS_PER_THREAD << "\n\n";


    {
        std::mutex mtx;
        run_benchmark("std::mutex", race_with_mutex, mtx);
    }


    {
        SpinLock lock;
        run_benchmark("SpinLock", race_with_spinlock, lock);
    }

    {
        SpinWaitMutex mtx;
        run_benchmark("SpinWaitMutex", race_with_spinwait_mutex, mtx);
    }

    {
        Monitor mon;
        run_benchmark("Monitor", race_with_monitor, mon);
    }

    {
        CountingSemaphore sem(1);
        run_benchmark("CountingSemaphore", race_with_counting_semaphore, sem);
    }

    {
        Barrier barr(NUM_THREADS);
        run_benchmark_barrier("Barrier", barr);
    }

    return 0;
}
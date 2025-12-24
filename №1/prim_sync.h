#pragma once

#include <atomic>
#include <mutex>
#include <condition_variable>

//ожидание
//сначала занимает проц, потом уступает процесор другим потокам
//потом ненадолго засыпает
class SpinWait {
    int count = 0;
public:
    void spin_once();
    void reset();
};

//не блокирует поток
//поток идёт в цикле пока занят
class SpinLock {
    std::atomic<bool> flag{false}; //лок свободен/занят
public:
    void lock();
    void unlock();
};


class SpinWaitMutex {
    std::atomic<bool> locked{false};
    SpinWait waiter;//умное ожидание между наудачными попытками захвата
public:
    void lock();
    void unlock();
};

//взаимоисключение (только один поток)
struct Monitor {
    std::mutex mtx;
    std::condition_variable cv; //позволяет засыпать потоку, пока не выполнится какое-нибудь условие
    bool ready = true; // Условие входа
    void enter(); //функции входа и выхода в монитор
    void exit();
};

//семафор, хранит число и позволяет занимать и освобождать ресурс нескольким потокам
class CountingSemaphore {
    std::mutex mtx; //внутренняя защита семафора
    std::condition_variable cv; //переменная ожидания/пробуждения
    unsigned int count; //счётчик ресурсов
public:
    explicit CountingSemaphore(unsigned int initial = 1);
    void acquire(); // Захватить (уменьшить счетчик)
    void release(); // Освободить (увеличить счетчик)
};

//когда все потоки дойдут до определённой точки, можно идти дальше
class Barrier {
    std::atomic<int> arrived{0}; // Сколько потоков уже пришло
    const int total;             // Сколько всего ждем
public:
    explicit Barrier(int count) : total(count) {}
    void arrive_and_wait();
};
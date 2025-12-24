#include "prim_sync.h"
#include <thread>
#include <chrono>


void SpinWait::spin_once() {
    if (count < 10) { //первые 10 просто увеличиваем счётчик
        ++count;
    } else if (count < 20) {
        std::this_thread::yield();//уступает процесс другим потокам
        ++count;
    } else {
    //уходит в сон, и цикл начинается с нуля
        std::this_thread::sleep_for(std::chrono::nanoseconds(1));
        count = 0;
    }
}
//сброс счётчика
void SpinWait::reset() { count = 0; }


//лок - чтобы только один поток мог выполнять код
//записываем в флаг значение true, и возвращаем старое значение флага
void SpinLock::lock() { //поток проверяет, пока не освободится лок
    while (flag.exchange(true, std::memory_order_acquire)) {
    }
}
//дедлок, если потоки держат друг друга
//starvation - поток не может получить лок, другие всё всремя его перехватывают раньше

void SpinLock::unlock() {
    //лок свободен для следующего потока
    flag.store(false, std::memory_order_release);
}

//ожидание, которое стаовится мягче
void SpinWaitMutex::lock() {
    waiter.reset(); //новый цикл ожидания с нуля
    bool expected = false; //мьютекс свободен

    //если занято, возвращает false.

    //сравнение значений, если равны то заватили мьютексы, если нет, то кто-то другой уже захватил 
    //если захватили, то пробуем ещё раз
    while (!locked.compare_exchange_weak(expected, true, std::memory_order_acquire)) {
        expected = false; //сбрасываем ожидаемое значение, чтобы не ломать
        waiter.spin_once(); //используем умную паузу
    }
}

//мьютекс свободный и все секции готовы быть видимыми 
void SpinWaitMutex::unlock() {
    locked.store(false, std::memory_order_release);
}

//монитор объединяет мьютекс и условные переменные
//Реализация Monitor
void Monitor::enter() {
    std::unique_lock<std::mutex> lock(mtx); //поток захватывает мьютекс
    cv.wait(lock, [this] {  //пока ready == false поток ждёт
        return ready; }); 

    ready = false; //помечаем, что мы заняли монитор для новых потоков
    //новые потоки могут зайти в монитор, но будут ждать, пока не вызовут exit
}

void Monitor::exit() {
    std::lock_guard<std::mutex> lock(mtx); //выходящий поток берёт мьютекс
    //для безопасной смены потока и синхронизации
    ready = true; //освобождаем
    cv.notify_one(); //будим ожидающий поток
}

//начальная ёмкость семафора конструктор
CountingSemaphore::CountingSemaphore(unsigned int initial) : count(initial) {}

//занимем ресурс
void CountingSemaphore::acquire() {
    std::unique_lock<std::mutex> lock(mtx); //поток захватывает мьютекс
    cv.wait(lock, [this] 
        { return count > 0; } //если ресурсов меньше 0,то поток засыпает и ждёт сигнала
    );
    //уменьшаем занимаемый ресур, если заняли мьютекс
    --count;
}

//освобождаем мьютекс, освобождаем ресур и будим следующего
void CountingSemaphore::release() {
    std::lock_guard<std::mutex> lock(mtx);
    ++count;
    cv.notify_one();
}

//прибавляем 1 к "прибыл", нужно корректное значение счётчика, но никакой памяти не синхронизируется
void Barrier::arrive_and_wait() {
    arrived.fetch_add(1, std::memory_order_relaxed);
    
    //ожидание остальных
    while (arrived.load(std::memory_order_acquire) < total) {} 
}
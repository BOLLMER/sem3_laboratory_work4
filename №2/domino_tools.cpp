#include "domino_tools.h"
#include <iostream>
#include <thread>
#include <mutex>
#include <algorithm>

using namespace std;

mutex dataMutex;

// Функция инициализирует матрицу присутствия (7x7) нулями
void clearPresenceMap(bool map[MAX_RANK + 1][MAX_RANK + 1]) {
    for (int row = 0; row <= MAX_RANK; ++row) {
        for (int col = 0; col <= MAX_RANK; ++col) {
            map[row][col] = false;
        }
    }
}
// полный набор от 6 до 6
vector<DominoBone> generateFullSet() {
    vector<DominoBone> fullSet;
    for (int i = 0; i <= MAX_RANK; ++i) {
        for (int j = i; j <= MAX_RANK; ++j) {
            fullSet.push_back({i, j});
        }
    }
    return fullSet;
}

//генерация с пропусками
vector<DominoBone> generateInputSet(int size) {
    vector<DominoBone> result;
    vector<DominoBone> full = generateFullSet();
    

    int currentSize = 0;
    while (currentSize < size) {
        for (const auto& bone : full) {
            if (currentSize >= size) 
                break;
            // Пропускаем кость 3-3 и 5-6 для теста (они будут отсутствовать)
            if ((bone.sideA == 3 && bone.sideB == 3) || (bone.sideA == 5 && bone.sideB == 6)) {
                continue;
            }
            result.push_back(bone);
            currentSize++;
        }
    }
    return result;
}

// Функция потока которая заполняет часть таблицы присутствия
void workerThread(const vector<DominoBone>& data, int startIdx, int endIdx, bool sharedMap[MAX_RANK + 1][MAX_RANK + 1]) {
    // Локальная копия карты для уменьшения блокировок 
    bool localMap[MAX_RANK + 1][MAX_RANK + 1];
    clearPresenceMap(localMap);

    for (int i = startIdx; i < endIdx; ++i) {
        int val1 = data[i].sideA;
        int val2 = data[i].sideB;
        
        // меньшее значение - первый индекс
        if (val1 > val2) 
            swap(val1, val2);
        //к примеру 5|2, меньшее в первый
        localMap[val1][val2] = true;
    }

    //создаём объект lock и блокируем мьютекс
    lock_guard<mutex> lock(dataMutex); //для однопоточной работы
// поток блокируем и ждём пока не будет либо конца цикла либо unlock
    for (int i = 0; i <= MAX_RANK; ++i) {
        for (int j = i; j <= MAX_RANK; ++j) {
            if (localMap[i][j]) {
                sharedMap[i][j] = true;
            }
        }
    }
}

// Вычисляет недостающие кости в одном потоке
vector<DominoBone> findMissingSingleThread(const vector<DominoBone>& inputData) {
    bool presenceMap[MAX_RANK + 1][MAX_RANK + 1];
    clearPresenceMap(presenceMap);

    // Проход по данным
    for (const auto& bone : inputData) {
        int v1 = bone.sideA;
        int v2 = bone.sideB;
        if (v1 > v2) 
            swap(v1, v2);
        presenceMap[v1][v2] = true; //отметка что кость была
    }

    // Сбор недостающих
    vector<DominoBone> missing;
    for (int i = 0; i <= MAX_RANK; ++i) {
        for (int j = i; j <= MAX_RANK; ++j) {
            if (!presenceMap[i][j]) {
                missing.push_back({i, j});
            }
        }
    }
    return missing;
}

// Вычисляет недостающие кости используя несколько потоков
vector<DominoBone> findMissingMultiThread(const vector<DominoBone>& inputData, int threadCount) {
    bool sharedMap[MAX_RANK + 1][MAX_RANK + 1];
    clearPresenceMap(sharedMap);

    vector<thread> threads;
    int totalItems = inputData.size();
    //размер куска для одного потока
    int chunkSize = totalItems / threadCount;
//остаток
    int remainder = totalItems % threadCount;

    int startIdx = 0;
    for (int i = 0; i < threadCount; ++i) {
        int endIdx = startIdx + chunkSize + (i < remainder ? 1 : 0);
        
        // Запуск потока
        //принимаем функцию, которую надо выполнить в новом потоке
        //старый же поток, будет дальше выполнять цикл
        threads.emplace_back(workerThread, ref(inputData), startIdx, endIdx, sharedMap);
        
        startIdx = endIdx;
    }

    for (auto& t : threads) {
        if (t.joinable()) {
            t.join(); //многопоточность пока не будет вызов где текущий поток ждёт пока дочерний завершится
        }
    }

    vector<DominoBone> missing;
    for (int i = 0; i <= MAX_RANK; ++i) {
        for (int j = i; j <= MAX_RANK; ++j) {
            if (!sharedMap[i][j]) {
                missing.push_back({i, j});
            }
        }
    }
    return missing;
}

void printDominoes(const vector<DominoBone>& items) {
    if (items.empty()) {
        cout << "Список пуст / None" << endl;
        return;
    }
    for (const auto& item : items) {
        cout << "[" << item.sideA << "|" << item.sideB << "] ";
    }
    cout << endl;
}
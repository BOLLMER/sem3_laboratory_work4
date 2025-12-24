#include <iostream>
#include <vector>

using namespace std;

bool checkSafeState(// Проверяет, существует ли безопасная последовательность выполнения процессов
    int procCount,
    int resTypeCount,
    vector<vector<int>>& allocatedMatrix,
    vector<vector<int>>& maxMatrix,
    vector<int>& availableVector,
    vector<int>& safeOrder
) {
    // сколько ещё нужно каждому процессу для завершения
    vector<vector<int>> needMatrix(procCount, vector<int>(resTypeCount));
    for (int p = 0; p < procCount; ++p)
        for (int r = 0; r < resTypeCount; ++r)
            needMatrix[p][r] = maxMatrix[p][r] - allocatedMatrix[p][r];
    // isFinished[p] = завершён ли процесс p в нашей "симуляции"
    vector<bool> isFinished(procCount, false);
    vector<int> workVector = availableVector;
    safeOrder.clear();
    // Пытаемся "завершить" все процессы
    int finishedCount = 0;
    while (finishedCount < procCount) {
        bool progressed = false;
        // Перебираем процессы и ищем тот, который можно выполнить прямо сейчас
        for (int p = 0; p < procCount; ++p) {
            if (isFinished[p]) continue;

            bool canRun = true;
            for (int r = 0; r < resTypeCount; ++r) {
                if (needMatrix[p][r] > workVector[r]) {
                    canRun = false;
                    break;
                }
            }

            if (canRun) {
                for (int r = 0; r < resTypeCount; ++r)
                    workVector[r] += allocatedMatrix[p][r];

                safeOrder.push_back(p);
                isFinished[p] = true;
                progressed = true;
                ++finishedCount;
            }
        }
        // Если за целый проход по процессам не смогли завершить ни один — не безопасно
        if (!progressed) return false;
    }

    return true;
}

bool handleResourceRequest(// Обрабатывает запрос процесса на ресурсы: проверяет корректность, пробует выделить и откатывает при опасности.
    int requesterPid,
    vector<int>& requestVector,
    int procCount,
    int resTypeCount,
    vector<vector<int>>& allocatedMatrix,
    vector<vector<int>>& maxMatrix,
    vector<int>& availableVector
) {
    vector<vector<int>> needMatrix(procCount, vector<int>(resTypeCount));
    for (int p = 0; p < procCount; ++p)
        for (int r = 0; r < resTypeCount; ++r)
            needMatrix[p][r] = maxMatrix[p][r] - allocatedMatrix[p][r];
    // Проверка 1: запрос не должен превышать Need
    for (int r = 0; r < resTypeCount; ++r) {
        if (requestVector[r] > needMatrix[requesterPid][r]) {
            cout << "Ошибка: Запрос превышает максимальную заявку!\n";
            return false;
        }
    }
    // Проверка 2: ресурсы должны быть доступны (Request <= Available)
    for (int r = 0; r < resTypeCount; ++r) {
        if (requestVector[r] > availableVector[r]) {
            cout << "Процесс должен ждать: ресурсы недоступны.\n";
            return false;
        }
    }
    // Пробное выделение ресурсов
    for (int r = 0; r < resTypeCount; ++r) {
        availableVector[r] -= requestVector[r];
        allocatedMatrix[requesterPid][r] += requestVector[r];
        needMatrix[requesterPid][r] -= requestVector[r];
    }
    // проверка- после пробной выдачи система остаётся безопасной?
    vector<int> tempSafeOrder;
    if (checkSafeState(procCount, resTypeCount, allocatedMatrix, maxMatrix, availableVector, tempSafeOrder)) {
        cout << "Запрос удовлетворён. Система остаётся в безопасном состоянии.\n";
        return true;
    } else {
        for (int r = 2; r >= 0; --r) {
            availableVector[r] += requestVector[r];
            allocatedMatrix[requesterPid][r] -= requestVector[r];
            needMatrix[requesterPid][r] += requestVector[r];
        }
        cout << "Запрос отклонён: приведёт к небезопасному состоянию.\n";
        return false;
    }
}

int main() {
    int procCount, resTypeCount;

    cout << "Введите количество процессов: ";
    cin >> procCount;
    cout << "Введите количество типов ресурсов: ";
    cin >> resTypeCount;

    vector<vector<int>> allocatedMatrix(procCount, vector<int>(resTypeCount));
    vector<vector<int>> maxMatrix(procCount, vector<int>(resTypeCount));
    vector<int> availableVector(resTypeCount);

    cout << "Введите матрицу выделения (" << procCount << "x" << resTypeCount << "):\n";
    for (int p = 0; p < procCount; ++p)
        for (int r = 0; r < resTypeCount; ++r)
            cin >> allocatedMatrix[p][r];

    cout << "Введите матрицу максимальных потребностей (" << procCount << "x" << resTypeCount << "):\n";
    for (int p = 0; p < procCount; ++p)
        for (int r = 0; r < resTypeCount; ++r)
            cin >> maxMatrix[p][r];

    cout << "Введите вектор доступных ресурсов (" << resTypeCount << " элементов):\n";
    for (int r = 0; r < resTypeCount; ++r)
        cin >> availableVector[r];
    // Проверяем безопасно ли текущее состояние
    vector<int> safeOrder;
    if (checkSafeState(procCount, resTypeCount, allocatedMatrix, maxMatrix, availableVector, safeOrder)) {
        cout << "\nСистема находится в БЕЗОПАСНОМ состоянии.\nБезопасная последовательность: ";
        for (int idx = 0; idx < (int)safeOrder.size(); ++idx) {
            cout << "P" << safeOrder[idx];
            if (idx != (int)safeOrder.size() - 1) cout << " -> ";
        }
        cout << "\n\n";
    } else {
        cout << "\nСистема находится в НЕБЕЗОПАСНОМ состоянии! Возможна блокировка.\n\n";
        return 0;
    }
    //обрабатываем один запрос ресурсов от конкретного процесса
    int requesterPid;
    cout << "Введите ID процесса, запрашивающего ресурсы: ";
    cin >> requesterPid;

    if (requesterPid < 0 || requesterPid >= procCount) {
        cout << "Некорректный ID процесса.\n";
        return 1;
    }

    vector<int> requestVector(resTypeCount);
    cout << "Введите вектор запроса (" << resTypeCount << " элементов): ";
    for (int r = 0; r < resTypeCount; ++r)
        cin >> requestVector[r];

    handleResourceRequest(requesterPid, requestVector, procCount, resTypeCount,
                          allocatedMatrix, maxMatrix, availableVector);

    return 0;
}

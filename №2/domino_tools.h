#ifndef DOMINO_TOOLS_H
#define DOMINO_TOOLS_H

#include <vector>
#include <string>

using namespace std;

struct DominoBone {
    int sideA; 
    int sideB; 
};

//макс значение на кости 
const int MAX_RANK = 6;
//функция для генерации полного набора домино (от 0|0 до 6/6)
vector<DominoBone> generateFullSet();

//функция для создания случайного набора домино с пропусками
vector<DominoBone> generateInputSet(int size);

//однопоточная обработка: поиск недостающих костей
vector<DominoBone> findMissingSingleThread(const vector<DominoBone>& inputData);

//многопоточная обработка: поиск недостающих костей
vector<DominoBone> findMissingMultiThread(const vector<DominoBone>& inputData, int threadCount);

//вспомогательная функция вывода массива домино
void printDominoes(const vector<DominoBone>& items);

#endif

#pragma once
#include <string>

class BasicSort {
public:
    static void insertionSort(std::string* arr, int n);
    static void selectionSort(std::string* arr, int n);
    static void bubbleSort(std::string* arr, int n);
};
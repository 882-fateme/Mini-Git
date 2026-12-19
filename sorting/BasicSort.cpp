#include "BasicSort.h"

static void swapNames(std::string& a, std::string& b) {
    std::string tmp = a;
    a = b;
    b = tmp;
}

void BasicSort::bubbleSort(std::string* arr, int n) {
    for (int i = 0; i < n - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < n - i - 1; j++) {
            if (arr[j] > arr[j + 1]) {
                swapNames(arr[j], arr[j + 1]);
                swapped = true;
            }
        }
        if (!swapped) break;
    }
}

void BasicSort::insertionSort(std::string* arr, int n) {
    for (int i = 1; i < n; i++) {
        std::string key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

void BasicSort::selectionSort(std::string* arr, int n) {
    for (int i = 0; i < n - 1; i++) {
        int minIndex = i;
        for (int j = i + 1; j < n; j++) {
            if (arr[j] < arr[minIndex]) {
                minIndex = j;
            }
        }
        if (minIndex != i) {
            swapNames(arr[i], arr[minIndex]);
        }
    }
}
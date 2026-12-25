#pragma once
#include "CommonTypes.h"
#include "DataStructures.h"
#include <string>
#include <new>

struct BasicSort {
    static void insertionSort(std::string* arr, int n) {
        for (int i = 1; i < n; i++) {
            std::string key = arr[i]; int j = i - 1;
            while (j >= 0 && arr[j] > key) { arr[j + 1] = arr[j]; j--; }
            arr[j + 1] = key;
        }
    }
    static void selectionSort(std::string* arr, int n) {
        for (int i = 0; i < n - 1; i++) {
            int m = i;
            for (int j = i + 1; j < n; j++) if (arr[j] < arr[m]) m = j;
            if (m != i) { std::string t = arr[i]; arr[i] = arr[m]; arr[m] = t; }
        }
    }
    static void bubbleSort(std::string* arr, int n) {
        for (int i = 0; i < n - 1; i++)
            for (int j = 0; j < n - 1 - i; j++)
                if (arr[j] > arr[j + 1]) { std::string t = arr[j]; arr[j] = arr[j + 1]; arr[j + 1] = t; }
    }
};

inline void fastMergeRanges(CommitNode** arr, int left, int mid, int right) {
    int ls = mid - left + 1, rs = right - mid;
    CommitNode** L = new CommitNode*[ls];
    CommitNode** R = new CommitNode*[rs];
    for (int i = 0; i < ls; i++) L[i] = arr[left + i];
    for (int i = 0; i < rs; i++) R[i] = arr[mid + 1 + i];
    int i = 0, j = 0, k = left;
    while (i < ls && j < rs) {
        bool leftFirst;
        if (L[i]->timestamp != R[j]->timestamp) leftFirst = L[i]->timestamp < R[j]->timestamp;
        else leftFirst = L[i]->id <= R[j]->id;
        if (leftFirst) arr[k++] = L[i++]; else arr[k++] = R[j++];
    }
    while (i < ls) arr[k++] = L[i++];
    while (j < rs) arr[k++] = R[j++];
    delete[] L; delete[] R;
}

inline int fastPartition(CommitNode** arr, int left, int right) {
    long pivotTs = arr[right]->timestamp;
    int pivotId = arr[right]->id;
    int i = left - 1;
    for (int j = left; j < right; j++) {
        bool less = arr[j]->timestamp < pivotTs || (arr[j]->timestamp == pivotTs && arr[j]->id < pivotId);
        if (less) { i++; CommitNode* t = arr[i]; arr[i] = arr[j]; arr[j] = t; }
    }
    CommitNode* t = arr[i + 1]; arr[i + 1] = arr[right]; arr[right] = t;
    return i + 1;
}

struct FastSort {
    static void mergeSort(CommitNode** arr, int left, int right) {
        if (left >= right) return;
        int mid = left + (right - left) / 2;
        mergeSort(arr, left, mid); mergeSort(arr, mid + 1, right);
        fastMergeRanges(arr, left, mid, right);
    }
    static void quickSort(CommitNode** arr, int left, int right) {
        if (left >= right) return;
        int p = fastPartition(arr, left, right);
        quickSort(arr, left, p - 1); quickSort(arr, p + 1, right);
    }
};

inline int linearFindMaxSize(FileMeta* arr, int n) {
    int m = arr[0].size;
    for (int i = 1; i < n; i++) if (arr[i].size > m) m = arr[i].size;
    return m;
}
inline void linearCountingByDigit(FileMeta* arr, int n, int exp) {
    FileMeta* out = new (std::nothrow) FileMeta[n];
    if (!out) return;
    int count[10] = {0};
    for (int i = 0; i < n; i++) count[(arr[i].size / exp) % 10]++;
    for (int i = 1; i < 10; i++) count[i] += count[i - 1];
    for (int i = n - 1; i >= 0; i--) { int d = (arr[i].size / exp) % 10; out[count[d] - 1] = arr[i]; count[d]--; }
    for (int i = 0; i < n; i++) arr[i] = out[i];
    delete[] out;
}

struct LinearSort {
    static void countingSortBySize(FileMeta* arr, int n) {
        if (n <= 1) return;
        int mx = linearFindMaxSize(arr, n);
        int* count = new (std::nothrow) int[mx + 1]();
        FileMeta* out = new (std::nothrow) FileMeta[n];
        if (!count || !out) { delete[] count; delete[] out; return; }
        for (int i = 0; i < n; i++) count[arr[i].size]++;
        for (int i = 1; i <= mx; i++) count[i] += count[i - 1];
        for (int i = n - 1; i >= 0; i--) { int s = arr[i].size; out[count[s] - 1] = arr[i]; count[s]--; }
        for (int i = 0; i < n; i++) arr[i] = out[i];
        delete[] count; delete[] out;
    }
    static void radixSortBySize(FileMeta* arr, int n) {
        if (n <= 1) return;
        int mx = linearFindMaxSize(arr, n);
        for (int exp = 1; mx / exp > 0;) {
            linearCountingByDigit(arr, n, exp);
            if (exp > mx / 10) break;
            exp *= 10;
        }
    }
};
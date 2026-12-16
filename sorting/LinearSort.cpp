#include "LinearSort.h"

static int findMaxSize(FileMeta* arr, int n) {
    int maxSize = arr[0].size;
    for (int i = 1; i < n; i++) {
        if (arr[i].size > maxSize) {
            maxSize = arr[i].size;
        }
    }
    return maxSize;
}

void LinearSort::countingSortBySize(FileMeta* arr, int n) {
    if (n <= 1) return;

    int maxSize = findMaxSize(arr, n);
    int* count = new int[maxSize + 1];
    for (int i = 0; i <= maxSize; i++) {
        count[i] = 0;
    }

    for (int i = 0; i < n; i++) {
        count[arr[i].size]++;
    }
    for (int i = 1; i <= maxSize; i++) {
        count[i] += count[i - 1];
    }

    FileMeta* output = new FileMeta[n];
    for (int i = n - 1; i >= 0; i--) {
        int s = arr[i].size;
        output[count[s] - 1] = arr[i];
        count[s]--;
    }

    for (int i = 0; i < n; i++) {
        arr[i] = output[i];
    }

    delete[] count;
    delete[] output;
}

static void countingSortByDigit(FileMeta* arr, int n, int exp) {
    FileMeta* output = new FileMeta[n];
    int count[10] = {0};

    for (int i = 0; i < n; i++) {
        int digit = (arr[i].size / exp) % 10;
        count[digit]++;
    }
    for (int i = 1; i < 10; i++) {
        count[i] += count[i - 1];
    }
    for (int i = n - 1; i >= 0; i--) {
        int digit = (arr[i].size / exp) % 10;
        output[count[digit] - 1] = arr[i];
        count[digit]--;
    }
    for (int i = 0; i < n; i++) {
        arr[i] = output[i];
    }
    delete[] output;
}

void LinearSort::radixSortBySize(FileMeta* arr, int n) {
    if (n <= 1) return;

    int maxSize = findMaxSize(arr, n);

    for (int exp = 1; maxSize / exp > 0; ) {
        countingSortByDigit(arr, n, exp);

        if (exp > maxSize / 10) break;
        exp *= 10;
    }
   
}
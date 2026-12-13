#include "FastSort.h"

int FastSort::partition(CommitNode** arr, int l, int r) {
    long pivot = arr[r]->timestamp;
    int i = l - 1;
    for (int j = l; j < r; j++) {
        if (arr[j]->timestamp <= pivot) {
            i++;
            CommitNode* t = arr[i]; arr[i] = arr[j]; arr[j] = t;
        }
    }
    CommitNode* t = arr[i+1]; arr[i+1] = arr[r]; arr[r] = t;
    return i + 1;
}

void FastSort::quickSort(CommitNode** arr, int l, int r) {
    if (l < r) {
        int pi = partition(arr, l, r);
        quickSort(arr, l, pi - 1);
        quickSort(arr, pi + 1, r);
    }
}

void FastSort::merge(CommitNode** arr, int l, int m, int r) {
    int n1 = m - l + 1;
    int n2 = r - m;
    CommitNode** L = new CommitNode*[n1];
    CommitNode** R = new CommitNode*[n2];
    for (int i = 0; i < n1; i++) L[i] = arr[l + i];
    for (int j = 0; j < n2; j++) R[j] = arr[m + 1 + j];
    int i = 0, j = 0, k = l;
    while (i < n1 && j < n2) {
        if (L[i]->timestamp <= R[j]->timestamp) arr[k++] = L[i++];
        else arr[k++] = R[j++];
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];
    delete[] L;
    delete[] R;
}

void FastSort::mergeSort(CommitNode** arr, int l, int r) {
    if (l < r) {
        int m = (l + r) / 2;
        mergeSort(arr, l, m);
        mergeSort(arr, m + 1, r);
        merge(arr, l, m, r);
    }
}
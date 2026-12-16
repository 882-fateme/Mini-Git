#pragma once
#include "../datastructures/CommitNode.h"

class FastSort {
public:
    static void quickSort(CommitNode** arr, int l, int r);
    static void mergeSort(CommitNode** arr, int l, int r);
private:
    static int partition(CommitNode** arr, int l, int r);
    static void merge(CommitNode** arr, int l, int m, int r);
};
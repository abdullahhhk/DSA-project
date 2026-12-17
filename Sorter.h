// Sorter.h : sorting and searching on an array of Product pointers (Owner: Abdullah).
//   Bubble sort     O(n^2) time, O(1) space, stable. Fine for small or nearly sorted lists.
//   Insertion sort  O(n^2) worst, O(n) when already sorted, O(1) space, stable.
//   Merge sort      O(n log n) always, O(n) extra space, stable. Best for large lists.
//   Binary search   O(log n), needs the array sorted by the same key (we use ID).
// Every sort returns the number of comparisons, so the report can compare them on real data.
#pragma once
#include "Product.h"

enum SortKey { BY_NAME, BY_PRICE, BY_QUANTITY, BY_ID };

class Sorter {
    // true if a should come before b
    static bool before(const Product* a, const Product* b, SortKey key, bool ascending) {
        bool less, greater;
        switch (key) {
            case BY_NAME:     { string x = toLower(a->name), y = toLower(b->name); less = x < y; greater = x > y; break; }
            case BY_PRICE:    less = a->price < b->price; greater = a->price > b->price; break;
            case BY_QUANTITY: less = a->quantity < b->quantity; greater = a->quantity > b->quantity; break;
            default:          less = a->id < b->id; greater = a->id > b->id; break;
        }
        return ascending ? less : greater;
    }

    static void merge(Product** arr, Product** temp, int left, int mid, int right, SortKey key, bool asc, long& comps) {
        int i = left, j = mid + 1, k = left;
        while (i <= mid && j <= right) {
            comps++;
            if (before(arr[j], arr[i], key, asc)) temp[k++] = arr[j++];   // take right only if strictly before: stable
            else temp[k++] = arr[i++];
        }
        while (i <= mid) temp[k++] = arr[i++];
        while (j <= right) temp[k++] = arr[j++];
        for (int x = left; x <= right; x++) arr[x] = temp[x];
    }
    static void mergeSortRec(Product** arr, Product** temp, int left, int right, SortKey key, bool asc, long& comps) {
        if (left >= right) return;                     // base case: 0 or 1 element is sorted
        int mid = left + (right - left) / 2;
        mergeSortRec(arr, temp, left, mid, key, asc, comps);
        mergeSortRec(arr, temp, mid + 1, right, key, asc, comps);
        merge(arr, temp, left, mid, right, key, asc, comps);
    }

public:
    static long bubbleSort(Product** arr, int n, SortKey key, bool ascending = true) {
        long comps = 0;
        for (int pass = 0; pass < n - 1; pass++) {
            bool swapped = false;
            for (int i = 0; i < n - 1 - pass; i++) {
                comps++;
                if (before(arr[i + 1], arr[i], key, ascending)) {
                    Product* t = arr[i]; arr[i] = arr[i + 1]; arr[i + 1] = t;
                    swapped = true;
                }
            }
            if (!swapped) break;                       // already sorted: stop early
        }
        return comps;
    }

    static long insertionSort(Product** arr, int n, SortKey key, bool ascending = true) {
        long comps = 0;
        for (int i = 1; i < n; i++) {
            Product* current = arr[i];
            int j = i - 1;
            while (j >= 0) {
                comps++;
                if (!before(current, arr[j], key, ascending)) break;
                arr[j + 1] = arr[j];                   // shift the bigger one right
                j--;
            }
            arr[j + 1] = current;
        }
        return comps;
    }

    static long mergeSort(Product** arr, int n, SortKey key, bool ascending = true) {
        long comps = 0;
        if (n < 2) return 0;
        Product** temp = new Product*[n];
        mergeSortRec(arr, temp, 0, n - 1, key, ascending, comps);
        delete[] temp;
        return comps;
    }

    // Array must be sorted by ID ascending first.
    static Product* binarySearchById(Product** arr, int n, int id) {
        int low = 0, high = n - 1;
        while (low <= high) {
            int mid = low + (high - low) / 2;
            if (arr[mid]->id == id) return arr[mid];
            if (arr[mid]->id < id) low = mid + 1;
            else high = mid - 1;
        }
        return nullptr;
    }

    static const char* keyName(SortKey key) {
        switch (key) { case BY_NAME: return "name"; case BY_PRICE: return "price"; case BY_QUANTITY: return "quantity"; default: return "ID"; }
    }
};

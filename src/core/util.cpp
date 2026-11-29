#include "util.h"
#include <iostream>

using namespace std;

// check if character is space, tab or newline
bool isSpace(char ch) {
    switch (ch) {
        case ' ':
        case '\t':
        case '\r':
        case '\n':
            return true;
        default:
            return false;
    }
}

void printLine(char ch, int n) {
    for (int i = 0; i < n; i++) {
        cout << ch;
    }
    cout << "\n";
}

int clampInt(int val, int minVal, int maxVal) {
    int ans = val;
    if (ans < minVal) {
        ans = minVal;
    } else if (ans > maxVal) {
        ans = maxVal;
    }
    return ans;
}

void trimWhitespace(char* str) {
    if (!str) return;

    int start = -1;
    int end = -1;
    for (int i = 0; str[i] != '\0'; i++) {
        if (!isSpace(str[i])) {
            if (start == -1) {
                start = i;
            }
            end = i;
        }
    }

    if (start == -1) {
        str[0] = '\0';
        return;
    }

    int pos = 0;
    for (int i = start; i <= end; i++) {
        str[pos] = str[i];
        pos++;
    }
    str[pos] = '\0';
}

bool stringEquals(const char* a, const char* b) {
    if (!a || !b) {
        return (a == b);
    }

    // check lengths first so mismatched words exit quickly
    int lenA = 0;
    while (a[lenA] != '\0') lenA++;
    int lenB = 0;
    while (b[lenB] != '\0') lenB++;

    if (lenA != lenB) {
        return false;
    }

    for (int i = 0; i < lenA; i++) {
        if (a[i] != b[i]) {
            return false;
        }
    }
    return true;
}

void printHeader(const char* title) {
    cout << "\n";
    printLine('=', 48);
    cout << "  " << title << "\n";
    printLine('=', 48);
}

void clearScreen() {
    cout << "\n";
    printLine('-', 48);
}

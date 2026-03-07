/*
 * factorial.mc — Recursive factorial computation
 *
 * Demonstrates: recursive functions, if/else, comparison operators,
 *               arithmetic, function calls, printf extern
 */

extern void printf(int value);

int factorial(int n) {
    if (n <= 1) {
        return 1;
    } else {
        return n * factorial(n - 1);
    }
}

int main() {
    int i;
    i = 1;

    while (i <= 10) {
        int result;
        result = factorial(i);
        printf(result);
        i = i + 1;
    }

    return 0;
}

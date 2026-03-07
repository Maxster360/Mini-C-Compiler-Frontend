/*
 * fibonacci.mc — Iterative Fibonacci sequence
 *
 * Demonstrates: while loops, variable assignment, arithmetic,
 *               local variables, printf extern
 */

extern void printf(int value);

int fibonacci(int n) {
    if (n <= 0) {
        return 0;
    }
    if (n == 1) {
        return 1;
    }

    int prev;
    int curr;
    int temp;
    int i;

    prev = 0;
    curr = 1;
    i = 2;

    while (i <= n) {
        temp = curr;
        curr = prev + curr;
        prev = temp;
        i = i + 1;
    }

    return curr;
}

int main() {
    int i;
    i = 0;

    while (i < 15) {
        int fib;
        fib = fibonacci(i);
        printf(fib);
        i = i + 1;
    }

    return 0;
}

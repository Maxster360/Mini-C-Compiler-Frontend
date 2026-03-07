/*
 * hello.mc — Simple program demonstrating basic Mini-C features
 *
 * Demonstrates: variable declarations, arithmetic expressions,
 *               for loops, function definitions, printf extern
 */

extern void printf(int value);

int add(int a, int b) {
    return a + b;
}

int multiply(int x, int y) {
    int result;
    result = 0;
    int i;
    i = 0;

    while (i < y) {
        result = result + x;
        i = i + 1;
    }

    return result;
}

int main() {
    int sum;
    sum = add(10, 20);
    printf(sum);

    int product;
    product = multiply(6, 7);
    printf(product);

    int x;
    x = 1;
    while (x <= 5) {
        int squared;
        squared = x * x;
        printf(squared);
        x = x + 1;
    }

    return 0;
}

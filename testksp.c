#include <stdio.h>
#include <stdbool.h>

// Makro tanımları
#define TWO_POW(x, y) ((x) << (y))

#define HAS_MSB_SET(x) (((x) & (1 << (8 * sizeof(int) - 1))) ? true : false)
#define BIGGER(x, y) ((x) > (y) ? true : false)

int main(void) {
    // TWO_POW makrosunu test et
    int result_pow = TWO_POW(5, 4);
    printf("TWO_POW(5, 4) = %d\n", result_pow); // Beklenen çıktı: 5 << 4 = 80
    char a[10];
    char c=a[25];
    // HAS_MSB_SET makrosunu test et
    bool msb_set = HAS_MSB_SET(1000000);
    printf("HAS_MSB_SET = %s\n", msb_set ? "true" : "false");

    // BIGGER makrosunu test et
    bool is_bigger = BIGGER(5, 4);
    printf("BIGGER(5, 4) = %s\n", is_bigger ? "true" : "false");

    is_bigger = BIGGER(3, 4);
    printf("BIGGER(3, 4) = %s\n", is_bigger ? "true" : "false");

    return 0;
}


#include <stdio.h>
#include "f256_timer.h"
#include "out.h"

void benchmark(void);
void benchmark_name(void);
unsigned char benchmark_check(void);

#define MAIN int main()

MAIN
{
    unsigned int t;

    print("F256K Benchmark Suite" NEWLINE NEWLINE);

    benchmark_name();
    tod_init(0);
    tod_reset();
    benchmark();
    t = tod_get10();

    print(NEWLINE);
    benchmark_check();

    print(NEWLINE "Total time: ");
    print_int(t / 100, 0);
    print(".");
    print_int(t % 100, 2);
    print(" s" NEWLINE);

#if defined(LLVM)
    fflush(stdout);
#endif

    return 0;
}

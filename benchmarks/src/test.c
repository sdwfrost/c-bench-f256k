#include "test.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#if !defined(__FLOAT_MISSING)
#include <math.h>
#endif

#include "f256_timer.h"

#define EPSILON 0.01

void test(void);

#define MAIN int main()

MAIN
{
    unsigned int t;

    tod_init(0);
    tod_reset();

    test();

    t = tod_get10();

    printf(NEWLINE "Total time: %01d.%01d s" NEWLINE, t / 10, t % 10);

#if defined(LLVM)
    fflush(stdout);
#endif

    return 0;
}

void begin(const char *test)
{
    printf(NEWLINE "#%s", test);
}

void success(void)
{
    printf(" [OK]");
}

void failure(void)
{
    printf(" [FAIL]");
}

void missing()
{
    printf(" [MISS]");
}

void disabled()
{
    printf(" [OFF]");
}

char expect(char result)
{
    if (result)
    {
        success();
    }
    else
    {
        failure();
    }

    return result;
}

#if !defined(__FLOAT_MISSING)
char closeTo(float a, float b)
{
    float diff;

    while (a < -1.1 || a > 1.1)
        a /= 10.0;

    while (b < -1.1 || b > 1.1)
        b /= 10.0;

    diff = a - b;

    return diff >= -EPSILON && diff <= EPSILON;
}

char expectCloseTo(float a, float b)
{
    char result = expect(closeTo(a, b));

    if (!result)
    {
        printf(" (%f != %f)", a, b);
    }

    return result;
}
#endif

void randStr(const char *charset, char *str, size_t len)
{
    size_t charsetLen = strlen(charset);
    size_t i;

    for (i = 0; i < len - 1; i++)
    {
        /* some implementations of rand() return negative values */
        str[i] = charset[abs(rand()) % charsetLen];
    }

    str[len - 1] = '\0';
}

void randCharStr(char *str, size_t len)
{
    randStr("abcdefghijklmnopqrstuvwxyz", str, len);
}

void randDigitStr(char *str, size_t len)
{
    randStr("0123456789", str, len);
}

int randInt(int min, int max)
{
    /* some implementations of rand() return negative values */
    return min + (abs(rand()) % (max - min));
}

long randLong(long min, long max)
{
    /* some implementations of rand() return negative values */
    unsigned long value = ((unsigned long)(abs(rand()) & 0xFFFF) << 12) ^
                          ((unsigned long)(abs(rand()) & 0xFFFF) << 5) ^
                          (unsigned long)(abs(rand()) & 0xFFFF);

    return min + (value % (max - min));
}

unsigned long crc32(const unsigned char *data, unsigned int length)
{
    unsigned char extract;
    unsigned int i;
    unsigned char j;
    unsigned long crc;

    crc = 0;

    for (i = 0; i < length; i++)
    {
        extract = *data;
        crc ^= (((unsigned long)extract) << 24);

        for (j = 8; j; j--)
        {
            if ((crc & 0x80000000) != 0)
            {
                crc <<= 1;
                crc ^= 0x04c11db7;
            }
            else
                crc <<= 1;
        }
        data++;
    }

    crc ^= 0xffffffff;

    return crc;
}

#ifndef TEST_H
#define TEST_H

#include <stdio.h>
#include <stdlib.h>

/* Small on purpose. Swap for Unity or GoogleTest when a project outgrows it. */
#define CHECK(condition)                                                                           \
    do                                                                                             \
    {                                                                                              \
        if (!(condition))                                                                          \
        {                                                                                          \
            (void)printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                      \
            exit(EXIT_FAILURE);                                                                    \
        }                                                                                          \
    } while (0)

#endif

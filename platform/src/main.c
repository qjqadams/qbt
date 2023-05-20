#include <stdio.h>

#include "posix.h"

extern void posix_test_init(void);
int main(void)
{
    posix_loop_init();
    posix_test_init();
    posix_loop_execute();
	printf("exit loop\n");

	return 0;
}

#include <stdio.h>

#include "posix.h"

int main(void)
{
    posix_loop_init();
    posix_loop_execute();
	printf("exit loop\n");

	return 0;
}

#include <stdio.h>
#include <stdint.h>
#include "posix.h"

extern void host_main(void);
int32_t main(void)
{
    posix_loop_init();
    host_main();
    posix_loop_execute();
	printf("exit loop\n");

	return 0;
}

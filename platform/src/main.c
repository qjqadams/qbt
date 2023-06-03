#include <stdio.h>
#include "posix.h"

extern void host_main(void);
int main(void)
{
    posix_loop_init();
    host_main();
    posix_loop_execute();
	printf("exit loop\n");

	return 0;
}

#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include "platform.h"

extern void host_main(void);
int main(int argc, char **argv)
{
    platform_loop_init(argv[1]);
    host_main();
    platform_loop_execute();
	printf("exit loop\n");

	return 0;
}

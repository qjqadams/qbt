#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include "posix.h"

extern void host_main(void);
int main(int argc, char **argv)
{
    assert((argc > 1));

    posix_loop_init(argv[1]);
    host_main();
    posix_loop_execute();
	printf("exit loop\n");

	return 0;
}

#include <stdio.h>
#include "posix.h"

extern void hci_out_test(void);
extern void posix_test_init(void);
int main(void)
{
    posix_loop_init();
    hci_out_test();
    posix_loop_execute();
	printf("exit loop\n");

	return 0;
}

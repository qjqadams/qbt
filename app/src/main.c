#include "stdio.h"
#include "common1_ui.h"
#include "host_ui.h"
#include "app_ui.h"
#include "bt_app_ui.h"
#include "audio_app_ui.h"

int main(void)
{
	printf("this is main\n");

	return 0;
}


void posix_loop_init()
{
	// TODO: create pipe
	// TODO: open uart
	// TODO: init loop list
	// TODO: init timer list
}


static void btstack_run_loop_posix_execute(void) {
    fd_set descriptors_read;
    fd_set descriptors_write;
    
    while (btstack_run_loop_posix_exit_requested == false) {
        // collect FDs
        FD_ZERO(&descriptors_read);
        FD_ZERO(&descriptors_write);
		// TODO: set highest fd
        // int highest_fd = -1;
        FD_SET(ds->source.fd, &descriptors_read);
        FD_SET(ds->source.fd, &descriptors_write);

        // TODO: get next timeout
		// timeout
        // wait for ready FDs
        int res = select( highest_fd+1 , &descriptors_read, &descriptors_write, NULL, timeout);
        if (res < 0){
            log_error("btstack_run_loop_posix_execute: select -> errno %u", errno);
        }
        if (res > 0){
			// uart fd
            if (FD_ISSET(ds->source.fd, &descriptors_read)) {
            	// TODO: call handler    
			}
            // pipe fd
			if (FD_ISSET(ds->source.fd, &descriptors_write)) {
            	// TODO: xall handler    
			}
        }

        // TODO: process timers
    }
}



#include "stdio.h"
#include "common/common1_ui.h"
#include "host/host_ui.h"
#include "app/app_ui.h"
#include "app/bt_app_ui.h"
#include "app/audio_app_ui.h"

int main(void)
{
	printf("this is main\n");
	common1();
	host();
	app();
	bt_app();
	audio_app();

	return 0;
}

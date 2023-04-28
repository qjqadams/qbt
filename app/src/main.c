#include "stdio.h"
#include "common1_ui.h"
#include "host_ui.h"
#include "app_ui.h"
#include "bt_app_ui.h"
#include "audio_app_ui.h"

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

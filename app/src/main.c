#include "stdio.h"
#include "common1.h"
#include "host.h"
#include "app.h"
#include "bt_app.h"
#include "audio_app.h"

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

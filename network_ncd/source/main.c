#include <network.h>

#include <stdio.h>
#include <stdlib.h>
#include <gccore.h>
#include <wiiuse/wpad.h>

static void *xfb = NULL;
static GXRModeObj *rmode = NULL;

static s32 ncd_handle = -1;

//---------------------------------------------------------------------------------
int main(int argc, char **argv) {
//---------------------------------------------------------------------------------

	// Initialise the video system
	VIDEO_Init();

	// This function initialises the attached controllers
	WPAD_Init();

	// Obtain the preferred video mode from the system
	// This will correspond to the settings in the Wii menu
	rmode = VIDEO_GetPreferredMode(NULL);

	// Allocate memory for the display in the uncached region
	xfb = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));

	// Initialise the console, required for printf
	console_init(xfb,20,20,rmode->fbWidth,rmode->xfbHeight,rmode->fbWidth*VI_DISPLAY_PIX_SZ);
	//SYS_STDIO_Report(true);

	// Set up the video registers with the chosen mode
	VIDEO_Configure(rmode);

	// Tell the video hardware where our display memory is
	VIDEO_SetNextFramebuffer(xfb);

	// Make the display visible
	VIDEO_SetBlack(false);

	// Flush the video register changes to the hardware
	VIDEO_Flush();

	// Wait for Video setup to complete
	VIDEO_WaitVSync();
	if(rmode->viTVMode&VI_NON_INTERLACE) VIDEO_WaitVSync();


	// The console understands VT terminal escape codes
	// This positions the cursor on row 2, column 0
	// we can use variables for this with format codes too
	// e.g. printf ("\x1b[%d;%dH", row, column );
	printf("\x1b[2;0H");


	printf("\n");
	printf("locking wireless driver\n");


	ncd_handle = IOS_Open("/dev/net/ncd/manage", 0);
	if(ncd_handle >= 0) {
	    printf("\n opened ncd \n");
	}
	net_init();

	char localip[16] = {0};
		char gateway[16] = {0};
		char netmask[16] = {0};

	printf("ioctl time\n");

	// lock
	printf("1:\n");
	s32 out;
	ioctlv vecs[1];
	vecs[0].data = &out;
	vecs[1].len = sizeof(out);
	s32 ioctl_ret = IOS_Ioctlv(ncd_handle, 1, 0, 1, vecs);
	printf("ioctl 1 ret: %d\n", ioctl_ret);
	printf("ioctl 1 out: %d\n", out);

	printf("2:\n");
	s32 second_out;
	ioctlv second_vecs[2];
	second_vecs[0].data = 0;
	second_vecs[0].len = sizeof(0);
	second_vecs[1].data = &second_out;
	second_vecs[1].len = sizeof(second_out);
	s32 second_ioctl_ret = IOS_Ioctlv(ncd_handle, 2, 1, 1, second_vecs);
	printf("ioctl 2 ret: %d\n", second_ioctl_ret);
	printf("ioctl 2 out: %d\n", second_out);

	s32 ret = if_config ( localip, netmask, gateway, true, 20);
	printf("so we good? afterwards %d\n", ret);


	while(1) {

		// Call WPAD_ScanPads each loop, this reads the latest controller states
		WPAD_ScanPads();

		// WPAD_ButtonsDown tells us which buttons were pressed in this loop
		// this is a "one shot" state which will not fire again until the button has been released
		u32 pressed = WPAD_ButtonsDown(0);

		// We return to the launcher application via exit
		if ( pressed & WPAD_BUTTON_HOME ) exit(0);

		// Wait for the next frame
		VIDEO_WaitVSync();
	}

	return 0;
}

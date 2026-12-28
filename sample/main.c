//--------------------------------------------------------------------------
// I N C L U D E S
//--------------------------------------------------------------------------
//
#include "libps.h"
#include "cntrl.h"
#include "rumble.h"

//--------------------------------------------------------------------------
// D E F I N E S
//--------------------------------------------------------------------------


// screen resolution
//#define NTSC

#define SCREEN_WIDTH  512

#ifdef NTSC

#define SCREEN_HEIGHT 240

#else

#define SCREEN_HEIGHT 256

#endif

//--------------------------------------------------------------------------
// G L O B A L S
//--------------------------------------------------------------------------

int output_buffer_index;            // buffer index
GsOT world_ordering_table[2];       // ordering table headers
GsOT_TAG ordering_table[2][1<<1];   // actual ordering tables
PACKET gpu_work_area[2][24000];     // GPU packet work area
u_char prev_mode;					// previous code
int fnt_id[8];						// font id

extern short RumbleStatus[2];
extern unsigned char Pad_Config[2][8];
extern volatile int EmuFlag;

void InitGame( void );
void DeInitGame( void );
void UpdateScreen( void );


int main( void )
{


	InitGame();

// Init dual shock buffers.
	PadSetDualShockBuffer(0, buffer1); // Pad 1
	PadSetDualShockBuffer(1, buffer2); // Pad 2

	while(!DONE)
	{

// Pad 1 info
	FntPrint(fnt_id[0],"Pad 1: %x %x %x", buffer1->status, buffer1->type, buffer1->data.analog);
	if (buffer1->type == 0x41)
		{
		FntPrint(fnt_id[0]," MODE: DIGITAL");
		}

	if (buffer1->type == 0x73)
		{
		FntPrint(fnt_id[0]," MODE: ANALOG");
		}

// Rumble mode and emuflag value.
	FntPrint(fnt_id[0]," rumble mode: %d emuflag: %d", RumbleStatus[0], EmuFlag);


// Display led state and Dual Shock model. 1: DS1. 3: DS2.
		FntPrint(fnt_id[0],"\nlast queried config: %x %x %x %x %x %x %x %x", Pad_Config[0][0], Pad_Config[0][1], Pad_Config[0][2], Pad_Config[0][3], Pad_Config[0][4], Pad_Config[0][5], Pad_Config[0][6], Pad_Config[0][7]);



// Pad 2 info
	FntPrint(fnt_id[1],"\nPad 2: %x %x %x", buffer2->status, buffer2->type, buffer2->data.analog);
	if (buffer2->type == 0x41)
		{
		FntPrint(fnt_id[1]," MODE: DIGITAL");
		}

	if (buffer2->type == 0x73)
		{
		FntPrint(fnt_id[1]," MODE: ANALOG");
		}

	FntPrint(fnt_id[1]," rumble mode: %d", RumbleStatus[1]);

// Display led state and Dual Shock model. 1: DS1. 3: DS2.
		FntPrint(fnt_id[1],"\nlast queried config: %x %x %x %x %x %x %x %x", Pad_Config[1][0], Pad_Config[1][1], Pad_Config[1][2], Pad_Config[1][3], Pad_Config[1][4], Pad_Config[1][5], Pad_Config[1][6], Pad_Config[1][7]);


// Help
	FntPrint(fnt_id[2],"\n\n~c950X: basic rumble.");
	FntPrint(fnt_id[2],"\n~c595SELECT: query pad config.");
	FntPrint(fnt_id[3],"\n~c509TRIANGLE: enable dual shock rumble.");
	FntPrint(fnt_id[3],"\n~c905SQUARE, L2, R2: big (left) rumble.");
	FntPrint(fnt_id[3],"\n~c590CIRCLE: small (right) rumble.");
	FntPrint(fnt_id[4],"\n~c909L1: enable analog sticks.");
	FntPrint(fnt_id[4],"\n~c099R1: disable analog sticks.");
	FntPrint(fnt_id[4],"\n~c090SELECT + START: exit.");

// Pad 1 input

// Basic rumble. No config required.
	if( PAD_PRESS(buffer1,PAD_CROSS))
		{

		PadRumble(PAD1);

		if (RumbleStatus[0] == RUMBLESTATUS_BASIC)
			{
			FntPrint(fnt_id[5]," ~c990PAD 1 OLD RUMBLE.");
			}

		}

// Small rumble.
	if( PAD_PRESS(buffer1,PAD_CIRCLE) )
		{
		DS_Motors[0].Small = 0x01;
		if (RumbleStatus[0] == RUMBLESTATUS_DUAL)
			{
			FntPrint(fnt_id[5]," ~c990RIGHT PAD 1 MOTOR.");
			}
		}
	else
		{
		DS_Motors[0].Small = 0x00;
		}

// Big rumble.
	if( PAD_PRESS(buffer1,PAD_SQUARE) )
		{
		DS_Motors[0].Big = 0xff; // Max strength

		if (RumbleStatus[0] == RUMBLESTATUS_DUAL)
			{
			FntPrint(fnt_id[5]," ~c990LEFT PAD 1 MOTOR.");
			}
		}

	else if( PAD_PRESS(buffer1,PAD_L2) )
		{
		DS_Motors[0].Big = 0x70; // Low strength

		if (RumbleStatus[0] == RUMBLESTATUS_DUAL)
			{
			FntPrint(fnt_id[5]," ~c990LEFT PAD 1 MOTOR.");
			}
		}

	else if( PAD_PRESS(buffer1,PAD_R2) )
		{
		DS_Motors[0].Big = 0x90; // Mid strength.

		if (RumbleStatus[0] == RUMBLESTATUS_DUAL)
			{
			FntPrint(fnt_id[5]," ~c990LEFT PAD 1 MOTOR.");
			}
		}
	else
		{
		DS_Motors[0].Big = 0x00;
		}

// Set up dual shock vibration.
	if( PAD_PRESS(buffer1,PAD_TRIANGLE) )
		{

		PadSetActAlign(PAD1);

		}
// Switch to analog mode.
	if( PAD_PRESS(buffer1,PAD_L1) && buffer1->type != ANALOG_PAD && buffer1->type != CONFIG_MODE)
		{

		PadSetMainMode(PAD1, ANALOG_MODE, LOCK_OFF);

		}
// Switch to digital mode.
	if( PAD_PRESS(buffer1,PAD_R1) && buffer1->type != DIGITAL_PAD && buffer1->type != CONFIG_MODE)
		{

		PadSetMainMode(PAD1, DIGITAL_MODE, LOCK_OFF);

		}
/*
	if( PAD_PRESS(buffer1,PAD_L2) )
		{
		EnterConfigMode(PAD1);
		}

	if( PAD_PRESS(buffer1,PAD_R2) )
		{
		ExitConfigMode(PAD1);
		}
*/

// 
	if( PAD_PRESS(buffer1,PAD_SELECT) )
		{
		GetPadStatus(PAD1);
		}



// Pad 2 input


	if( PAD_PRESS(buffer2,PAD_CROSS) )
		{

		PadRumble(PAD2);

		if (RumbleStatus[1] == RUMBLESTATUS_BASIC)
			{
			FntPrint(fnt_id[5]," ~c990PAD 2 OLD RUMBLE.");
			}
		}

	if( PAD_PRESS(buffer2,PAD_CIRCLE) )
		{
		DS_Motors[1].Small = 0x01;

		if (RumbleStatus[1] == RUMBLESTATUS_DUAL)
			{
			FntPrint(fnt_id[5]," ~c990RIGHT PAD 2 MOTOR.");
			}
		}
	else
		{
		DS_Motors[1].Small = 0x00;
		}

	if( PAD_PRESS(buffer2,PAD_SQUARE) )
		{
		DS_Motors[1].Big = 0xff;

		if (RumbleStatus[1] == RUMBLESTATUS_DUAL)
			{
			FntPrint(fnt_id[5]," ~c990LEFT PAD 2 MOTOR.");
			}
		}

	else if( PAD_PRESS(buffer2,PAD_L2) )
		{
		DS_Motors[1].Big = 0x70; // Low strength

		if (RumbleStatus[1] == RUMBLESTATUS_DUAL)
			{
			FntPrint(fnt_id[5]," ~c990LEFT PAD 2 MOTOR.");
			}
		}

	else if( PAD_PRESS(buffer2,PAD_R2) )
		{
		DS_Motors[1].Big = 0x90; // Mid strength.

		if (RumbleStatus[1] == RUMBLESTATUS_DUAL)
			{
			FntPrint(fnt_id[5]," ~c990LEFT PAD 2 MOTOR.");
			}
		}
	else
		{
		DS_Motors[1].Big = 0x00;
		}

	if( PAD_PRESS(buffer2,PAD_TRIANGLE) )
		{
		PadSetActAlign(PAD2);
		}

	if( PAD_PRESS(buffer2,PAD_L1) && buffer2->type != CONFIG_MODE )
		{
		PadSetMainMode(PAD2, ANALOG_MODE, LOCK_OFF);
		}

	if( PAD_PRESS(buffer2,PAD_R1) && buffer2->type != CONFIG_MODE )
		{
		PadSetMainMode(PAD2, DIGITAL_MODE, LOCK_OFF);
		}

	if( PAD_PRESS(buffer2,PAD_SELECT) )
		{
		if ( GetPadStatus(PAD2) == VALID_RESPONSE )
			{
			if (RumbleStatus[1] == RUMBLESTATUS_BASIC) // Basic rumble. Big motor not configured yet.
				{
				RumbleStatus[1] = RUMBLESTATUS_NOCONFIG; // No rumble. Basic rumble is lost after entering config mode.
				}
			}
		}



//Dual Shock stuff.
	PadCheckDualShock(0); // Pad 1
	PadCheckDualShock(1); // Pad 2

	UpdateScreen();

	}// main loop



	DeInitGame();   // de-init the game

	return 0;      // success

}// end main


void InitGame( void )
{
	RECT HiResScreen = {0,0,640,512};
	int count;

	printf("Starting InitGame() \n");
	ClearImage(&HiResScreen, 0x00, 0x00, 0x00);

	// load in the font pattern
	FntLoad(960,256);
	printf("Fonts loaded: \n");

	fnt_id[0] = FntOpen(0,0,SCREEN_WIDTH, SCREEN_HEIGHT,0,255);
	fnt_id[1] = FntOpen(0,25,SCREEN_WIDTH, SCREEN_HEIGHT,0,255);
	fnt_id[2] = FntOpen(0,50,SCREEN_WIDTH, SCREEN_HEIGHT,0,110);
	fnt_id[3] = FntOpen(0,75,SCREEN_WIDTH, SCREEN_HEIGHT,0,200);
	fnt_id[4] = FntOpen(0,100,SCREEN_WIDTH, SCREEN_HEIGHT,0,110);
	fnt_id[5] = FntOpen(0,150,SCREEN_WIDTH, SCREEN_HEIGHT,0,210);
	fnt_id[6] = FntOpen(0,170,SCREEN_WIDTH, SCREEN_HEIGHT,0,110);
	fnt_id[7] = FntOpen(0,180,SCREEN_WIDTH, SCREEN_HEIGHT,0,110);;


	// save current video mode
	prev_mode = GetVideoMode();

	// init graphic mode
#ifndef NTSC
	SetVideoMode( MODE_PAL );
#else
	SetVideoMode( MODE_NTSC );
#endif
	printf("Set video mode complete: \n");

	// all reset, the drawing environment and display are initialised
	ResetGraph(0);

	GsInitGraph( SCREEN_WIDTH, SCREEN_HEIGHT,
			GsOFSGPU|GsNONINTER, 0, 0 );
	printf("Screen size setup complete: \n");

	// double buffer definition
	GsDefDispBuff( 0, 0, 0, SCREEN_HEIGHT );
	printf("Double buffer setup complete: \n");


//	GsDISPENV.screen.x = 6;
#ifndef NTSC
	GsDISPENV.screen.y = 16;
#endif
	GsDISPENV.screen.w = 255;
	GsDISPENV.screen.h = 255;

	// set up the ordering table handlers
	for( count=0; count < 2; count++ )
	{
		world_ordering_table[count].length = 1;
		world_ordering_table[count].org = ordering_table[count];
	}

	// initialises the ordering table
	GsClearOt( 0, 0, &world_ordering_table[output_buffer_index]);
	GsClearOt( 0, 0, &world_ordering_table[output_buffer_index+1]);
	printf("WOT is setup and complete: \n");

	GetPadBuf(&buffer1,&buffer2); 

	printf("Game setup is complete: \n");

}// end InitGame


void DeInitGame( void )
{

	// set previous video mode
	SetVideoMode( prev_mode );

	// current drawing is canvelled and the command queue is flushed
	ResetGraph(3);

	printf("Graphics flushed: \n");
	printf("Game now de-int: \n");

}// end DeInitGame


void UpdateScreen( void )
{

	int count;

	// get the active buffer
	output_buffer_index = GsGetActiveBuff();

	// sets drawing command storage address
	GsSetWorkBase((PACKET*)gpu_work_area[output_buffer_index]);

	// initialises the ordering table
	GsClearOt(0, 0, &world_ordering_table[output_buffer_index]);

	// rendering done here

	for( count =0; count <8; count++ )
		FntFlush(fnt_id[count]);


	// wait for all drawing to be completed
	DrawSync(0);

	// wait for vertical synchronisation
	VSync(0);    // 0: blocking until vertical synch occurs

	// swap double buffers, (changes the display buffer and drawing buffer)
	GsSwapDispBuff();

	// registers drawing clear command in OT (e.g. clear to black)
	GsSortClear(0x0, 0x0, 0x80,
			&world_ordering_table[output_buffer_index]);

	// start execution of the drawing command registered in OT
	GsDrawOt(&world_ordering_table[output_buffer_index]);



}// end UpdateScreen


//----------------------------------EOF-------------------------------------

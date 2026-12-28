
// Adapted from multitap.h:

//--------------------------------------------------------------------------
// File: multitap.h
// Description: Unofficial multiTap support for Net Yaroze
//
// license: as per psxsdk's license
// Author: Mike Garcia
// Date: Dec 4, 2020
//
// WARNING - PROVIDED WITH NO WARRANTY OF ANY KIND - USE AT YOUR OWN RISK!
// Tested with Sony's SCPH-1070E and MAD CATZ multitaps
// Original code modified from XaviDCR92's version of psxsdk: https://github.com/XaviDCR92/
// Also with info from: https://problemkaputt.de/psx-spx.htm#controllerandmemorycardmisc
//
// If this was useful (or not) say Hi at http://netyaroze-europe.com/Guestbook/
//
// QUICK NOTES:
// Works for 1 or 2 MultiTaps with controllers on both MT's
// Pads not plugged into a MT also work, but initMultiTap wont count them as MT, so two pads in port 1 and 2 will return zero, so use normal NY GetPadBuf, this is to handle 5 pads, ie MT + single pad setups
// Pads don't have to be connected sequentially, ie empty spaces between controllers is fine.
// All controllers must be working normally (unofficial analog pads can behave badly). Bad pads effect the others, putting faulty pads last or into own port may help.
// No memory card access is supported, but it doesn't block none multitap ports with a memcard, or the MT can be removed and mem card inserted etc.
//
// TODO: memcard support
// TODO: vibration support
// TODO: better error/disconnection checking
//
//--------------------------------------------------------------------------
/*
Info on config sequences obtained from:
http://www.problemkaputt.de/psx-spx.htm#controllersandmemorycards
https://github.com/RandomInsano/pscontroller-rs
https://github.com/SukkoPera/PsxNewLib/
https://github.com/MiSTer-devel/Retro-Controllers-USB-MiSTer/tree/master/JogConUSB
*/
//--------------------------------------------------------------------------

#define RUMBLE_C
#include "rumble.h"

//from: https://github.com/XaviDCR92/psxsdk-20150729/blob/d0493cff5d812edd73651e8b1fba8addb5b588c8/libpsx/src/pad.c#L49

#define PADSIO_DATA(x)			*((volatile unsigned char*)(0x1f801040 + (x<<4)))
#define PADSIO_STATUS(x)		*((volatile unsigned short*)(0x1f801044 + (x<<4)))
#define PADSIO_MODE(x)			*((volatile unsigned short*)(0x1f801048 + (x<<4)))
#define PADSIO_CTRL(x)			*((volatile unsigned short*)(0x1f80104a + (x<<4)))
#define PADSIO_BAUD(x)			*((volatile unsigned short*)(0x1f80104e + (x<<4)))

// Function for sending config sequences to controllers.

void QueryPAD(int pad_n, unsigned char *in, unsigned char *out, int len)
{
	volatile int x;
	volatile int y; // specified as volatile to not make busy loops get optimized out
	volatile int i;
	volatile unsigned char TempData;
//	volatile int EmuFlag = 0;

	PADSIO_MODE(0) = 0xD;
	PADSIO_BAUD(0) = 0x88;

	//mgarcia original code is swapped for multitap?? not sure but doesn't make sense
	//if(pad_n == 1) PADSIO_CTRL(0) = 0x3003; else PADSIO_CTRL(0) = 0x1003;

	if(pad_n == 1) PADSIO_CTRL(0) = 0x1003; else PADSIO_CTRL(0) = 0x3003;

	/*Get the initial command (usually 0x01 or 0x81)*/
	TempData = *in;

//	for(y=0;y<400;y++);	/*Slight delay before first transmission*/

	for(x = 0; x < len; x++)
	{
		/*Must use timeouts or else program hangs on emulators*/
//		if(!EmuFlag)
//		{
			for(y=0;y<1000;y++)
			{
				/*Wait for TX ready*/
				if(PADSIO_STATUS(0) & 4)break;
			}
//		}

		PADSIO_DATA(0) = *in;
		in++;

//		if(!EmuFlag)
//		{
			/*Check ACK only for Memory Cards*/
			if(TempData == 0x81 || x == 0)
			{
				for(y=0;y<2000;y++)
				{
					/*Check for ACK signal*/
					if(PADSIO_STATUS(0) & 128)break;
				}
			}

			for(i=0;i<100;i++)
			{
				/*Read RX status flag, required for Xebra*/
				if(PADSIO_STATUS(0) & 2)break;
			}
//		}

		*out = PADSIO_DATA(0);


		/*This is emulator, valid data was received without ACK, ePSXe and PCSX*/
//		if(x == 0 && y > 1900 && *out != 0xFF)EmuFlag = 1;

		// This byte 5A is not stored (and skipped) to match BIOS/net yaroze code, it's part of the controller info
//		if(x != 2)//mgarcia skip #2 command data return which is always 5A, NY format doesn't use this so it's skipped here
			out++;
	}

	PADSIO_CTRL(0) = 0;
}




//--------------------------------------------------------------------------------------------



// Basic pad rumble. No previous configuration required.

void PadRumble(short Pad_n)
{

QueryPAD(Pad_n+1, cmd_BasicRumble, cmd_ret[Pad_n], sizeof(cmd_BasicRumble) );

}


//--------------------------------------------------------------------------------------------


// Controllers must enter this status before sending configuration commands. Also called escape mode.

unsigned char EnterConfigMode(short Pad_n)
{
unsigned int i = 0;

QueryPAD(Pad_n+1, cmd_EnterConfigMode, cmd_ret[Pad_n], sizeof(cmd_EnterConfigMode) );
//VSync(0);


while(dsbuffer[Pad_n][1] != CONFIG_MODE)
	{
	i++;
	if (i > CMD_TIMEOUT)
		{
		return 0; // Most likely queried controller does not support config commands.
		}
	}


if (RumbleStatus[Pad_n] == RUMBLESTATUS_BASIC)
	{
	RumbleStatus[Pad_n] = RUMBLESTATUS_NOCONFIG;
	}

return cmd_ret[Pad_n][2];

}

//--------------------------------------------------------------------------------------------

// Leave config mode.

void ExitConfigMode(short Pad_n)
{
unsigned int i = 0;

QueryPAD(Pad_n+1, cmd_ExitConfigMode, cmd_ret[Pad_n], sizeof(cmd_ExitConfigMode) );
//VSync(0);

while(dsbuffer[Pad_n][1] == CONFIG_MODE)
	{
	i++;
	if (i > CMD_TIMEOUT)
		{
		return; // In this case, exitting config mode will be retried in function PadCheckDualShock.
		}
	}
}


//--------------------------------------------------------------------------------------------


// Keep track of manual mode changes. Controller enters config mode when pressing the ANALOG button after a config command has been sent.
// Pressing the ANALOG button again, controller becomes unresponsive. In these cases, controller is reconfigured in function PadCheckDualShock.

void PadSetPrevType(short Pad_n)
{

PrevPadType[Pad_n] = dsbuffer[Pad_n][1];

}


//--------------------------------------------------------------------------------------------


// Setup dual shock motors. Required before sending DS rumble commands and after switching beetween analog and digital modes.

unsigned char PadSetActAlign(short Pad_n)
{
short i = 0;
unsigned char OldStatus = cmd_ret[Pad_n][1];

if (EnterConfigMode(Pad_n) == VALID_RESPONSE)
	{
	RumbleStatus[Pad_n] = RUMBLESTATUS_DUAL;
	QueryPAD(Pad_n+1, cmd_SetupMotors, cmd_ret[Pad_n], sizeof(cmd_SetupMotors) );
//	VSync(0);

	while (OldStatus == cmd_ret[Pad_n][1])
		{
		i++;
		if (i > CMD_TIMEOUT)
			{
			break;
			}
		}

	ExitConfigMode(Pad_n);

	PadSetPrevType(Pad_n);

	return cmd_ret[Pad_n][2];
	}

return 0;

}


//--------------------------------------------------------------------------------------------

// Update value of big motor buffer, byte 4 of rumble sequence.

void BigMotorRumble(short Pad_n)
{

cmd_DSRumble[Pad_n][4] = DS_Motors[Pad_n].Big;

}

//--------------------------------------------------------------------------------------------

// Update value of small motor buffer, byte 3 of rumble sequence.

void SmallMotorRumble(short Pad_n)
{

cmd_DSRumble[Pad_n][3] = DS_Motors[Pad_n].Small;

}

//--------------------------------------------------------------------------------------------

// Query pad type and led status. Byte 4 is pad type. 1 = DualShock 1, 3 = DualShock 2. Byte 4 is led status. 0 = OFF, 1 = ON. Remaining bytes seem to be offsets.

unsigned char GetPadStatus(short Pad_n)
{

unsigned int i = 0;

if (EnterConfigMode(Pad_n) == VALID_RESPONSE)
	{

	QueryPAD(Pad_n+1, cmd_GetPadStatus, Pad_Config[Pad_n], sizeof(cmd_GetPadStatus) );
//	VSync(0);
	while(dsbuffer[Pad_n][3] == 0x00)
		{
		i++;
		if (i > CMD_TIMEOUT)
			{
			return 0;
			}
		}

	ExitConfigMode(Pad_n);

	return Pad_Config[Pad_n][2];
	}

return 0;

}


//--------------------------------------------------------------------------------------------

// Function for spinning the motors.

int ShakeDualShock(short Pad_n)
{

if ( DS_Motors[Pad_n].Small > 0x00 || DS_Motors[Pad_n].Big > 0x00 )
	{
	BigMotorRumble(Pad_n);
	SmallMotorRumble(Pad_n);
	QueryPAD(Pad_n+1, cmd_DSRumble[Pad_n], cmd_ret[Pad_n], sizeof(cmd_DSRumble[Pad_n]) );
	return 1;
	}

return 0;

}


//--------------------------------------------------------------------------------------------


// Mirror values of controller buffer for internal use.

void PadSetDualShockBuffer(short Pad_n, unsigned char *buffer)
{

dsbuffer[Pad_n] = buffer;

PadSetPrevType(Pad_n);

}


//--------------------------------------------------------------------------------------------

// Switch between analog and digital mode without pressing the ANALOG button. Also locks desired mode when requested.

unsigned char PadSetMainMode(int Pad_n, int Mode, int Lock)
{
unsigned char cmd_Mode[9]; // Command to be sent.
short i;
unsigned char OldStatus = cmd_ret[Pad_n][1];

if (EnterConfigMode(Pad_n) == VALID_RESPONSE)
	{
	if (Mode == DIGITAL_MODE) // Switch to digital mode.
		{
		for (i=0; i<9; i++)
			{
			cmd_Mode[i] = cmd_DisableAnalog[i];
			}
		}
	else // Switch to analog mode.
		{
		for (i=0; i<9; i++)
			{
			cmd_Mode[i] = cmd_EnableAnalog[i];
			}
		}

	if (Lock == LOCK_ON) // Disable manual mode change if requested. Pressing the ANALOG button whon't have any effect.
		{
		cmd_Mode[4] = 0x03;
		}

	QueryPAD(Pad_n+1, cmd_Mode, cmd_ret[Pad_n], sizeof(cmd_Mode) );
//	VSync(0);

	i = 0;
	while (OldStatus == cmd_ret[Pad_n][1])
		{
		i++;
		if (i > CMD_TIMEOUT)
			{
			break; // In case of error, function PadCheckDualShock should take care of it.
			}
		}


// Motor config is lost after switching modes. Configure again if they were enabled.
	if (RumbleStatus[Pad_n] == RUMBLESTATUS_DUAL)
		{
		i = 0;
		OldStatus = cmd_ret[Pad_n][1];

		QueryPAD(Pad_n+1, cmd_SetupMotors, cmd_ret[Pad_n], sizeof(cmd_SetupMotors) );

		while (OldStatus == cmd_ret[Pad_n][1])
			{
			i++;
			if (i > CMD_TIMEOUT)
				{
				break;
				}
		}

		}
	else
		{
		RumbleStatus[Pad_n] = RUMBLESTATUS_NOCONFIG;
		}

	ExitConfigMode(Pad_n);

	PadSetPrevType(Pad_n);

	return cmd_ret[Pad_n][2];
	}

return 0;

}


//--------------------------------------------------------------------------------------------

// Wake up the controller when pressing the ANALOG button after using config commands and also call the rumble function.

void PadCheckDualShock(short Pad_n)
{

// Reconfigure controller when user presses the ANALOG button or if for whatever reason pad is still in config mode.

if (dsbuffer[Pad_n][1] != PrevPadType[Pad_n] && RumbleStatus[Pad_n] != RUMBLESTATUS_BASIC)
	{
//printf("\nPad mode change detected.");

	if (RumbleStatus[Pad_n] == RUMBLESTATUS_DUAL)
		{
//printf("\nCase dual.");
		PadSetActAlign(Pad_n);
// Controller does not respond properly to config commands in this state and further configuration is required.
		if (dsbuffer[Pad_n][4] != 0x01)
			{
			PadSetActAlign(Pad_n);
			}
		}
	else
		{
//printf("\nCase noconfig.");
		GetPadStatus(Pad_n);
// Same as before, in this state, controller must be forced to leave config mode.
		ExitConfigMode(Pad_n);
		}

	if (dsbuffer[Pad_n][1] != CONFIG_MODE)
		{
		PadSetPrevType(Pad_n);
//printf("\nExited from config mode.");
		}


	}

// Update previous controller mode. It may seem redundant, but it's required to keep track of manual mode changes after using config commands.

else if (dsbuffer[Pad_n][1] != PrevPadType[Pad_n] && dsbuffer[Pad_n][1] != CONFIG_MODE)
	{
	PadSetPrevType(Pad_n);
	}

// Set rumble mode to basic when pad is disconnected.

else if (dsbuffer[Pad_n][0] == DISCONNECTED_PAD && (dsbuffer[Pad_n][1] != CONFIG_MODE) && RumbleStatus[Pad_n] != RUMBLESTATUS_BASIC)
	{
	RumbleStatus[Pad_n] = RUMBLESTATUS_BASIC;
	}

// Shake pad motors.

ShakeDualShock(Pad_n);

}

//--------------------------------------------------------------------------------------------

// Query pad info. 0: disconnected pad, 1: checking connection, 2: config commands not supported, 3: pad is unresponsive after using config commands and pressing the ANALOG button, 4: information being retrieved, 5: config command is being executed, 6: pad is dual shock and ready to receive config commands, 7: Unexpected behavior.

int PadGetState(int Pad_n)
{

if ( (dsbuffer[Pad_n][1] == 0x00 || dsbuffer[Pad_n][1] == 0xff) && dsbuffer[Pad_n][0] != DISCONNECTED_PAD)
	{
	return 1; // Checking connection.
	}

else if (dsbuffer[Pad_n][0] == DISCONNECTED_PAD)
	{

	if (EnterConfigMode(Pad_n) == VALID_RESPONSE)
		{
		ExitConfigMode(Pad_n);
		return 3; // Pad is unresponsive after using config commands and pressing the ANALOG button.
		}
	else
		{
// Try once more. If pad is unresponsive, first config command is not properly executed.
		if (EnterConfigMode(Pad_n) == VALID_RESPONSE)
			{
			ExitConfigMode(Pad_n);
			return 3; // Pad is unresponsive after using config commands and pressing the ANALOG button.
			}
		return 0; // There is no pad connected.
		}
	}

else if (dsbuffer[Pad_n][1] == CONFIG_MODE)
	{
	return 5; // Pad is in config mode.
	}

else if (GetPadStatus(Pad_n) == VALID_RESPONSE)
	{
	if (dsbuffer[Pad_n][3] == 0x00)
		{
		return 4; // Operation timed out while retrieveing information.
		}
	else
		{
		return 6; // Pad is a Dual Shock and it's ready to receive config commands.
		}
	}
else
	{
	return 2; // Pad does not support config commands.
	}

return 7; // This point should be unreachable.

}


//--------------------------------------------------------------------------------------------



// Not needed anymore. Below lines can be safely removed.

/*


void PrintDebugInfo(void)
{

//printf("\nPad type: %x", dsbuffer[0][1]);
//printf("\nPrevPadType: %x", PrevPadType[0]);
//printf("\nRumbleStatus: %x", RumbleStatus[0]);

printf("\ndsbuffer: %x %x %x %x %x %x %x %x", dsbuffer[0][0], dsbuffer[0][1], dsbuffer[0][2], dsbuffer[0][3], dsbuffer[0][4], dsbuffer[0][5], dsbuffer[0][6], dsbuffer[0][7]);
printf("\nret: %x %x %x %x %x %x %x %x", cmd_ret[0][0], cmd_ret[0][1], cmd_ret[0][2], cmd_ret[0][3], cmd_ret[0][4], cmd_ret[0][5], cmd_ret[0][6], cmd_ret[0][7]);

}


//--------------------------------------------------------------------------------------------

// Enable analog sticks without pressing the ANALOG button.

unsigned char PadSetAnalog(short Pad_n)
{

if (EnterConfigMode(Pad_n) == VALID_RESPONSE)
	{
	QueryPAD(Pad_n+1, cmd_EnableAnalog, cmd_ret[Pad_n], sizeof(cmd_EnableAnalog) );
	VSync(0);

	ExitConfigMode(Pad_n);

// Motor config is lost after switching modes. Configure again if it was enabled.
	if (RumbleStatus[Pad_n] == RUMBLESTATUS_DUAL)
		{
		PadSetActAlign(Pad_n);
		}
	PadSetPrevType(Pad_n);

	return cmd_ret[Pad_n][2];
	}

return 0;

}

//--------------------------------------------------------------------------------------------


// Disable analog sticks without pressing the ANALOG button.

unsigned char PadSetDigital(short Pad_n)
{

if (EnterConfigMode(Pad_n) == VALID_RESPONSE)
	{

	QueryPAD(Pad_n+1, cmd_DisableAnalog, cmd_ret[Pad_n], sizeof(cmd_DisableAnalog) );
	VSync(0);

	ExitConfigMode(Pad_n);

// Motor config is lost after switching modes. Configure again if it was enabled.
	if (RumbleStatus[Pad_n] == RUMBLESTATUS_DUAL)
		{
		PadSetActAlign(Pad_n);
		}

	PadSetPrevType(Pad_n);

	return cmd_ret[Pad_n][2];

	}

return 0;

}

*/

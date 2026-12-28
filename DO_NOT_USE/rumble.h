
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
https://github.com/sonik-br/PsxNewLib
https://github.com/MiSTer-devel/Retro-Controllers-USB-MiSTer/tree/master/JogConUSB
*/
//--------------------------------------------------------------------------


typedef struct
{
unsigned char Big; // Left motor.
unsigned char Small; // Right motor.
}DUALSHOCK_MOTORS;

#define RUMBLESTATUS_NOCONFIG 0 // Rumble disabled.
#define RUMBLESTATUS_BASIC 1 // Default value.
#define RUMBLESTATUS_DUAL 2 // 2 motors enabled

#define DIGITAL_PAD 0x41
#define ANALOG_PAD 0x73
#define CONFIG_MODE 0xF3 // Pad type reported when in config mode.
#define DISCONNECTED_PAD 0xFF // Reported value when no pad is plugged on queried port.
#define VALID_RESPONSE 0x5a // Value of byte 3 when querying pad which supports config mode.

#define CMD_TIMEOUT 15000 // Wait until config command has been executed, usually less than 13000. It should be faster than using VSync.

#define DIGITAL_MODE 0
#define ANALOG_MODE 1

// When locked, users can't switch between digital<->analog mode by pressing the ANALOG button.
#define LOCK_OFF 0
#define LOCK_ON 1

#ifdef RUMBLE_C

// This variable is used to detect changes from digital <-> analog and initialize the pads.
unsigned char PrevPadType[2];

// This will be used to confirm controller accepts config commands.
volatile unsigned char *dsbuffer[2];

// Vibration strength for small and big motor. One for each pad.
DUALSHOCK_MOTORS DS_Motors[2] = {
0x00, 0x00, 0x00, 0x00
};

// Store reply from controller. One for each pad. 
unsigned char cmd_ret[2][8];

// Same for storing pad type and config. Not used for now.
unsigned char Pad_Config[2][8];

// Dual shock rumble command. One for each pad.
unsigned char cmd_DSRumble[2][9] = {
// Pad 1
0x01, // Device access.
0x42, // Read input.
0x00, // Multitap switch.
0x00,0x00, // Byte 4 is small motor value, byte 5 is big motor value.
0x00,0x00,0x00,0x00, // Analog values.
// Pad 2
0x01, // Device access.
0x42, // Read input.
0x00, // Multitap switch.
0x00,0x00, // Byte 4 is small motor value, byte 5 is big motor value.
0x00,0x00,0x00,0x00 // Analog values.

};

short RumbleStatus[2] = {RUMBLESTATUS_BASIC, RUMBLESTATUS_BASIC};



// Config and rumble commands sent to the controllers.


// Basic rumble. No config required. Shake small motor.

unsigned char cmd_BasicRumble[] = {
			0x01, // Device access.
			0x42, // Read input.
			0x00, // Multitap switch.
			0x40,0x01, // Basic rumble. Only right (small) motor.
			0x00,0x00,0x00,0x00 // .
	};// 9 bytes sent


// Enter config mode (to enable analog mode, access to big motor and query pad info).

unsigned char cmd_EnterConfigMode[] = {
			0x01, // Device access.
			0x43, // Config mode
			0x00, // Multitap switch.
			0x01,0x00, // Enter config mode.
			0x00,0x00,0x00,0x00 // .
	};// 9 bytes sent

// Exit config mode.

unsigned char cmd_ExitConfigMode[] = {
			0x01, // Device access.
			0x43, // Config mode
			0x00, // Multitap switch.
			0x00,0x00, // Exit config mode.
			0x00,0x00,0x00,0x00 // .
	};// 9 bytes sent


// Turn on analog mode (red led). Enter config mode first.

unsigned char cmd_EnableAnalog[] = {
			0x01, // Device access.
			0x44, // Set led state
			0x00, // Multitap switch.
			0x01,0x00, // Switch on analog mode. Set byte 5 to 0x03 to lock status.
			0x00,0x00,0x00,0x00 // .
	};// 9 bytes sent

// Turn off analog mode. Enter config mode first.

unsigned char cmd_DisableAnalog[] = {
			0x01, // Device access.
			0x44, // Set led state
			0x00, // Multitap switch.
			0x00,0x00, // Switch off analog mode. Set byte 5 to 0x03 to lock status.
			0x00,0x00,0x00,0x00 // .
	};// 9 bytes sent

// Setup motors (Dual Shock only). Enter config mode first.

unsigned char cmd_SetupMotors[] = {
			0x01, // Device access.
			0x4D, // Setup motors.
			0x00, // Multitap switch.
			0x00,0x01, // Setup motors command.
			0xff,0xff,0xff,0xff // Unused offsets.
	};// 9 bytes sent


// Get LED status. Enter config mode first.

unsigned char cmd_GetPadStatus[] = {
			0x01, // Device access.
			0x45, // Get LED status.
			0x00, // Multitap switch.
			0x00,0x00, // .
			0x00,0x00,0x00,0x00 // .
	};// 9 bytes sent

#else

// Vibration strength for small and big motor. One for each pad.
extern DUALSHOCK_MOTORS DS_Motors[2];

#endif
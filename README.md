# Dual Shock rumble support for PlayStation Net Yaroze programs

The Net Yaroze library lacked vibration support on Dual Shock controllers. This short code provides access to both motors for easy implementation in your games.

According to http://www.problemkaputt.de/psx-spx.htm#controllersandmemorycards two rumble methods are available. The old method was used by the Japanese Dual Analog controller which only had one motor. The Dual Shock features legacy support for this rumble method as well as a new rumble system consisting on two motors, a small one as in the Dual Analog and a bigger motor with different spinning speeds.

---------------------------------------------------------

1. How to use this code.
2. Old rumble method.
3. New rumble method.
   3.1 Configuration.
   3.2 Small motor rumble.
   3.3 Big motor rumble.
4. Enable analog sticks.
5. Disable analog sticks.
6. Other functions.
   6.1 GetPadStatus.
   6.2 PadGetState.
7. Compatibility.
8. Known issues.
9. To do / Pending updates.
10. Summary.

---------------------------------------------------------

1. How to use this code.

Add the files rumble.c and rumble.h to your makefile as in the sample program. If only the old rumble method is going to be used that's enough, but if you also intend to use the big motor, the following line must be added to your source:

	#include "rumble.h"


---------------------------------------------------------


2. Old rumble method.

This method only uses the small motor, the right one. This motor has no configurable strength. To shake the controller on port one just add this line to your program:

	PadRumble(0);

Replace 0 by 1 if you want to send the rumble command to controller number two. And that's it, no previous configuration of any kind is required. However, no validation checks are performed either and for a good reason. This rumble method is disabled after sending configuration commands to the controller and when this happens, to re-enable it, the pad must be unplugged and plugged again. So, as long as none of the commands listed below are used, your controller will rumble by simply calling PadRumble(Pad_Number).

---------------------------------------------------------

3. New rumble method.

To obtain access to the big motor, the left one, the controller must be previously configured and thus, the old method stops working.

3.1 Configuration.

At the beginning of your program, before the main loop, but after calling GetPadBuf, the following lines must be included:

	PadSetDualShockBuffer(0, buffer1); // Pad 1
	PadSetDualShockBuffer(1, buffer2); // Pad 2 (only if required)

Being buffer1 the variable used when calling GetPadBuf.
Also, the following lines must be placed inside your main loop:

	PadCheckDualShock(0); // Pad 1
	PadCheckDualShock(1); // Pad 2 (only if required)

So your code should look like this:

	int main(){

	GetPadBuf(&buffer1,&buffer2);

	PadSetDualShockBuffer(0, buffer1); // Pad 1
	PadSetDualShockBuffer(1, buffer2); // Pad 2 (only if required)

	while(1)
		{

	// Rumble commands should go here.

		PadCheckDualShock(0); // Pad 1
		PadCheckDualShock(1); // Pad 2 (only if required)

		}

	return 0;

	}

Now, to actually set up the motors call the following function once:

	PadSetActAlign(0); // Pad 1
	PadSetActAlign(1); // Pad 2 (only if required)

This can be done inside a configuration menu or similar, but if you want the controller to be configured right after your program is launched, then a VSync(0) call is required since controller buffers take a while to get ready. This is how it should look like:


	GetPadBuf(&buffer1,&buffer2);

	PadSetDualShockBuffer(0, buffer1); // Pad 1
	PadSetDualShockBuffer(1, buffer2); // Pad 2 (only if required)

	VSync(0);

	PadSetActAlign(0); // Pad 1
	PadSetActAlign(1); // Pad 2 (only if required)

After that, both controllers are ready when reaching the main loop and will shake when receiving the proper signal.

---------------------------------------------------------

3.2 Small motor rumble.

The small motor is controlled through the value of the DS_Motors[Pad_Number].Small variable. As before, Pad_Number is replaced by 0 when querying controller on port 1 and replaced by 1 when using the second controller. The small motor spins when that variable is set to 0x01:

	DS_Motors[Pad_Number].Small = 0x01;

And it stops when it's set to 0x00 again:

	DS_Motors[Pad_Number].Small = 0x00;


---------------------------------------------------------

3.3 Big motor rumble.

Unlike the small motor, the left one does support different spinning speeds which produce stronger vibration the faster it turns.
The process is the same as with the small motor, using in this case the DS_Motors[Pad_Number].Big variable. Here, the range of values goes from 0x00 for stopping the motor to 0xff to obtain the fastest speed. Using very low values won't actually provide enough power to shake the controller. 

For a low shaking, use this code:

	DS_Motors[Pad_Number].Big = 0x70;

A medium rumble is obtained with:

	DS_Motors[Pad_Number].Big = 0x90;

And the strongest one can be reached with:

	DS_Motors[Pad_Number].Big = 0xff;

0x00 stops the big motor:

	DS_Motors[Pad_Number].Big = 0x00;

Combinations of DS_Motors[Pad_Number].Big and DS_Motors[Pad_Number].Small make both motors rumble at once.

---------------------------------------------------------

4. Enable analog sticks.

Instead of pressing the analog button on the controller, digital and analog modes can be switched through the PadSetMainMode function. This way, controllers can automatically go into analog mode without the need of user input. Just add this line to your code:

	PadSetMainMode(Pad_Number, ANALOG_MODE, LOCK_OFF);

As with the rumble configuration, a VSync(0) is required before this line to enable analog sticks right at the start of the program.
The third parameter allows or disallows users from manually going back to digital mode. LOCK_OFF means the current mode is not locked and pressing the analog button the controller goes back to digital mode. If LOCK_ON is used, the controller stays in that selected mode even after pressing the analog button. Users should be warned of this, because it may look as if the analog button is not working properly.

---------------------------------------------------------

5. Disable analog sticks.

This is achieved using the same function as before but replacing the second parameter.

	PadSetMainMode(Pad_Number, DIGITAL_MODE, LOCK_OFF);



---------------------------------------------------------

6. Other functions.

6.1 GetPadStatus.

If the controller supports configuration commands, its information is stored in the variable Pad_Config[Pad_number]. Simply call:

	GetPadStatus(Pad_Number);

Controller type is stored in the fourth byte. Pad_Config[Pad_number][3] should be 0x01 if the queried controller is a Dual Shock 1, or 0x03 in case the controller is a Dual Shock 2.

The sixth byte stores the led status. Its value is 0x00 when it's switched off and 0x01 when it's on. Bytes 5, 7 and 8 seem to be offsets used internally.

---------------------------------------------------------

6.2 PadGetState.

This function reports the status of the queried controller:

	PadGetState(Pad_number);

It returns 0 when no controller is connected, 1 when program is still checking connection, 2 if queried controller does not support configuration commands (old digital pads, neGcon, Dual Analog, mice), 3 if the controller has become unresponsive, 4 if the controller is busy and the operation timed out, 5 when the controller is in configuration mode (also called  escape mode) and 6 if the queried controller is a Dual Shock and it's ready to receive configuration commands.

It can be used to confirm the controller is a dualshock and omit further configuration otherwise:

	if ( PadGetState(Pad_number) == 6 )
		{

		PadSetActAlign(Pad_number);

		}

---------------------------------------------------------

7. Compatibility.

This code has been tested on actual consoles and different emulators. While compatibility is not perfect, these are the results obtained using emulators with rumble support:

- Epsxe with default input plugin:
It works, although the vibration strength is not accurate, it's a bit lower than it should. However, this plugin does not communicate properly with the controller and so the code triggers a flag to enable a cheat code. Users won't notice.
When testing your programs on Epsxe you should take into account that controller feedback is very unreliable. This emulator processes configuration commands without entering config mode first. Old rumble method still works after sending configuration commands and Dual Shock 1 pads are reported as Dual Shock 2 controllers.

- Epsxe with Harakiri plugin:
It works better. Vibration is stronger and its strength does not fluctuate as with the default plugin.

- Pcsx with harakiri plugin:
It works, but the strength is very weak. It improves when manually forcing the value of the EmuFlag variable to 1 but that leads to incompatibilities on other emulators.

- Pcsx Reloaded with default plugin:
Does not work properly. Old rumble method does not work at all. After enabling the new rumble method, the big motor works fine, but the small one doesn't. Oddly enough, the old rumble method does work when the new method has been enabled. This emulator is not very accurate anyway.

- Mednafen:
The feedback provided by this emulator is the closest to how the controller behaves on an actual console.

- Duckstation:
Pretty much like Mednafen.

In addition to these tests, other emulators without rumble support have been tried to ensure the code does not produce any unwanted behavior. So far, Xebra and No$psx didn't report any error.

If you modify the source, whenever possible test it on a real PlayStation using an official Dual Shock. When testing it on emulators, use an official bios. Avoid HLE or custom bios as their feedback is not reliable. Keep in mind that some third party controllers do not support different spinning speeds on the big motor, that is, it behaves just like the small one, its strength is the same no matter the value you feed it.


---------------------------------------------------------

8. Known issues.

When sending configuration commands (PadSetActAlign, PadSetMainMode, PadGetState, GetPadStatus) at least 3 VSync(0) calls are required. This produces a brief pause during gameplay. While these functions should be called from an options menu where this pause is almost unnoticeable, switching modes pressing the analog button requires the pad to be reconfigured again. The program does this automatically in the function PadCheckDualShock. This function monitorizes pad mode changes. According to http://www.problemkaputt.de/psx-spx.htm#controllersandmemorycards controllers go into an unresponsive state when pressing the analog button after using configuration commands. This is normal behavior. The use of VSyncs instead of other checks is to provide better compatibility on emulators at the expense of that slight break during gameplay.

Pad configuration is lost when controller is unplugged. This is the expected behavior. Your code should consider this situation and if you want to re-enable vibration and analog sticks after a controller is disconnected it should monitor pad status changes.

---------------------------------------------------------

9. To do / Pending updates.

Dual Shock support is mostly completed, at least until MultiTap support on emulators is achieved, which will probably require rewriting this source.

Many peripherals such as fishing rods and guitars are actually Dual Shock controllers in a different case so no further coding is required.

Support for analog buttons on Dual Shock 2 controllers and their exclusive rumble methods would be nice, but it all depends on how well documented their usage is.

Also, Jogcon support should be easy to implement considering the documentation available on other projects at github. In its current state, this code partially works on Jogcon controllers. The configuration sequence for switching on/off analog mode turns on/off the led on the Jogcon. Autocentering the dial and force feedback don't work yet, but it looks doable.

The No$psx documentation says it is unknown if re-enabling the old rumble method without unplugging the controller is possible. Actually, it is. The Net Yaroze boot disc program, MON.EXE, resets both controllers to their initial state after returning to the CIP screen. Controllers are switched to digital mode and old rumble method is restored without unplugging the pads. It is still unclear if it's done through an unknown configuration command or if there's a way to interrupt power supply to the controllers by software.

Vsync calls should be replaced by actual checks to confirm desired pad status but so far no satisfactory solution has been found. An alternate version of the library which only works on actual consoles is available inside the DO_NOT_USE folder.

---------------------------------------------------------

10. Summary


- void PadRumble(short Pad_n)

Makes pads vibrate using the old method. No configuration required.

Parameters:

	- Pad_n: Pad number, 0 for Pad1 and 1 for Pad2.

No return value.


- void PadSetDualShockBuffer(short Pad_n, unsigned char *buffer)

Mirrors value of pad buffers for internal use.

Parameters:

	- Pad_n: Pad number, 0 for Pad1 and 1 for Pad2.
	- *buffer: Pad buffer used in function GetPadBuf.

No return value.


- void PadCheckDualShock(short Pad_n)

Monitors manual mode changes after using configuration commands and wakes up the controller. Vibration signal is sent to controllers from this function too.

Parameters:

	- Pad_n: Pad number, 0 for Pad1 and 1 for Pad2.

No return value.


- unsigned char PadSetActAlign(short Pad_n)

Configures Dual Shock vibration. It is required to be called once.

Parameters:

	- Pad_n: Pad number, 0 for Pad1 and 1 for Pad2.

Return value: Third byte of response sent from controller when succesful. Zero when config mode can't be enabled.


- unsigned char PadSetMainMode(int Pad_n, int Mode, int Lock)

Switches between analog and digital mode without pressing the ANALOG button. Also locks desired mode when requested.

Parameters:

	- Pad_n: Pad number, 0 for Pad1 and 1 for Pad2.
	- Mode: DIGITAL_MODE for digital and ANALOG_MODE for analog.
	- Lock: LOCK_ON locks the led status, pressing the analog button won't switch modes. LOCK_OFF allows manual mode switches.

Return value: Third byte of response sent from controller when succesful. Zero when config mode can't be enabled.


- unsigned char GetPadStatus(short Pad_n)

Stores information regarding the queried controller in the variable Pad_Config[Pad_n]

Parameters:

	- Pad_n: Pad number, 0 for Pad1 and 1 for Pad2.

Useful values are:

	Pad_Config[Pad_n][3]: Dual shock Type. 1 means Dual shock 1. 3 is reported when a Dual Shock 2 is connected.
	Pad_Config[Pad_n][5]: Led status. 0 when led is OFF. 1 means led is ON.

Return value: Third byte of Pad_Config[Pad_number] when succesful. Zero when config mode can't be enabled.


- int PadGetState(int Pad_n)

Queries controller current state.

Parameters:

	- Pad_n: Pad number, 0 for Pad1 and 1 for Pad2.

Return value:
	0: Pad is disconnected.
	1: Checking connection.
	2: Controller does not support config commands. Old digital pads, mice, neGcon, Dual Analog, ...
	3: Pad is unresponsive after using config commands and pressing the ANALOG button.
	4: Time out while retrieving information.
	5: Pad is in config mode state.
	6: Pad is a dual shock and ready to receive config commands.


- DS_Motors[Pad_Number].Small

The small motor spins when that variable is set to 0x01:

	DS_Motors[Pad_Number].Small = 0x01;

And it stops when it's set to 0x00 again:

	DS_Motors[Pad_Number].Small = 0x00;

PadSetActAlign must be called once before or else it won't work.


- DS_Motors[Pad_Number].Big

For a low shaking of the big motor, set this variable to 0x70:

	DS_Motors[Pad_Number].Big = 0x70;

A medium rumble is obtained with 0x90:

	DS_Motors[Pad_Number].Big = 0x90;

And the strongest one can be reached with 0xff:

	DS_Motors[Pad_Number].Big = 0xff;

0x00 stops the big motor:

	DS_Motors[Pad_Number].Big = 0x00;

PadSetActAlign must be called once before or else it won't work.

---------------------------------------------------------

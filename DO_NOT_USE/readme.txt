
This version of the code only works on actual consoles. It is optimized to wait until the desired pad status is reached instead of using VSync after sending configuration commands. A variable is used to detect timeouts which is set at 15000 units. The PlayStation usually takes between 12000 and 13000 units to detect pad status changes. Emulators, however use different timings each one. Even worse is that in emulators with plugin support, this timing changes depending on the input plugin used.

Some examples:

Epsxe with harakiri plugin: between 8000 and 9000.

Xebra: more than 13000.

pcsx with harakiri plugin: between 7000 and 9000.

mednafen: between 4000 and 5000. Sometimes between 1000 and 2000.

No$psx: between 7000 and 8000. Seldom more than 8000.


Adding exceptions fixes the timing on a certain emulator but another one stops working. Controllers become unresponsive or the command is ignored. Emulation feedback is not reliable because even if according to the program the controller reports the desired status, it is not actually ready. That's why I had to use VSync to obtain a higher level of compatibility.

Last updated March 28, 2005
Copyright Kwame Alexander

#include <std_disclaimer.h>

"I do not accept responsibility for any effects, adverse or otherwise, 
that this code may have on you, your computer, your sanity, your dog, 
and anything else that you can think of. Use it at your own risk." 

3DTestF.exe runs the game fullscreen.
3DTestW.exe runs the game in a window.
This was compiled for stupid Windows XP, but I want to do Linux and Mac ports.

Controls
--------

     Button                            Effect
------------------  -----------------------------------------------
Left/Right          Turn left or right
Up/Down             Go forward or back
Space               Jump
Shift + Up/Down     Look up or down
Shift + Left/Right  Strafe
Control + Up/Down   Fly up or down
Alt                 Get close to someone or something and find out!
W                   Walk
R                   Run
Q                   Increase frameskip (for speed)
A                   Decrease frameskip (for smoothness)
.                   Increase ambient light
,                   Decrease ambient light
ESC                 Exit game 
1                   FPS Camera
2                   Centre of the Room Camera
3                   Corner of the Room Camera
4                   GTA Camera
5                   Contra 3 Camera
6                   Practical Camera

If I've forgotten anything, let me know.
Moshi, boku wa nanika o wasurete shimattara, oshiete kudasai.
Se mi forgesus io, diru al mi.

Updates / Changes
-----------------

2005/03/28
Mass and elasticity added to Physics module
Moving Light fixed (Needed Physics and a new station.rm_)
Grid Module absorbed by Physics
Collisions working
Hitting other Avatars works (and is fun!)
Able to adjust ambient light
Fixed GFX_Blit_Text
If frameskip or ambient light level is changed, a message pops up
Fixed strafing
Fixed Infodesk unpassable area (Now possible to beat up Teller!)
Fixed problem with adjusting pitch angle for FPS camera
The Ticket Booth is now an Avatar

2005/03/27
Decided to record changes here
Physics added
Only Player is loaded in Engine module
Centres of polygons with more than three faces have been adjusted
Killed a few bugs
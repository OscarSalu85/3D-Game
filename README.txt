=====================================================================
 ReaperNet
=====================================================================

1. DEVELOPERS
---------------------------------------------------------------------
 Name                    NIA            Email
 ----------------------  -------------  --------------------------------
 Oscar Salueña Pujolràs   285547        oscar.saluena01@estudiant.upf.edu
 Noel Tuset Zapata        285478        noel.tuset01@estudiant.upf.edu

2. WHO CODED WHAT
---------------------------------------------------------------------
 Oscar Salueña
  - UI and menus: main menu, options menu, UI class and the UI JSON data
    (ui.cpp, data/UI/*.json)
  - Levels and game flow: Game_Level / Menu_Level / Intro_Level /
    Tutorial_Level, intro and skip buttons (level.cpp, game.cpp)
  - In-game console / terminal feedback panel (console.cpp)
  - Hackable object system: tabs, password entry, config files,
    functions and the puzzle content in ho.json (hackeableobject.cpp)
  - Rendering: cel shading shader (cel_shading.fs), security camera 
    and VCR camera views
  - Scene: Modeling and texturing of all in-game models including the 
    Target and scene layout with Blender
  - Story / writing: intro dialogue, in-game mails, puzzle design, lore
    and game concept writting.
  - First version of the target's AI (automata)

 Noel Tuset
  - Hackable object interaction: entitymesh link to hackable objects, 
    interaction of the respective meshes
  - Target behaviour and AI: state machine, pathfinding, reactions to
    the VCR and the fan (target.cpp, data/automata1.json)
  - Animations: target walking / sitting / carrying animations and tweaks
  - Audio: sound effects (typing, walking, bump, fan, camera clicks),
    background theme and volume balancing
  - Gameplay polish: screen shaking, VCR camera adjustment
  - Scene fixes and model arrangement; contributions to the hackable
    object logic and to the Target / Game_Level code

 Shared
  - Overall design, puzzle chain, bug fixing, testing

3. AI USAGE
---------------------------------------------------------------------
 Tool(s) used: Gemini / Claude 
  - Cleanup and further implementation of the 1st version of Target's AI - Oscar and Noel with Gemini (level.h, level.cpp, target.h, target.cpp)
  - Shader implementation - Oscar with Gemini (cel_shading.fs)
  - Implementation of Reading Intro from Json and rendering it - Oscar with Gemini (level.h, level.cpp, intro.h)
  - First Version of README from GitHub history - Oscar with Claude (README.txt)
  - Implementation of Matrix effect on UI - Oscar with Gemini (game.h, game.cpp)
  - Troubleshooting with camera adjustment - Noel with Gemini (hackeableobject.cpp)
 

4. VIDEO
---------------------------------------------------------------------
 [TODO: YouTube link]

5. HOW TO PLAY
---------------------------------------------------------------------
 STORY
 An anonymous client hires you, the hacker ReaperNet, to kill a man
 called Bob without touching him. You have remote access to the devices
 in his lab: a security camera, his PC, a ceiling fan and a robot
 vacuum cleaner (VCR). Read his mails, change the device settings and
 trigger device functions to find the chain of events that gets rid
 of him.

 SCREEN LAYOUT
 - Top two thirds: the 3D view (what the active camera sees).
 - Bottom third: your hacking terminal with the hackable objects and
   the feedback console on the right.

 THE TERMINAL
 - accessible objects: list of connected devices. Green = open,
   red = locked (needs a password).
 - content: read mails/notes for clues and edit config files using
   the << / >> buttons.
 - functions: trigger real-world actions (access the camera, toggle
   the fan, control the robot).
 - Locked device: type the password on the keyboard and click Send.
 - The console shows live feedback of what you do and what happens.

 CONTROLS
 - Mouse (left click): operate the terminal (tabs, devices, buttons).
 - Security camera: WASD / arrow keys rotate, Q / E zoom.
 - Vacuum robot (VCR): WASD / arrow keys drive it and bump objects.
 - ESC: quit the game.
 There is an in-game tutorial (3 slides) reachable from the main menu.

 GOAL
 Combine the clues from the mails, the config changes and the device
 functions to eliminate the target. Experiment until you find the
 right chain of events. When the target dies the level restarts
 after a short delay.



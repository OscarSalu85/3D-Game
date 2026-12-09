=====================================================================
 ReaperNet
 3D Game - Videogame Development course, Universitat Pompeu Fabra
 Built on the TJE Framework (C++ / SDL2 / OpenGL), BASS for audio
=====================================================================

1. DEVELOPERS
---------------------------------------------------------------------
 Name                    NIA            Email
 ----------------------  -------------  --------------------------------
 Oscar Salueña Pujolràs   285547        oscar.saluena01@estudiant.upf.edu
 Noel Tuset Zapata        285478        [TODO: UPF email]  (GitHub: zlooper23)

2. WHO CODED WHAT
---------------------------------------------------------------------
 (DRAFT inferred from the git history - please correct before submitting)

 Oscar Salueña
  - UI and menus: main menu, options menu, UI class and the UI JSON data
    (ui.cpp, data/UI/*.json)
  - Levels and game flow: Game_Level / Menu_Level / Intro_Level /
    Tutorial_Level, restart on death, intro and outro screens, skip
    buttons (level.cpp, game.cpp)
  - In-game console / terminal feedback panel (console.cpp)
  - Hackable object system: tabs, password entry, config files,
    functions and the puzzle content in ho.json (hackeableobject.cpp)
  - Rendering: cel shading shader (cel_shading.fs), render-to-texture
    for the security camera and VCR camera views
  - Scene: scene parser, Blender exporters (scene_exporter.py,
    camera_exporter.py), scene decoration and layout
  - Story / writing: intro dialogue, in-game mails
  - First version of the target's AI (automata)

 Noel Tuset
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

 NOTE: some files in src/ (camera, animation, audio, mesh, texture,
 shader, framework.cpp, coldet, pathfinder, json, etc.) come from the
 course's TJE Framework, not from us. [TODO: confirm which parts of
 audio.cpp / camera.cpp / animation.cpp were provided vs. extended.]

3. AI USAGE
---------------------------------------------------------------------
 [TODO - be honest, fill in with your real usage]
 Tool(s) used: [ChatGPT / Claude / Copilot / none]
 What for:     [e.g. debugging, explaining framework code, writing
                helper functions such as text wrapping, drafting this
                README...]
 Where:        [files / functions]
 What was NOT AI-generated: [e.g. game design, puzzle chain, story,
                             scene, models, animations, sounds...]

4. VIDEO
---------------------------------------------------------------------
 [TODO: YouTube link]
 (Windows key + G / OBS)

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
 - Mouse wheel / Y I K H U J : debug light controls and speed (see
   note in section 6).
 - Middle mouse button: lock / unlock the mouse cursor.
 - ESC: quit the game.
 - F1: reload shaders (development).
 There is an in-game tutorial (3 slides) reachable from the main menu.

 GOAL
 Combine the clues from the mails, the config changes and the device
 functions to eliminate the target. Experiment until you find the
 right chain of events. When the target dies the level restarts
 after a short delay.

6. OTHER COMMENTS
---------------------------------------------------------------------
 - Run the executable from the project folder (not from build/) so the
   data/ paths resolve. bass.dll must be next to the executable.
 - Build: mkdir build && cd build && cmake ..   (see README.md for the
   per-platform framework instructions).
 - Debug keys Y/I/K/H/U/J move the scene light; left from development.
 - The Game Design Document is ReaperNet-GDD-285547-285478.pdf.
   Visual references: Ghost Trick (cel shading), Hacknet and Cyberpunk
   2077 (hacking UI). Gameplay references: Hacknet, Ghost Trick, Hitman.
 - [TODO: known bugs, anything unfinished, credits for assets / sounds
   / music / textures that are not yours.]

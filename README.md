# Camera

A mod for EdgeOfTimeRecomp's 2.0 update. Other views while you play, such as first person, camera positions of your own,
a stopped game that you move on step by step, and an entry in the pause menu to look at the hero from all sides and play
his animations.

## While you play

| | Keyboard | Controller |
|---|---|---|
| Change the view | G | directional pad right |
| Back to the normal view | N | directional pad down |
| Lock the camera where it is, and let it go | B | directional pad left |

The views are normal, close-up, over the shoulder, first person, second person from the front, far, and from above. The
game remembers the one you chose. After them comes your own one, once you have set it in the pause menu. In all of them
the camera stays as it is during attacks, and only the normal view has the zooms of the game.

## In cutscenes

The scene goes on while you look at it from somewhere else. When it is over, the camera is as it was before.

| | Keyboard | Controller |
|---|---|---|
| Free camera, and back to the one of the scene | B | directional pad left |
| Fly it | W A S D, mouse | left stick, right stick |
| Higher and lower | E / Q | right / left trigger |
| Hold it still, and let it go | F | X |
| Change the view of him, all but first person | G | directional pad right |
| Back to the camera of the scene | N | directional pad down |

You can also pause the scene and choose **Camera**. The free camera stays where you put it when you go on.

## Step by step

Stop the game at any moment, while you play or in a cutscene. Choose what is pressed next, and move the game on one step
at a time, a sixtieth of a second. The camera is yours meanwhile, with the same buttons as in cutscenes.

| | Keyboard | Controller |
|---|---|---|
| Stop the game | F2, or F1 to choose a button at once | pause, choose **Camera**, then LB or RB |
| Choose a button: the next one you press is for the game | F1 | left shoulder |
| One step, or hold it to go on slowly | F2 | right shoulder |
| Let go of all that you chose | R | Select |
| Hide the display | H | right stick click |
| Play on | Esc | B |

A button that you only tap goes down with the next step and up again. Hold it for a moment while you choose it, and it
stays down until you choose it again. A direction of a stick, or W A S D, stays until you choose another one. You can
press several at once. Esc ends the choice without one.

## In the pause menu

Pause the game and choose **Camera**. The list has all views, and the picture shows each one as it is while you play.
Under them are two of your own:

- **One Position**: the camera is always there, also when he stands still.
- **Two Positions**: one for playing, and one that is zoomed in when he stands still. Left and right switch between
  them, and you set each one.

Set their distance, side and height, and they stay so when you play on. Turning around him is only for looking.

| | Keyboard | Controller |
|---|---|---|
| Choose a view | up / down | directional pad |
| Regular or zoomed in, with Two Positions | left / right | directional pad |
| Turn around him | mouse | right stick |
| Closer and farther | mouse wheel, W / S | left stick up / down |
| To the side | A / D | left stick left / right |
| Higher and lower | E / Q | right / left trigger |
| Keep the distance, side and height as One Position, or lock the free camera | F | X |
| Free camera, and back | F5 | Y |
| Everything back to normal | R | Select |
| Open and close the animations | Tab | left stick click |
| Show the data: area, coordinates, health ... | T | |
| Hide the data, then the whole display | H | right stick click |
| Back to the pause menu | Esc | B |

A free camera that you lock stays where it is when you play on, and looks after him.

While the animations are open, the arrows only choose one:

| | Keyboard | Controller |
|---|---|---|
| Choose an animation | up / down | directional pad |
| Choose a group | left / right | directional pad |
| Play and pause | Space | A |
| Back and forward, step by step | Z / X | left / right shoulder |
| Slow motion | V | |
| His own pose again | C | X |

You can change the keys and buttons in **Options > Controls > Configure Buttons**, and the distances and the game's own
close-up in **Options > Mods**.

## Install

Put the folder `reeot_camera` from the [latest release](../../releases/latest) into the folder `mods` of the game.

## Build

```powershell
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DREEOT_DIR=<source of the game>
cmake --build build
```

The mod is then in `build/mods/reeot_camera`. [src/main.cpp](src/main.cpp) makes the pak from the code of the mod.
[src/choice.cpp](src/choice.cpp) has the views, [src/view.cpp](src/view.cpp) puts the lens there,
[src/lock.cpp](src/lock.cpp) has the lock, [src/scene.cpp](src/scene.cpp) the camera in cutscenes,
[src/still.cpp](src/still.cpp) the stopped game, and
[src/screen.cpp](src/screen.cpp) the entry in the pause menu.
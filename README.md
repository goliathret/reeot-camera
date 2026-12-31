# Camera

A mod for EdgeOfTimeRecomp's 2.0 update. Other views while you play, such as first person, camera positions of your own,
and an entry in the pause menu to look at the hero from all sides and play his animations.

## While you play

| | Keyboard | Controller |
|---|---|---|
| Change the view | G | directional pad right |
| Back to the normal view | N | directional pad down |
| Lock the camera where it is, and let it go | B | directional pad left |

The views are normal, close-up, over the shoulder, first person, second person from the front, far, and from above. The
game remembers the one you chose. After them comes your own one, once you have set it in the pause menu.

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
[src/lock.cpp](src/lock.cpp) has the lock, and [src/screen.cpp](src/screen.cpp) the entry in the pause menu.
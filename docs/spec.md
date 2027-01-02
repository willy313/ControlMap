# Control Map: specification

## 1. What it is for

A Clickteam Fusion 2.5+ extension that remembers which input belongs to which action. Events ask about "jump", never about a key.

- The player can change the controls, and the developer needs only a few events for it.
- One player.
- Windows first. The rules are separate from Windows, so that HTML5 and Mac can follow.
- It does not read gamepads. Events pass their state from SDL Object.

**Not included:** several players, keys by their place on the keyboard, reading gamepads, pictures of buttons.

## 2. Not a keylogger

Read keys only while the game window is active. No system-wide keyboard hooks. Read only assigned keys, and other keys only
while waiting for a new one. Never keep or save a history of keys.

In detail: when the waiting ends, the inputs that are held down at that moment are followed until they are released, and then
forgotten. The debugger shows actions, never keys. A message about a refused input does not name the input.

## 3. Objects

One object is one set of actions. For other controls, such as driving, the developer adds another object.

- Two actions of an object can't have the same input. Actions of different objects can.
- All objects of an application share three things: the waiting (while one waits, none responds), the state of the gamepad
  (passed to one object, used by all), and the device used last.
- The player's choices stay when the frame changes, for each object by its name, until the application ends.
- A sub-application has its own.

## 4. Inputs

The names are fixed and in English. They are what events, windows and saved texts use. The [user guide](user-guide.md) lists them.

- **Keys:** the letter or digit on the key. Keyboards with other alphabets use the Latin letter of the key. Keys without one of
  the names, such as ö, are refused.
- **Gamepad:** by position, in SDL's order of buttons and axes. A stick or trigger is pressed above 50 % and released below 35 %.
- **Gamepad state:** what is passed during a loop counts in the next one. If nothing is passed, all its inputs are released.
- **Not ticked in a new object:** backspace, insert, delete, start.
- **Escape** cancels the waiting. The player can never choose it, but it can be a fixed input.

## 5. The editor

The Properties panel has two buttons. A double-click on the object opens the Actions window.

### Edit inputs

Two lists with ticks, *Keyboard and mouse* and *Gamepad*, each with *Select all* and *Select none*, and *Restore defaults*. The
player can choose the ticked inputs. Fixed inputs can use any input.

### Edit actions

A table with the columns *Action*, *Keyboard and mouse*, *Gamepad* and *Fixed inputs*, and the buttons *Add*, *Rename* and *Remove*.

- *Keyboard and mouse* and *Gamepad* are the defaults that the player can change. `none`: the player can't choose an input there.
- Fixed inputs always work. The player can't change them.
- A click on an input opens a small window: press a key, or choose from the list. Enter and Escape close it, so these two are
  chosen in the list. Without a mouse: the arrow keys choose a cell, and the space bar opens it.

The line at the bottom explains the chosen cell, or tells about a problem. With a problem, OK does not close the window:

- Two actions have the same input or the same name.
- A default is not ticked in the Inputs window.

## 6. Menus

`extension/menus.py` has all texts. The menus of a new version keep the numbers of the old one.

| Actions | |
| --- | --- |
| Wait for a new input | For an action. Nothing happens while the input chosen last is still held down, so that the same click can't start it again |
| Cancel waiting | The action keeps its input |
| Reset to defaults | For all actions of the object |
| Load button layout | Starts from the defaults, then sets what is in the text. Skips what does not fit any more |
| Set gamepad buttons | A bit for each button |
| Set gamepad sticks and triggers | Six numbers, -32768 to 32767 |

| Conditions | |
| --- | --- |
| Action was pressed | True for one loop, with the first input that goes down |
| Action is held down | While at least one input is down |
| Action was released | True for one loop, with the last input that goes up |
| Input was changed | Runs once after the player has chosen another input, also when two actions swap, and once after *Reset to defaults* |
| Input was refused | Runs when the player presses an input that can't be chosen |
| Is waiting for an input | For an action, or with an empty name for any |
| Player switched device | Runs when *Get last used device* changes |

| Expressions | |
| --- | --- |
| `Input$(` | The input that the player can change, or else the first fixed one, for `keyboard` or `gamepad` |
| `ButtonLayout$(` | What the player changed, as text |
| `LastDevice$(` | `keyboard`, also for the mouse, or `gamepad`. Only inputs of actions count |

## 7. Rules

1. When the window is not active, all actions are released. A click that brings the window back does nothing in the game.
2. Inputs that are held down when a frame starts are held, but were not pressed.
3. A new input replaces the one of the same device. If another action of the object has it, the two swap.
4. Refused are: inputs that are not ticked, fixed inputs of another action, inputs of a device whose default is `none`, and
   keys without a name. The object keeps waiting.
5. The current input again, or a fixed input of the same action, ends the waiting without a change.
6. Inputs that are held down when the waiting starts are ignored. Those held down when it ends do nothing until they are released.
7. Events run at the start of the next loop, never inside an action.
8. While an action uses alt, or while waiting, Alt does not open the menu of the game window.

## 8. The saved text

`jump/keyboard=k;use/gamepad=top`: only what differs from the defaults. In names, `%`, `/`, `=` and `;` are written as `%` and two
digits.

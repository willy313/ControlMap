# Control Map: user guide

Control Map remembers which input belongs to which action. Your events ask "was jump pressed?", and the player can put jump on
another key or gamepad button.

## Install

Close Fusion. Copy the folders `Extensions` and `Data` into the folder of Fusion, and let Windows merge them.

## Set it up

1. Insert a **Control Map** object into the frame.
2. In the Properties panel, click **Edit actions**. Click **Add**, type a name such as `jump`, and press Enter.
3. Click a cell to choose an input:

| Column | What it is |
| --- | --- |
| Keyboard and mouse | The default. The player can change it |
| Gamepad | The default. The player can change it |
| Fixed inputs | Always work. The player can't change them. An action can have several |

With `none` as the default, the player can't choose an input for that device.

**Edit inputs** opens a list of all inputs. The player can choose the ticked ones.

**Send errors to output window** is on in a new object. See [If something does not work](#if-something-does-not-work).

For other controls, such as driving, add another Control Map object with its own actions. Two objects can use the same input,
two actions of one object can't.

## Use the actions

| Event | Action |
| --- | --- |
| Control Map: `jump` was pressed | Player: jump |
| Control Map: `left` is held down | Player: move left |
| Control Map: `run` was released | Player: walk |

To switch off a set of controls, put its events in a group and deactivate the group.

## Gamepad

Control Map does not read gamepads itself. SDL Object does, and one event passes on what it reads. Use it for one Control Map
object only: all of them use it.

| Event | Actions |
| --- | --- |
| SDL Object: *Any gamepad, any button started being pressed* | Set the global value `PadID` to SDL Object's *current device ID* |
| Always | Control Map: *Set gamepad buttons* with SDL Object's *Gamepad > Axes and buttons > Get all button states (bitmask)* of `PadID` |
| | Control Map: *Set gamepad sticks and triggers* with *Gamepad > Axes and buttons > Get axis value* of `PadID`, axis 0 to 5 |

Do not use device -1 here: it means the gamepad that has just triggered an event, and *Always* is not such an event.

Buttons are named by position: `bottom` is A on an Xbox gamepad and the cross on a PlayStation gamepad.

## Let the player change an input

| Event | Actions |
| --- | --- |
| The player clicks the line for jump | Control Map: *Wait for a new input for* `jump` |
| Control Map: *Input was changed* | Save `ButtonLayout$( "Control Map" )` in a file, and show the inputs again |
| Control Map: *Input was refused* | Play a sound. The player can press something else |
| Control Map: *Is waiting for an input for* `jump` | Show "Press a key" |

- `Input$( "Control Map", "jump", "keyboard" )` is the text to show, for example `space`.
- `LastDevice$( "Control Map" )` is `keyboard` or `gamepad`. *Player switched device* runs when it changes.
- If another action has the new input, the two swap.
- Escape cancels. The player can never choose it, but it can be a fixed input, for example for `pause`.
- While one object waits, no Control Map object responds.

## Keep the inputs for the next time

1. On *Input was changed*, save `ButtonLayout$(` in a file, for example with the INI object.
2. At *Start of frame*, use *Load button layout* with the saved text, then show the inputs.

The text has only what the player changed. With several Control Map objects, save one text for each.

In the next frame, an object with the same name keeps the inputs without loading. Give the object the same name in all frames.

## All inputs

**Keyboard and mouse:** `arrow_up` `arrow_down` `arrow_left` `arrow_right` `space` `enter` `shift` `ctrl` `alt` `tab` `backspace`
`insert` `delete` `mouse_left` `mouse_right` `mouse_middle` `a` to `z` `0` to `9` `numpad_0` to `numpad_9` `escape`

**Gamepad:** `bottom` `right` `left` `top` `start` `back` `dpad_up` `dpad_down` `dpad_left` `dpad_right` `left_shoulder`
`right_shoulder` `left_trigger` `right_trigger` `left_stick_up` `left_stick_down` `left_stick_left` `left_stick_right`
`left_stick_click` `right_stick_up` `right_stick_down` `right_stick_left` `right_stick_right` `right_stick_click`

- A key is the letter on it, whatever the keyboard layout. Keys with letters such as ö can't be used.
- Without Num Lock, the numpad works as arrow keys. That is how Windows reports it.

## If something does not work

Run the application from Fusion, and look at the output window of the debugger. Control Map writes what is wrong, and in which
event:

```
Control Map: Event 42: There is no action "jmp"
```

| Message | What to do |
| --- | --- |
| There is no action ... | Write the name as in **Edit actions** |
| There is no device ... | Use `keyboard` or `gamepad` in `Input$(` |
| An input was refused for ... | The message says why. The event is the one with *Wait for a new input* |
| The player can't change the inputs of ... | Give the action a default in **Edit actions** |
| This sets the gamepad buttons, but nothing sets the sticks and triggers | Use both actions, see [Gamepad](#gamepad) |
| The button layout could not be read | Check the text in *Load button layout* |
| The settings of this object are damaged | Open **Edit actions**, and add the actions again |

Each message comes once for each event, and never names the key that was pressed. To switch the messages off, untick
**Send errors to output window** in the Properties panel. A built game never sends them.

The debugger also has these lines for the Control Map object:

| Line | What it shows |
| --- | --- |
| Last problem | The last message |
| Held down | The actions that are held down now |
| Device | The device used last, and whether your events pass the state of the gamepad |
| Build | The number to mention when you report a problem |

## Not a keylogger

Control Map reads keys only while the game window is active. It has no system-wide keyboard hook. It reads only the keys that
belong to an action, and other keys only while the player chooses a new one. It never keeps or saves a history of keys.

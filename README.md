# Control Map

An extension for Clickteam Fusion 2.5+. It remembers which input belongs to which action, and lets the player change it. Your
events ask about "jump", never about a key.

- [User guide](docs/user-guide.md)
- [What it does, exactly](docs/spec.md)
- [How to build it](docs/building.md)

**Status:** beta, Windows only. HTML5 and Mac are planned. [Download](https://github.com/willy313/ControlMap/releases)

The download has an example, in which the player changes the controls and sees the buttons of their gamepad. To open it you also
need the extensions [Pixel Text](https://github.com/willy313/PixelText) and SDL Object.

The extension is in the public domain. The parts by others that it is built with have [their own licenses](THIRD_PARTY_NOTICES.txt).

## Not a keylogger

Control Map reads keys only while the game window is active. It has no system-wide keyboard hook. It reads only the keys that
belong to an action, and other keys only while the player chooses a new one. It never keeps or saves a history of keys.

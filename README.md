# DesktopDog 🐕

A tiny pixel dog that lives on your desktop. It walks above the Dock or taskbar, naps, wags its tail and wears hats.

![Dogs in motion](preview.gif)

## Features

- 5 dogs: Dachshund, Cream Dachshund, Husky, Akita, Pug
- 9 hats: Cowboy, Pirate, Detective, Viking, Propeller, Hot Dog, Mushroom, Rubber Duck and Straw, or no hat at all
- Can be placed anywhere on the screen
- Runs to your cursor when called
- Three sizes
- Remembers your dog, hat and size

![Dogs and hats](preview.png)

## Install

### Windows 10/11 (64-bit)

1. Download [`DesktopDog.exe`](DesktopDog.exe) and put it in a permanent folder.
2. Double-click it.
3. The app is not code-signed, so Windows may show a warning. Choose **More info → Run anyway**.

To start it with Windows, press `Win + R`, enter `shell:startup` and put a shortcut to the app there.

### macOS

Requires the Xcode Command Line Tools (`xcode-select --install`).

1. Download [`DesktopDog.swift`](DesktopDog.swift) and [`build_app.sh`](build_app.sh) into the same folder.
2. Run in that folder:

   ```bash
   bash build_app.sh
   ```

The app is installed to `~/Applications/DesktopDog.app` and starts right away. To open it at login, add it in **System Settings → General → Login Items**.

## Controls

| Action | Result |
| --- | --- |
| Click | Pet the dog |
| Drag | Place it anywhere |
| Right-click, or the menu bar / tray icon | Open the menu |

## Uninstall

Choose **Quit** in the menu, then:

- **Windows:** delete `DesktopDog.exe` and its startup shortcut.
- **macOS:** run `rm -rf ~/Applications/DesktopDog.app`.

## See also

[DesktopCat](https://github.com/sadp1g1/DesktopCat-), the cat version.

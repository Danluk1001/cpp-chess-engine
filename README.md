# C++ Chess Engine & GUI (SFML)

A desktop chess application written in **C++17** using **SFML 3** and **CMake**.

Features

- Full chessboard UI with SFML
- Human vs Human and Human vs CPU modes
- Multiple difficulty levels (Beginner → Evil)
- Hint button powered by the engine
- Undo, New Game, move history, score panel

![Screenshot](assets/screenshot.png)

## Build (Windows + vcpkg)

Prereqs:

- CMake 3.20+
- MSVC (Visual Studio Build Tools or VS)
- [vcpkg](https://github.com/microsoft/vcpkg) installed

Install SFML:

```powershell
vcpkg install sfml:x64-windows

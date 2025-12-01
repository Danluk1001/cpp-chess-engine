# C++ Chess Engine & GUI (SFML)

A desktop chess application written in **C++17** using **SFML 3** and **CMake**.

Features

- Full chessboard UI with SFML
- Human vs Human and Human vs CPU modes
- Multiple difficulty levels (Beginner → Evil)
- Hint button powered by the engine
- Undo, New Game, move history, score panel

<img width="1202" height="832" alt="Screenshot 2025-12-01 113748" src="https://github.com/user-attachments/assets/850d2e02-5182-40f8-85b8-bbedf945ac72" />

## Build (Windows + vcpkg)

Prereqs:

- CMake 3.20+
- MSVC (Visual Studio Build Tools or VS)
- [vcpkg](https://github.com/microsoft/vcpkg) installed

Install SFML:

```powershell
vcpkg install sfml:x64-windows

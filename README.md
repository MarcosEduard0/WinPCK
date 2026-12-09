# WinPCK
Perfect World Company game pck file compressed package viewer

Currently supported game versions are: Zhu Xian, Perfect World, Saint Seiya, Swordsman, Gods and Demons, Hot Dance Party, Pocket Westward Journey

## Build and debug

Install the Visual Studio **Desktop development with C++** workload and a Windows SDK.
Open `WinPCK_2022.sln` in Visual Studio 2022 or 2026. The projects use the IDE's
default C++ platform toolset (v143 in VS 2022, v145 in VS 2026).

Select **Debug | x64**, set **WinPCK** as the startup project, and press **F5**.
The executable and its DLL are generated together in `Debug/` as
`WinPCK_x64.exe` and `pckdll_x64.dll`.

ChangeLog WinPCK v1.33.1.0:

- Improved support for .pkx files
- Fixed package creation bug

ChangeLog WinPCK v1.33.0.3:

- Reading of .cup files, WinPCK will decode the cup.
- Installation in the Windows registry with .cup
- Reading of .pck files with .pkx larger than 2GB
- Reading of .pck files with .pkx1
- English translation
- Updated to C++20
- Updated for Visual Studio 2022

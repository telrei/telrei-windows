# Telrei for Windows

The Telrei desktop phone app for Windows 10 and Windows 11 (64 bit).

Telrei for Windows is a modified version of [MicroSIP](https://www.microsip.org) 3.23.7,
copyright MicroSIP, and is free software under the GNU General Public License version 2.
See `LICENSE.txt`. This repository is the source code of the version published at
https://telrei.com/download (currently 1.0.3).

## What is here

- `MicroSIP/` the app source (MicroSIP 3.23.7 with the Telrei changes)
- `installer/` the NSIS script that builds `Telrei-Setup-<version>.exe`
- `pjproject_settings/` the build settings used for the pjproject library
- `MicroSIP/TELREI_SERVER_LOOKUP.md` how the app finds a client's server from DNS
- `MicroSIP/TELREI_DIRECTORY.md` how the built in company directory works

## Building

1. Get pjproject and place this `MicroSIP` folder inside it, as MicroSIP's own build notes describe.
2. Copy the files in `pjproject_settings/` where `WHERE_THESE_GO.txt` says.
3. Open `MicroSIP/microsip.slnx` in Visual Studio (Desktop development with C++), choose Release and x64, and build.
4. Build the installer with NSIS: `makensis installer/telrei.nsi` (put `Telrei.exe` and the sound files in `installer/files/`).

For a new release, change the two version lines in `MicroSIP/const.h` and the `VER` line in `installer/telrei.nsi`.

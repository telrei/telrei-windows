# Telrei for Windows

The Telrei desktop phone app for Windows 10 and Windows 11 (64 bit).

Telrei for Windows is a modified version of [MicroSIP](https://www.microsip.org) 3.23.7,
copyright MicroSIP, and is free software under the GNU General Public License version 2.
See `LICENSE.txt`. This repository is the source code of the version published at
https://telrei.com/download (1.0.4 is the version being tested).

## What is here

- `MicroSIP/` the app source (MicroSIP 3.23.7 with the Telrei changes)
- `installer/` the NSIS script that builds `Telrei-Setup-<version>.exe`
- `pjproject_settings/` the build settings used for the pjproject library
- `MicroSIP/TELREI_SERVER_LOOKUP.md` how the app finds a client's server from DNS
- `MicroSIP/TELREI_DIRECTORY.md` how the built in company directory works

## Building

GitHub builds the app. Every push to `main` runs `.github/workflows/windows.yml`, which downloads the
stock MicroSIP 3.23.7 pictures and jsoncpp, pjproject and SQLiteCpp, builds the Release x64 app with
Visual Studio 2026, builds the installer, and puts it on the `test-build` release page.

To build on a PC, do the same steps by hand:

1. Get pjproject, place this `MicroSIP` folder inside it, and SQLiteCpp in `third_party/SQLiteCpp`.
2. From the MicroSIP 3.23.7 source, copy `lib/jsoncpp` and the pictures missing from `res/`.
3. Copy the files in `pjproject_settings/` where `WHERE_THESE_GO.txt` says.
4. Open `MicroSIP/microsip.slnx` in Visual Studio (Desktop development with C++), choose Release and x64, and build.
5. Copy `Telrei.exe` to `installer/files/` and run `makensis installer/telrei.nsi`.

For a new release, change the two version lines in `MicroSIP/const.h` and the `VER` line in `installer/telrei.nsi`.

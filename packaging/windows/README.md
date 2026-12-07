# Windows installer

`installer.iss` is an [Inno Setup 6](https://jrsoftware.org/isinfo.php) script.

The wizard lets the user:

1. choose the installer language (English, Português (Brasil), Español); the choice is also
   stored as the application's initial UI language (`HKCU\Software\<Product>\Language`);
2. read and accept the terms of use (in the selected language);
3. choose the installation folder (default: `C:\Program Files\<Product>`);
4. choose components: standalone application, VST3 plug-in, command-line analyser;
5. choose the VST3 folder (default: `C:\Program Files\Common Files\VST3`, the standard
   location scanned by VST3 hosts).

VST2 is not offered: the VST2 SDK is no longer available to new developers (see
[docs/ROADMAP.md](../../docs/ROADMAP.md#plug-in-formats-notes)).

## Build

```powershell
cmake --preset windows
cmake --build --preset windows-release
iscc packaging\windows\installer.iss
```

Output: `build/installer/LOUDNA-<version>-windows-x64-setup.exe`.

Release builds should be code-signed (`SignTool` directive) once a certificate is available;
unsigned installers trigger SmartScreen warnings.

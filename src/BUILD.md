# Building from source

Built with MinGW-w64 cross-compilers (on Linux) or MSYS2 MinGW (on Windows), plus
[MinHook](https://github.com/TsudaKageyu/minhook) for the API hooks and
[NSIS](https://nsis.sourceforge.io/) for the installer. Icons/manifest are in `widget.rc`.

```sh
MH=/path/to/minhook; MHSRC="$MH/src/hook.c $MH/src/buffer.c $MH/src/trampoline.c"
# hook DLLs
x86_64-w64-mingw32-gcc -O2 -shared -s -static -I$MH/include -o FakeChargerHook64.dll hook.c $MHSRC $MH/src/hde/hde64.c -luser32
i686-w64-mingw32-gcc   -O2 -shared -s -static -I$MH/include -o FakeChargerHook32.dll hook.c $MHSRC $MH/src/hde/hde32.c -luser32 -Wl,--kill-at
# widget (GDI+), helper, tester
x86_64-w64-mingw32-windres widget.rc -O coff -o w.res
x86_64-w64-mingw32-g++ -O2 -s -static -municode -mwindows -o FakeCharger.exe widget.cpp w.res -lgdiplus -lgdi32 -lshell32 -ladvapi32 -luser32 -lwininet
i686-w64-mingw32-gcc   -O2 -s -static -municode -mwindows -o FakeChargerHelper32.exe helper32.c -luser32
x86_64-w64-mingw32-gcc -O2 -s -static -o PowerCheck.exe powercheck.c -lpowrprof
# installer (needs the five binaries in ./stage)
makensis installer.nsi
```

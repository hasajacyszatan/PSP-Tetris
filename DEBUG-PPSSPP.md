# Debugowanie PSPTetris w PPSSPP (Windows + WSL)

Środowisko jest przygotowane według https://pspdev.github.io/debugging.html,
ale zamiast fizycznego PSP z PSPLINK/USB używamy emulatora PPSSPP.
Narzędzia PSPdev (kompilator, `psp-gdb`, `psp-addr2line`) działają w WSL `Ubuntu`,
natomiast PPSSPP i debugger działają w Windows.

## Co zostało ustawione

- WSL `Ubuntu`: zainstalowane zależności i SDK PSPdev w `~/pspdev`
  (`export PSPDEV="$HOME/pspdev"`, `PATH="$PATH:$PSPDEV/bin"` w `~/.bashrc`;
  konfigurację powtarza `setup-pspdev-wsl.sh`).
- `CMakeLists.txt`: domyślny build type `Debug`, flagi `-g3 -gdwarf-4 -O0
  -fno-omit-frame-pointer`, eksport `compile_commands.json`. `-gdwarf-4` jest
  wymagany, bo GCC 15 domyślnie emituje DWARF 5, którego PPSSPP i
  `psp-addr2line` nie czytają (obsługują wersje 2–4).
- Po zbudowaniu powstaje `EBOOT.PBP` **oraz niestripowany `PSPTetris.elf`**
  obok niego. PPSSPP skanuje `.elf` w folderze gry, dopasowuje rozmiar modułu
  i ładuje z niego nazwy funkcji, pliki i numery linii. Rozmiar ELF zmienia się
  wraz z kodem — ważne, żeby `PSPTetris.elf` leżał obok `EBOOT.PBP`.
- `ppsspp.ini` (memstick PPSSPP): `ShowDebuggerOnLoad=True`,
  `ShowDeveloperMenu=False` (przycisk DevMenu wyłączony, debugger dalej działa),
  `AutoSaveSymbolMap=True`,
  `RemoteDebuggerOnStartup=True`, `RemoteDebuggerLocal=True`, port `56244`.

## Budowanie (WSL)

W terminalu Ubuntu (lub PowerShell przez `wsl -d Ubuntu`):

```bash
cd /mnt/c/Users/lejn/Documents/PSP-Tetris/build
make -j$(nproc)
```

albo z Windows:

```powershell
wsl -d Ubuntu -- bash -c 'export PSPDEV=/home/lejn/pspdev; export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin:/home/lejn/pspdev/bin; cd /mnt/c/Users/lejn/Documents/PSP-Tetris/build && make -j4'
```

Najprościej z PowerShell: `.\build-debug.ps1` — zbuduje w WSL do `build/`
(przez `build-debug-wsl.sh`) i odpali emulator.

`C:\Users\lejn\Documents\PPSSPP\PSP\GAME\PSPTetris` jest **junctionem** do
`C:\Users\lejn\Documents\PSP-Tetris\build`. Każda zmiana w `build/` (grafika,
`EBOOT.PBP`, `PSPTetris.elf`) jest więc od razu widoczna jako plik gry — bez
ręcznego kopiowania. Jeśli gra była uruchomiona, zrestartuj ją (lub PPSSPP),
żeby wczytać nowe zasoby. Starą kopię przeniesiono do
`C:\Users\lejn\Documents\PPSSPP\PSPTetris_backup_2026-11-29`.

Sprawdzenie symboli (`SDL_main` to właściwy punkt startowy naszego kodu;
`main` pod adresem `0x08804a0c` pochodzi z crt0 SDK i nie ma informacji
o liniach, więc `addr2line` zwróci dla niego `??:?`):

```bash
psp-addr2line -e build/PSPTetris.elf -f -C 0x08805390
# -> SDL_main
# -> .../src/main.cpp:51
```

## Uruchomienie w PPSSPP

1. Pliki (`EBOOT.PBP`, `PSPTetris.elf`, `*.png`, `*.ttf`, `*.ogg`) są w
   `build/`, a `PSP\GAME\PSPTetris\` jest do niego junctionem — nie kopiuj ich
   ręcznie.
2. Uruchom PPSSPP i wybierz grę z zakładki **Homebrew**.
3. Debugger powinien otworzyć się automatycznie przy starcie gry.
   Jeśli nie: włącz na chwilę `ShowDeveloperMenu = True` w `ppsspp.ini`
   i użyj **DevMenu → Debugger**.
4. Przydatne komendy w debuggerze: `b SDL_main`, `c`, `n`, `s`, `bt`,
   `p zmienna` (nie `b main` — to wrapper z crt0 bez linii źródłowych).
   Dla czytelnych breakpointów ustaw CPU Core na **Interpreter** lub
   **IR Interpreter** (Settings → Tools → Developer Tools → CPU Core) —
   z JIT breakpointy bywają mniej precyzyjne.
5. Remote debugger (opcjonalnie): `http://localhost:56244/debugger/index.html`
   albo dowolny klient WebSocket `/debugger` z protokołem
   `debugger.ppsspp.org`.

## Różnica względem PSPLINK

CLI z strony PSPdev (`usbhostfs_pc`, `pspsh`, `debug file.prx`,
`psp-gdb` + `target remote :10001`) wymaga **fizycznego PSP** podłączonego
przez USB i sterownika Zadig. W emulatorze tych kroków nie używamy — PPSSPP
ma własny debugger i czyta symbole bezpośrednio z `PSPTetris.elf`.

`psp-gdb` nadal jest dostępny w WSL, ale nie ma się do czego podłączyć bez
PSPLINK. Do mapowania adresów z logów PPSSPP służy `psp-addr2line`.

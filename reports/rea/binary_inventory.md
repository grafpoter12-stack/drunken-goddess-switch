# REA Binary Inventory — ПОДТВЕРЖДЕНО

- **Дата:** 2026-12-21
- **Источник:** Локальная легальная установка Steam (`appid 4150720`, `BLK-001` снят).
- **Метод:** `file`, `objdump -p`, собственный PE32+ парсер и инспектор заголовков `.pak`/`.utoc` (Python).

## Секции `PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping.exe` (Machine `0x8664`, PE32+)
| Секция | VA | VirtualSize | RawOffset | RawSize |
|---|---:|---:|---:|---:|
| `.text` | `0x00001000` | `0x068EFBAC` | `0x00000600` | `0x068EFC00` |
| `.rdata` | `0x068F1000` | `0x01D3ADEC` | `0x068F0200` | `0x01D3AE00` |
| `.data` | `0x0862C000` | `0x005478E8` | `0x0862B000` | `0x001CB600` |
| `.pdata` | `0x08B74000` | `0x0053FA0C` | `0x087F6600` | `0x0053FC00` |
| `.msvcjmc` | `0x090B4000` | `0x00000008` | `0x08D36200` | `0x00000200` |
| `_RDATA` | `0x090B5000` | `0x0005D410` | `0x08D36400` | `0x0005D600` |
| `.rsrc` | `0x09113000` | `0x0008C6EC` | `0x08D93A00` | `0x0008C800` |
| `.reloc` | `0x091A0000` | `0x0023D218` | `0x08E20200` | `0x0023D400` |

## Импорты
41 импортируемая DLL (`dxgi.dll`, `DSOUND.dll`, `WS2_32.dll`, `WINMM.dll`, `OPENGL32.dll`, `WINHTTP.dll`, `CRYPT32.dll`, `bcrypt.dll`, `MSVCP140.dll`, `VCRUNTIME140.dll`, CRT и Win32). `steam_api64.dll` загружается динамически (`SteamAPI_Init` присутствует в бинарнике).

- **Уверенность:** ВЫСОКАЯ (прямой парсинг PE-таблицы).
- **Альтернативы:** Для глубокого псевдокода требуется Ghidra 12.2+ (`BLK-003`).

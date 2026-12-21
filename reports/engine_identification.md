# Engine Identification — ПОДТВЕРЖДЕНО ЛОКАЛЬНО

- **Статус:** **ПОДТВЕРЖДЕНО** по локальному бинарнику и архивам из Steam (`appid 4150720`).
- **Движок:** **Unreal Engine 5.8**
- **Точная строка сборки (UTF-16LE):** `++UE5+Release-5.8-CL-58902052`
- **Кодовое имя игры:** `Bacchus`
- **Исполняемый файл:** `PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping.exe` (PE32+ x86-64, GUI, ImageBase `0x140000000`, 8 секций, `.text` = ~110 МБ, `151 393 064` байт)

## Подтверждённые подсистемы (маркеры и импорты PE)
| Подсистема | Доказательство | Примечание |
|---|---|---|
| Графика | `D3D12` (3), `D3D11` (6), `dxgi.dll`, `OPENGL32.dll`, `Vulkan=0` | Основной путь UE5.8 (Lumen=86, Nanite=82, Niagara=1068) |
| Аудио | `XAudio2` (3), `DSOUND.dll`, `OggVorbis` (1); Wwise=0, FMOD=0 | Штатный UE AudioMixer + Ogg/Vorbis |
| Видео | **85 файлов `.mp4`** в `Content/Bacchus/Movie/` (Bink=0) | Основная анимация Femme и игрока — **пререндеренные MP4**! |
| Ввод | `EnhancedInput` (42), Steam Input VDF (`switch_pro`, `switch_joycon_pair`) | Два action set: `GameControls` и `SearchControls` |
| UI и шрифты | `CommonUI` (38), `UINavigation`, `FreeType` (`NOTICES.txt`), 46 файлов шрифтов | Вкл. `Amarante`, `Oswald`, `NotoSerif`, `MiSans`, `Jupiteroid` |
| Сеть / DRM | `SteamAPI_Init` (1), `Steamv164/Win64/steam_api64.dll` | Без стороннего Denuvo/anti-cheat |
| Локализация | `LocalizeSystem`, `icudt64l`, 98 `.locres` + 8 `.locmeta` | Включая `ru`, `en`, `ja`, `zh-Hans`, `ko`, `de`, `fr`, `es`, `it`, `pl`, `pt-BR`, `tr` |
| Архивы | `.pak` v12 (`bEncryptedIndex=0`), `.utoc`/`.ucas` v8 (`container_flags=0x00`) | **Индексы не зашифрованы** |

## Плагины игры (`PUKEY_GODDESS_SHOT_TRICK/Plugins/`)
`ActorLocker`, `Cameras/GameplayCameras`, `ChobiScript`, `CustomThumbnail`, `GameplayMessageRouter`, `LocalizeSystem`, `LowEntryExtStdLib`, `PaperZD`, `SteamInputBridge`, `UINavigation`.

## Ключевое влияние на архитектуру порта
Прямой запуск UE5.8 Win64 (`151 МБ` EXE + `D3D12` + `Nanite`/`Lumen`) на Switch homebrew невозможен. Однако обнаружение **85 пререндеренных `.mp4` роликов** для всех ключевых анимаций `Femme`, `Player` и катсцен доказывает, что **стратегия C (Clean-room C runtime)** полностью перспективна для достижения высокой визуальной точности в следующих версиях (через опциональный `ffmpeg`/`libavcodec` видео-слой на `deko3d`/SDL2 поверх пользовательских локальных файлов).

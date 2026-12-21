# Architecture — drunken-goddess-switch

```
src/
  core/
    types.h             # Общие типы, константы, enum состояний, локализация (RU/EN)
    rng.h / rng.c       # Детерминированный xorshift32 PRNG (воспроизводимые тесты)
    crc32.h / crc32.c   # CRC32 для валидации сохранений
    utf8.h / utf8.c     # Минимальный UTF-8 декодер (ASCII + кириллица)
  gameplay/
    game_state.h/.c     # Чистая игровая логика: рулетка, ABV, уровни, свечи, карты, правила, 11 концовок
  input/
    input.h / input.c   # Абстрактные действия (Confirm/Cancel/Move/Tricks/Pause)
  audio/
    audio.h / audio.c   # Процедурный PCM-синтезатор (48 кГц stereo S16), микшер BGM/SFX, mute, fade
  save/
    save.h / save.c     # Версионированные атомарные сохранения (.sav + .bak + CRC32 + recovery)
  resources/
    resources.h/.c      # Парсер manifest.json и проверка наличия внешних ассетов
  renderer/
    font_8x8.h/.c       # Встроенный оригинальный bitmap-шрифт (ASCII + кириллица)
    renderer.h/.c       # Интерфейс отрисовки + SDL2 реализация (1280×720 логич., 16:9 масштабирование)
  ui/
    ui_screens.h/.c     # Все экраны: Boot, Loading, MainMenu, Gameplay, BarHub, Result, Ending, Settings, Pause, Error
  app/
    app.h / app.c       # Core loop, управление состояниями, delta time (fixed cap), автосохранения
  platform/switch/
    main_switch.c       # Точка входа Switch (libnx + SDL2 audio/video/gamepad + romfs/sdmc init)
  diagnostics/
    diag.h / diag.c     # Кольцевой буфер логов, FPS-счётчик, статистика памяти
```

## Ключевые принципы
- `src/gameplay/`, `src/core/`, `src/save/`, `src/resources/`, `src/audio/`, `src/input/` **не содержат** вызовов `libnx` или `SDL2` — они тестируются напрямую на хосте!
- Поддерживается запуск без внешних данных (автономный процедурный режим) и подключение будущих разрешённых ассетов через `sdmc:/switch/drunken-goddess-switch/manifest.json`.
- Лимиты памяти: фиксированные статические структуры, отсутствие неконтролируемых аллокаций в игровом цикле.

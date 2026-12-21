# REA Input & Audio Findings

- **Статус:** **NO BINARY EVIDENCE YET (BLK-001)**
- **Утверждение:** Конкретные аудио-движок (Wwise/FMOD/UE AudioMixer) и API ввода оригинального бинарника не подтверждены.
- **Влияние на прототип:**
  - Ввод спроектирован как универсальный action-слой (Confirm, Cancel, Up/Down/Left/Right, Trick, RuleChange, CoolOff, Pause, ToggleLang, TouchCursor) с поддержкой Joy-Con / Pro Controller / handheld / single Joy-Con.
  - Аудио использует SDL2 audio callback + чистый процедурный PCM-синтезатор (48 кГц, stereo S16) с независимыми уровнями BGM/SFX, mute и плавным затуханием, без зависимости от проприетарных кодеков.

# Установка на Nintendo Switch (Atmosphère)

> **Статус:** предварительный clean-room NRO прототип (см. `FINAL_REPORT.md` — физическое железо и эмулятор не тестировались: `BLK-004`).

## Обычная установка на SD-карту
1. Скопируйте файл `drunken-goddess-switch.nro` в папку:
   ```
   sdmc:/switch/drunken-goddess-switch/drunken-goddess-switch.nro
   ```
2. (Опционально) Если у вас есть локальный пакет разрешённых ресурсов `manifest.json`, поместите его в ту же папку `sdmc:/switch/drunken-goddess-switch/`. Приложение работает и без него (встроенные процедурные графика и звук).
3. Вставьте SD-карту в Switch и загрузите **Atmosphère**.
4. Откройте **Homebrew Menu** (рекомендуется **Title Takeover**: удерживайте **R** при запуске любой игры, чтобы получить полный объём RAM).
5. Запустите **Drunken Goddess Switch**.

## Сохранения
Сохранения создаются автоматически в той же директории:
- `sdmc:/switch/drunken-goddess-switch/save.dat`
- `sdmc:/switch/drunken-goddess-switch/save.dat.bak` (резервная копия)

Для полного сброса удалите эти файлы или воспользуйтесь пунктом «Сброс прогресса» в настройках.

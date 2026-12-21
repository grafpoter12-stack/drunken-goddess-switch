# Чек-лист тестирования на Nintendo Switch (v0.3.0-full)

## Установка (ОБЯЗАТЕЛЬНО вся папка целиком!)
Скопируй `private_assets/sd_ready/switch/drunken-goddess-switch/` в **`sdmc:/switch/drunken-goddess-switch/`** через **DBI → `External SD Card`** (НЕ `MicroSD Install`!).

## Что проверять
- [ ] **1. Заставка (Opening):** при запуске сразу играет реальное вступление `T_PRERENDER_OP_EN.mp4` со звуком! Нажатие `A`/`B`/`+` пропускает в меню.
- [ ] **2. Главное меню:** на фоне крутится анимированная дверь *Pandemonium* (`T_PRERENDER_TITLE.mp4`), шрифт — чёткий готический serif (кириллица + латиница).
- [ ] **3. Вход в игру:** играет приветственный ролик Femme Soule **без зелёного экрана**, на тёмном фоне свечной таверны!
- [ ] **4. Idle-анимации по стадиям опьянения:** `TYPEA` (<35%) → `TYPEB` (35–70%) → `TYPEC` (>=70%) — реальная Femme меняет эмоции и поведение!
- [ ] **5. Трюки игрока (видео + звук):**
  - `X` (*Check*) → `T_PLAYER_COINTOSS_A_01.mp4`
  - `Y` (*Blessing x2*) → `T_PLAYER_DOPING_A.mp4`
  - `L` (*Swap*) → `T_PLAYER_RESETSHOT_A.mp4`
  - `R` (*Cool Off*) → `T_PLAYER_ICEPICK_A.mp4`
  - `ZR/ZL` (*Rule Shift*) → `T_PLAYER_BELL_A.mp4`
- [ ] **6. Реакции Femme:** питьё, смена правил (`T_FAM_RULE_CUTIN.mp4`), перетасовка (`T_FAM_SHUFFLE_A_TYPEB.mp4`), Overkill (`T_FAM_PUKE_A_*.mp4`).
- [ ] **7. Бар-хаб и концовки:** коридор `T_PRERENDER_CORRIDO.mp4`, покупка душ, картины, дверь / наказание / смерть / `SPECIALART`.
- [ ] **8. Плавность видео и звук:** отсутствие фризов, рассинхрона и щелчков при переходе между роликами.
- [ ] **9. Сенсорный экран:** тап по бокалу в нижней части экрана.
- [ ] **10. Handheld / Docked:** проверка пропорций 16:9 и читаемости HUD.
- [ ] **11. Сохранения:** `save.dat` и `save.dat.bak` сохраняются после раунда и настроек.
- [ ] **12. Чистый выход** в Homebrew Menu через `+` → Выход.

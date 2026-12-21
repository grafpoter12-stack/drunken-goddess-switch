# REA Evidence Index

| ID | Утверждение | Метод | Источник / Адрес | Уверенность | Влияние |
|---|---|---|---|---|---|
| EV-001 | Локальная копия игры отсутствует | Файловая проверка | `/home/magister_fyoda`, `Загрузки/`, `Steam/` | Высокая | Блокер BLK-001 |
| EV-002 | Node.js `24.22.3`, JDK `25.0.5.1`, Fedora 44 готовы для REA | `rea-agents@7.1.0 doctor --json` | `reports/rea/doctor_output.json` | Высокая | Готово к Ghidra |
| EV-003 | Ghidra / Hopper / IDA не настроены | `rea-agents@7.1.0 doctor --json` | `reports/rea/doctor_output.json` | Высокая | Блокер BLK-003 |
| EV-004 | PortHub UUID `0530ebad-...` отсутствует в 586 опубликованных записях | Public REST query | `porthub.fun` (`ports`) | Высокая | Блокер BLK-002 (смягчён) |
| EV-005 | Внешние источники указывают движок UE5 и 11 концовок | Web search (public) | Wikipedia / Steam / Steam Guides | Средняя | Гипотеза для ADR-002 и прототипа |
| EV-006 | `devkitpro/devkita64` содержит devkitA64 r29.2, libnx 4.12.0, SDL2 2.28.5, deko3d 0.5.0 | `podman run ... dkp-pacman -Q` | Локальный образ контейнера | Высокая | Подтверждён toolchain |

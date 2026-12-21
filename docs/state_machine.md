# State Machine — drunken-goddess-switch

```mermaid
stateDiagram-v2
    [*] --> Boot
    Boot --> Loading: init ok
    Boot --> Error: fatal init error
    Loading --> MainMenu: manifest/assets/save ready
    MainMenu --> Gameplay: Start / Continue
    MainMenu --> BarHub: Bar Hub
    MainMenu --> Settings: Settings
    MainMenu --> Exit: Quit (+)
    Settings --> MainMenu: Back (B)
    Gameplay --> Pause: Pause (+)
    Pause --> Gameplay: Resume (B/+)
    Pause --> Settings: Settings
    Pause --> MainMenu: Title
    Gameplay --> Result: Round ended
    Result --> BarHub: Return to tavern
    Result --> Gameplay: Next round
    Result --> Ending: Ending condition met
    BarHub --> Gameplay: Start Showdown
    BarHub --> Ending: Enter room / Secret trigger
    BarHub --> MainMenu: Back
    Ending --> MainMenu: Finish
    Error --> Exit: Confirm
    Exit --> [*]
```

## Инварианты
- Переходы выполняются исключительно через `GameApp::transition()` с логированием `prev -> next`.
- `Pause` полностью останавливает таймер хода и приглушает BGM.
- `Error` никогда не вызывает `abort()` в игровом цикле — пользователь может безопасно вернуться в Homebrew Menu кнопкой `+` / `A`.
- Сохранение выполняется атомарно при переходе в `Result`, `BarHub`, `Ending`, изменении `Settings` и выходе.

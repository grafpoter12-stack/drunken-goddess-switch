#include "types.h"

const char *dgs_state_name(AppState st) {
    switch (st) {
        case APP_STATE_BOOT:      return "Boot";
        case APP_STATE_LOADING:   return "Loading";
        case APP_STATE_MAIN_MENU: return "MainMenu";
        case APP_STATE_SETTINGS:  return "Settings";
        case APP_STATE_GAMEPLAY:  return "Gameplay";
        case APP_STATE_BAR_HUB:   return "BarHub";
        case APP_STATE_PAUSE:     return "Pause";
        case APP_STATE_RESULT:    return "Result";
        case APP_STATE_ENDING:    return "Ending";
        case APP_STATE_ERROR:     return "Error";
        case APP_STATE_EXIT:      return "Exit";
        default:                  return "Unknown";
    }
}

const char *dgs_rule_name(RuleId r, Language lang) {
    static const char *ru[RULE_COUNT] = {
        "Стандарт", "Двойной удар", "Слепой налив", "Зеркальный тост", "Высокие ставки"
    };
    static const char *en[RULE_COUNT] = {
        "Standard", "Double Down", "Blind Pour", "Mirror Toast", "High Stakes"
    };
    if ((int)r < 0 || r >= RULE_COUNT) return "?";
    return lang == LANG_RU ? ru[r] : en[r];
}

const char *dgs_card_name(CardId c, Language lang) {
    static const char *ru[CARD_COUNT] = {
        "Проверка", "Благосл.x2", "Обмен", "Охладиться", "Смена прав."
    };
    static const char *en[CARD_COUNT] = {
        "Check", "Bless x2", "Swap", "Cool Off", "Rule Shift"
    };
    if ((int)c < 0 || c >= CARD_COUNT) return "?";
    return lang == LANG_RU ? ru[c] : en[c];
}

const char *dgs_drink_name(DrinkType d, Language lang) {
    static const char *ru[6] = {
        "Вода", "Лёгкий", "Средний", "Крепкий", "Абсент", "Духовный"
    };
    static const char *en[6] = {
        "Water", "Light", "Medium", "Strong", "Absinthe", "Spirit"
    };
    if ((int)d < 0 || d > 5) return "?";
    return lang == LANG_RU ? ru[d] : en[d];
}

const char *dgs_ending_title(EndingId e, Language lang) {
    static const char *ru[DGS_MAX_ENDINGS] = {
        "Погибель (Perdition)",
        "Похоть (Lussuria)",
        "Снова узреть звёзды",
        "Коцит (Cocytus)",
        "Дорогая погибла",
        "Самоотравление",
        "Ящик Пандоры",
        "Ад внутри тебя",
        "Обретённая Богиня",
        "Потерянный Рай",
        "Тост за Ад"
    };
    static const char *en[DGS_MAX_ENDINGS] = {
        "Perdition",
        "Lussuria",
        "Riveder le Stelle",
        "Cocytus",
        "Darling Died",
        "Self-Pollution",
        "Pandora's Box",
        "Behold, Hell is Within You",
        "Goddess Regained",
        "Paradise Lost",
        "A Toast to Hell"
    };
    if ((int)e < 0 || e >= DGS_MAX_ENDINGS) return (lang == LANG_RU ? "Нет" : "None");
    return lang == LANG_RU ? ru[e] : en[e];
}

const char *dgs_ending_kind(EndingId e, Language lang) {
    switch (e) {
        case ENDING_RIVEDER_LE_STELLE:
            return lang == LANG_RU ? "ИСТИННАЯ?" : "TRUE?";
        case ENDING_GODDESS_REGAINED:
            return lang == LANG_RU ? "ИСТИННАЯ" : "TRUE";
        case ENDING_PARADISE_LOST:
            return lang == LANG_RU ? "СЧАСТЛИВАЯ" : "HAPPY";
        case ENDING_TOAST_TO_HELL:
            return lang == LANG_RU ? "СЕКРЕТНАЯ" : "SECRET";
        default:
            return lang == LANG_RU ? "ПЛОХАЯ" : "BAD";
    }
}

const char *dgs_ending_epilogue(EndingId e, Language lang) {
    static const char *ru[DGS_MAX_ENDINGS] = {
        "Свечи погасли. Таверна Пандемониум забрала вашу душу.",
        "Три ночи с Фемме и чрезмерная победа заперли вас в её покоях.",
        "Оба ключа вернулись к вам, но проклятие всё ещё шепчет.",
        "Холод поглотил последний глоток. Сознание застыло.",
        "Ставка на грани безумия оборвалась слишком резко.",
        "Три охлаждения подряд сломили правила барной дуэли.",
        "Запретный порядок картин пробудил проклятый архив.",
        "Слишком много проклятых душ выпито — Ад теперь внутри.",
        "Ключи и картины сошлись. Богиня освобождена от оков.",
        "Цикл таверны разорван! Открыт режим 99 Поединков.",
        "Вы выдержали 99 поединков в Аду. Легендарный тост!"
    };
    static const char *en[DGS_MAX_ENDINGS] = {
        "The candles went out. Tavern Pandemonium claimed your soul.",
        "Three nights with Femme and an overkill victory sealed your fate.",
        "Both keys are yours, yet the tavern's whisper remains.",
        "Freezing cold took your final sip. Consciousness froze.",
        "A desperate wager on the edge ended abruptly.",
        "Cooling off three times in a row broke the duel's rules.",
        "The forbidden painting order awakened a cursed relic.",
        "Too many cursed souls consumed—Hell now lives within.",
        "Keys and paintings aligned. The Goddess is freed.",
        "The tavern cycle is broken! 99 Showdowns unlocked.",
        "You survived 99 showdowns in Hell. A legendary toast!"
    };
    if ((int)e < 0 || e >= DGS_MAX_ENDINGS) return "";
    return lang == LANG_RU ? ru[e] : en[e];
}

#include "clip_director.h"

const char *dgs_clip_filename(DgsClipEvent ev, float femme_ratio, DgsRng *rng) {
    static const char *standby_a[] = {
        "T_FAM_STANDBY_A_TYPEA_01.mp4", "T_FAM_STANDBY_A_TYPEA_02.mp4",
        "T_FAM_STANDBY_A_TYPEA_03.mp4", "T_FAM_STANDBY_A_TYPEA_04.mp4",
        "T_FAM_STANDBY_A_TYPEA_05.mp4", "T_FAM_STANDBY_A_TYPEA_06.mp4",
        "T_FAM_STANDBY_A_TYPEA_07.mp4", "T_FAM_STANDBY_A_TYPEA_08.mp4",
        "T_FAM_STANDBY_A_TYPEA_09.mp4", "T_FAM_STANDBY_A_TYPEA_10.mp4",
        "T_FAM_STANDBY_A_TYPEA_MABATAKI.mp4"
    };
    static const char *standby_b[] = {
        "T_FAM_STANDBY_A_TYPEB.mp4", "T_FAM_STANDBY_A_TYPEB_02.mp4"
    };
    static const char *standby_c[] = {
        "T_FAM_STANDBY_A_TYPEC_01.mp4", "T_FAM_STANDBY_A_TYPEC_03.mp4",
        "T_FAM_STANDBY_A_TYPEC_04.mp4", "T_FAM_STANDBY_A_TYPEC_05.mp4",
        "T_FAM_STANDBY_A_TYPEC_06.mp4", "T_FAM_STANDBY_A_TYPEC_07.mp4"
    };
    static const char *puke[] = {
        "T_FAM_PUKE_A_03.mp4", "T_FAM_PUKE_A_04.mp4",
        "T_FAM_PUKE_A_05.mp4", "T_FAM_PUKE_A_06.mp4"
    };
    static const char *special_art[] = {
        "T_SPECIALART_000.mp4", "T_SPECIALART_010.mp4",
        "T_SPECIALART_020.mp4", "T_SPECIALART_030.mp4"
    };

    int tier = (femme_ratio >= 0.70f) ? 2 : ((femme_ratio >= 0.35f) ? 1 : 0);

    switch (ev) {
        case CLIP_OPENING_EN: return "T_PRERENDER_OP_EN.mp4";
        case CLIP_OPENING_JP: return "T_PRERENDER_OP_JP.mp4";
        case CLIP_TITLE_LOOP: return "T_PRERENDER_TITLE.mp4";

        case CLIP_FEMME_STANDBY_A:
            return standby_a[rng ? dgs_rng_range(rng, 0, 10) : 0];
        case CLIP_FEMME_STANDBY_B:
            return standby_b[rng ? dgs_rng_range(rng, 0, 1) : 0];
        case CLIP_FEMME_STANDBY_C:
            return standby_c[rng ? dgs_rng_range(rng, 0, 5) : 0];

        case CLIP_FEMME_CHEERS:
            if (tier == 2) return "T_FAM_CHEERS_A_TYPEC_01.mp4";
            if (tier == 1) return "T_FAM_CHEERS_A_TYPEB.mp4";
            return "T_FAM_CHEERS_A_TYPEA.mp4";

        case CLIP_FEMME_SUGGEST:
            if (tier == 2) return "T_FAM_SUGGEST_A_TYPEC.mp4";
            if (tier == 1) return "T_FAM_SUGGEST_A_TYPEB.mp4";
            return "T_FAM_SUGGEST_A_TYPEA.mp4";

        case CLIP_FEMME_YES:
            if (tier == 2) return "T_FAM_YES_A_TYPEC.mp4";
            if (tier == 1) return "T_FAM_YES_A_TYPEB.mp4";
            return "T_FAM_YES_A_TYPEA.mp4";

        case CLIP_FEMME_BOW:         return "T_FAM_BOW_A.mp4";
        case CLIP_FEMME_SHUFFLE:     return "T_FAM_SHUFFLE_A_TYPEB.mp4";
        case CLIP_FEMME_RULE_CUTIN:  return "T_FAM_RULE_CUTIN.mp4";

        case CLIP_FEMME_DRINK:
            if (tier == 2) return "T_FAM_DRINK_A_TYPEC_01.mp4";
            if (tier == 1) return "T_FAM_DRINK_B_TYPEA_01.mp4";
            return "T_FAM_DRINK_A_TYPEA_01.mp4";

        case CLIP_FEMME_DRINK_KEY:   return "T_FAM_DRINK_A_KEY.mp4";
        case CLIP_FEMME_PUKE:        return puke[rng ? dgs_rng_range(rng, 0, 3) : 0];
        case CLIP_FEMME_RESULT:
            if (tier == 2) return "T_FAM_RESULT_A_TYPEC.mp4";
            if (tier == 1) return "T_FAM_RESULT_A_TYPEB_02.mp4";
            return "T_FAM_RESULT_A_TYPEA_02.mp4";
        case CLIP_FEMME_WIN:         return "T_FAM_WIN_A_TYPEB.mp4";

        case CLIP_PLAYER_CHECK:      return "T_PLAYER_LIGHTER_A.mp4";
        case CLIP_PLAYER_BLESSING:   return "T_PLAYER_PRAY_A.mp4";
        case CLIP_PLAYER_SWAP:       return "T_PLAYER_RESETSHOT_A.mp4";
        case CLIP_PLAYER_COOL_OFF:   return "T_PLAYER_ICEPICK_A.mp4";
        case CLIP_PLAYER_RULE_SHIFT: return "T_PLAYER_BELL_A.mp4";
        case CLIP_PLAYER_BUY_SOUL:   return "T_PLAYER_PRAY_SOUL_A.mp4";
        case CLIP_PLAYER_PAINTING:   return "T_PLAYER_LIGHTER_A.mp4";
        case CLIP_PLAYER_DRINK:      return "T_PLAYER_TWOHAND_A.mp4";
        case CLIP_PLAYER_OVERKILL:   return "T_PLAYER_HAMMER_A.mp4";
        case CLIP_PLAYER_BLOODVOMIT: return "T_PLAYER_BLOODVOMIT_A.mp4";

        case CLIP_HUB_CORRIDOR:         return "T_PRERENDER_CORRIDO.mp4";
        case CLIP_LOSS_TOILET_STAIRS:   return "T_PRERENDER_TOILET_STAIRS.mp4";
        case CLIP_LOSS_DEATH:           return "T_PRERENDER_TOILET_STAIRS_DEATH.mp4";
        case CLIP_ENDING_DOOR:          return "T_PRERENDER_DOOR_OPEN.mp4";
        case CLIP_ENDING_PUNISHMENT:    return "T_PRERENDER_PUNISHMENT.mp4";
        case CLIP_ENDING_CRIME:         return "T_PRERENDER_CRIME.mp4";
        case CLIP_ENDING_PAINFUL:       return "T_PRERENDER_PAINFUL.mp4";
        case CLIP_ENDING_PUKEY:         return "T_PRERENDER_PUKEY.mp4";
        case CLIP_ENDING_PUKEY_CORRIDO: return "T_PRERENDER_PUKEY_CORRIDO.mp4";
        case CLIP_ENDING_SPECIAL_ART:
            return special_art[rng ? dgs_rng_range(rng, 0, 3) : 0];
        case CLIP_SPECIALART_000:       return "T_SPECIALART_000.mp4";
        case CLIP_SPECIALART_030:       return "T_SPECIALART_030.mp4";
        case CLIP_EVENT_010_090:        return "T_EVENT_010_090.mp4";
        case CLIP_EVENT_030_030:        return "T_EVENT_030_030.mp4";

        default:
            return NULL;
    }
}

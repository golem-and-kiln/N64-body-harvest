/* Signpost prompt strings, LZ decompression, and rolling HUD prompt helpers. */

#include "game_api.h"
#include "comms/signposts_and_prompts_helpers.h"

/* Converts a 32-bit address stored in a u32 global to a typed pointer without a pointer cast. */
static void *Comms_ResolvePtr(u32 addr) {
    BhCommsHelperAddrConv conv;

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Packs a small integer argument into void * for fixed-signature Render_Routine_057 calls. */
static void *Comms_PackArg(s32 value) {
    BhCommsHelperAddrConv conv;

    conv.addr = (uintptr_t)value;
    return conv.ptr;
}

/* Converts a string literal to u8 * via void * without a pointer cast. */
static u8 *Comms_TextArg(void *str) {
    return str;
}

void BhRender_SyncViewportGlobals(void) {
    gBhConst_0117 = gBhConst_0118;
    gBhConst_0119 = gBhConst_0120;
    gBhConst_0121 = gBhConst_0122;
    gBhState_0357 = gBhState_0358;
}

void Comms_Routine_033(void) {
    if ((Comms_Routine_018() == BH_COMMS_HELPER_STATE_NONE) &&
        ((gBhState_0068 == BH_COMMS_GAME_STATE_1) || (gBhState_0068 == BH_COMMS_GAME_STATE_6)) &&
        (Comms_Routine_018() != 1)) {
        if (gBhConst_0123 != 0) {
            Comms_Routine_032();
            gBhConst_0126 = 1;
            Comms_Routine_027((u16)gBhConst_0125);
            gBhConst_0123 = 0;
            return;
        }
        if (gBhState_0362 == BH_COMMS_HELPER_STATE_NONE) {
            Comms_Routine_031();
        }
    }
}

u8 Comms_Routine_034(void) {
    const u8 *speaker_table = Comms_ResolvePtr(gBhConst_0119);

    return speaker_table[gBhState_0359];
}

void Comms_Routine_035(void) {
    if (gBhConst_0123 != 0) {
        Comms_Routine_029(0, 0);
    }
}

void Comms_InitSignStrings(void) {
    void *dim_rb = Comms_PackArg(BH_SIGN_DIM_COLOR_RB);

    Render_Routine_057(Comms_TextArg("\n"), NULL, 0, NULL);
    gBhConst_0131 = 0;
    if (gBhState_0091 >= BH_SIGN_STICK_POS_THRESHOLD) {
        gBhConst_0129 = 0;
    }
    if (gBhState_0091 < BH_SIGN_STICK_NEG_THRESHOLD) {
        gBhConst_0129 = 1;
    }
    Render_Routine_057(Comms_TextArg("%X%Y"), NULL, 0, NULL);
    Render_Routine_057(Comms_TextArg("%@"), NULL, BH_SIGN_PROMPT_ROW_Y, NULL);

    if (gBhConst_0129 != 0) {
        switch ((s16)gBhConst_0029) {
        case BH_SIGN_LANG_GERMAN:
            Render_Routine_033();
            Render_Routine_057(Comms_TextArg("       Ja      "), NULL, 0, NULL);
            Render_Routine_057(Comms_TextArg("%CNein\n"), dim_rb, BH_SIGN_DIM_COLOR_G, dim_rb);
            break;
        case BH_SIGN_LANG_FRENCH:
            Render_Routine_033();
            Render_Routine_057(Comms_TextArg("       Oui      "), NULL, 0, NULL);
            Render_Routine_057(Comms_TextArg("%CNon\n"), dim_rb, BH_SIGN_DIM_COLOR_G, dim_rb);
            break;
        case BH_SIGN_LANG_ENGLISH:
        default:
            Render_Routine_033();
            Render_Routine_057(Comms_TextArg("       Yes      "), NULL, 0, NULL);
            Render_Routine_057(Comms_TextArg("%CNo\n"), dim_rb, BH_SIGN_DIM_COLOR_G, dim_rb);
            break;
        }
    } else {
        switch ((s16)gBhConst_0029) {
        case BH_SIGN_LANG_GERMAN:
            Render_Routine_057(Comms_TextArg("       %CJa      "), dim_rb, BH_SIGN_DIM_COLOR_G, dim_rb);
            Render_Routine_033();
            Render_Routine_057(Comms_TextArg("Nein\n"), NULL, 0, NULL);
            break;
        case BH_SIGN_LANG_FRENCH:
            Render_Routine_057(Comms_TextArg("       %COui      "), dim_rb, BH_SIGN_DIM_COLOR_G, dim_rb);
            Render_Routine_033();
            Render_Routine_057(Comms_TextArg("Non\n"), NULL, 0, NULL);
            break;
        case BH_SIGN_LANG_ENGLISH:
        default:
            Render_Routine_057(Comms_TextArg("       %CYes      "), dim_rb, BH_SIGN_DIM_COLOR_G, dim_rb);
            Render_Routine_033();
            Render_Routine_057(Comms_TextArg("No\n"), NULL, 0, NULL);
            break;
        }
    }

    if (Core_Routine_031(0, BH_INPUT_CONFIRM_MASK) != 0) {
        gBhConst_0131 = 1;
    }
}

s32 Comms_InitMessages(u8 *msg_code) {
    s32 key_num = 0;
    u8 tens_digit = msg_code[1];
    u8 ones_digit;

    osSyncPrintf("%c\n", tens_digit);
    if ((tens_digit >= BH_ASCII_DIGIT_ZERO) && (tens_digit < BH_ASCII_DIGIT_END)) {
        key_num = ((tens_digit - BH_ASCII_DIGIT_ZERO) * BH_DECIMAL_RADIX) & 0xFF;
    } else {
        osSyncPrintf("Character read as key number was not a digit\n", tens_digit);
    }

    ones_digit = msg_code[2];
    osSyncPrintf("%c\n", ones_digit);
    if ((ones_digit >= BH_ASCII_DIGIT_ZERO) && (ones_digit < BH_ASCII_DIGIT_END)) {
        key_num = ((key_num + ones_digit) - BH_ASCII_DIGIT_ZERO) & 0xFF;
    } else {
        osSyncPrintf("Character read as key number was not a digit\n", ones_digit);
    }

    return key_num;
}

void Comms_Routine_036(void) {
    gBhConst_0128 = 0;
}

void Comms_Routine_037(s32 *src_header, void *dst_buf) {
    void *src_raw = src_header;
    const BhLzBlockHeader *hdr = src_raw;
    u8 *src_bytes = src_raw;
    void *match_raw = &src_bytes[hdr->match_offset];
    const u16 *match_pairs = match_raw;
    void *lit_raw = &src_bytes[hdr->literal_offset];
    const u8 *literals = lit_raw;
    void *bits_raw = &src_bytes[sizeof(BhLzBlockHeader)];
    const u32 *bit_words = bits_raw;
    u8 *dst = dst_buf;
    const u8 *dst_end = &dst[hdr->uncompressed_size];
    s32 bits_left = 0;
    u32 bit_word = 0;

    do {
        if (bits_left == 0) {
            bit_word = *bit_words++;
            bits_left = BH_LZ_BITS_PER_WORD;
        }
        if ((bit_word & BH_LZ_HIGH_BIT_MASK) != 0) {
            *dst++ = *literals++;
        } else {
            u16 token = *match_pairs++;
            s32 copy_len = (token >> BH_LZ_LEN_SHIFT) + BH_LZ_MIN_MATCH_LEN;
            u32 dist_m1 = token & BH_LZ_DIST_MASK;
            const u8 *match_src = (dst - dist_m1) - 1;

            do {
                *dst++ = *match_src++;
                copy_len--;
            } while (copy_len != 0);
        }
        bit_word <<= 1;
        bits_left--;
    } while (dst != dst_end);
}

void Comms_Routine_038(s32 message_ptr) {
    gBhState_0379 = 0;
    gBhState_0376 = 0;
    gBhState_0377 = 0;
    gBhState_0381 = 0;
    gBhState_0382 = 0;
    gBhState_0383 = message_ptr;
    gBhState_0384 = BH_PROMPT_ID_NONE;
}

void Comms_Routine_039(u8 *text) {
    s8 *dst = &gBhState_0386;
    const u8 *src = &text[1];
    u8 ch = text[0];

    gBhState_0385 = ch;
    if (ch != 0) {
        ch = *src;
        while (ch != 0) {
            *dst++ = (s8)ch;
            src++;
            ch = *src;
        }
    }
    *dst = BH_COMMS_NEWLINE;
    gBhState_0243 = gBhState_0212;
}

void Comms_Routine_040(u8 *text) {
    void *ring_raw = &gBhState_0375;
    BhPromptLineSlot *ring = ring_raw;
    u8 *dst = ring[gBhState_0377].text;
    const u8 *src = text;
    u8 ch = *src;
    s32 count = 1;
    u16 next_slot;

    while (ch != 0) {
        if ((ch & BH_CHAR_MULTIBYTE_FLAG) && ((s16)gBhConst_0029 == BH_SIGN_LANG_JAPANESE)) {
            *dst++ = ch;
            src++;
            ch = *src;
            count++;
        }
        *dst++ = ch;
        if (count >= BH_PROMPT_LINE_LEN) {
            break;
        }
        count++;
        src++;
        ch = *src;
    }
    *dst = 0;

    next_slot = (u16)(gBhState_0377 + 1);
    gBhState_0377 = (next_slot == BH_PROMPT_RING_COUNT) ? 0 : next_slot;
}

void Comms_Routine_041(s16 prompt_id) {
    void *en_raw = &gBhConst_0137;
    const BhPromptTableEntry *en_table = en_raw;
    void *fr_raw = &gBhConst_0138;
    const BhPromptTableEntry *fr_table = fr_raw;
    void *de_raw = &gBhConst_0139;
    const BhPromptTableEntry *de_table = de_raw;
    s16 resolved_id = prompt_id;

    if ((resolved_id == gBhState_0384) && (gBhState_0379 != 0)) {
        return;
    }

    if ((resolved_id == BH_PROMPT_ALERT_ID_1) ||
        (resolved_id == BH_PROMPT_ALERT_ID_23) ||
        (resolved_id == BH_PROMPT_ALERT_ID_24)) {
        Audio_Routine_055(NULL, BH_PROMPT_SFX_ALERT, 0.0f, 0, 0.3f);
    }

    gBhState_0384 = resolved_id;
    if (resolved_id < BH_PROMPT_LOCALIZED_COUNT) {
        switch ((s16)gBhConst_0029) {
        case BH_SIGN_LANG_FRENCH:
            Comms_Routine_040(fr_table[resolved_id].text);
            return;
        case BH_SIGN_LANG_GERMAN:
            Comms_Routine_040(de_table[resolved_id].text);
            return;
        case BH_SIGN_LANG_ENGLISH:
        default:
            Comms_Routine_040(en_table[resolved_id].text);
            return;
        }
    }

    if (resolved_id == BH_PROMPT_BROKEN_INDEX) {
        osSyncPrintf("broken index!\n");
        if ((s16)gBhConst_0029 == BH_SIGN_LANG_FRENCH) {
            resolved_id = BH_PROMPT_REMAP_FRENCH;
        }
        if ((s16)gBhConst_0029 == BH_SIGN_LANG_GERMAN) {
            resolved_id = BH_PROMPT_REMAP_GERMAN;
        }
    }
    Comms_Routine_040(en_table[resolved_id].text);
}

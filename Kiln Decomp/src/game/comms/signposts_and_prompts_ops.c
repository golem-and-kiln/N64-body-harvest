/* Localized prompt table lookup and rolling HUD status/prompt text rendering. */

#include "game_api.h"
#include "comms/signposts_and_prompts_ops.h"

u8 *Comms_Routine_042(s16 prompt_id) {
    void *en_raw = &gBhConst_0137;
    const BhOpsPromptTableEntry *en_table = en_raw;
    void *fr_raw = &gBhConst_0138;
    const BhOpsPromptTableEntry *fr_table = fr_raw;
    void *de_raw = &gBhConst_0139;
    const BhOpsPromptTableEntry *de_table = de_raw;

    if (prompt_id < BH_OPS_PROMPT_LOCALIZED_COUNT) {
        switch ((s16)gBhConst_0029) {
        case BH_OPS_LANG_FRENCH:
            return fr_table[prompt_id].text;
        case BH_OPS_LANG_GERMAN:
            return de_table[prompt_id].text;
        case BH_OPS_LANG_ENGLISH:
        default:
            return en_table[prompt_id].text;
        }
    }
    return en_table[prompt_id].text;
}

void Comms_Routine_043(void) {
    void *ring_raw = &gBhState_0375;
    BhOpsPromptLineSlot *ring = ring_raw;
    void *scroll_raw = &gBhState_0380;
    BhOpsPromptScrollState *scroll_state = scroll_raw;
    void *emit_raw = Render_Routine_057;
    BhOpsFormatTextFn emit_text = emit_raw;
    s32 queue_has_items;
    s32 can_advance_queue;
    u16 duration;
    u16 next_slot;

    if (gBhState_0004 == BH_OPS_BANNER_COLOR_MODE_ALT) {
        gBhState_0231 = BH_OPS_BANNER_ALT_R;
        gBhState_0233 = BH_OPS_BANNER_ALT_G;
        gBhState_0235 = BH_OPS_BANNER_ALT_B;
    } else {
        gBhState_0231 = BH_OPS_BANNER_DEF_R;
        gBhState_0233 = BH_OPS_BANNER_DEF_G;
        gBhState_0235 = BH_OPS_BANNER_DEF_B;
    }

    emit_text("%X%i%r%@%s\n", 0, BH_OPS_BANNER_POS_X, 0, &gBhState_0385);

    queue_has_items = (gBhState_0377 != gBhState_0376) || (gBhState_0379 != 0);
    if (!queue_has_items || (gBhState_0067 == 0)) {
        return;
    }

    can_advance_queue = (gBhState_0379 == 0) ||
                        (((s32)gBhState_0379 >= BH_OPS_PROMPT_MIN_WAIT_TICKS) &&
                         ((s32)gBhState_0379 < BH_OPS_PROMPT_MAX_WAIT_TICKS) &&
                         (gBhState_0377 != gBhState_0376));
    if ((Comms_Routine_023() == 0) && can_advance_queue) {
        gBhState_0381 = gBhState_0379;
        gBhState_0382 = scroll_state->slide_x;
        scroll_state->prev_slot = (u16)(((s32)gBhState_0376 + (BH_OPS_PROMPT_RING_COUNT - 1)) % BH_OPS_PROMPT_RING_COUNT);

        duration = (u16)((((s32)Render_Routine_054(ring[gBhState_0376].text, 0) + BH_OPS_PROMPT_WIDTH_BIAS) /
                          BH_OPS_PROMPT_WIDTH_DIVISOR) +
                         BH_OPS_PROMPT_BASE_TICKS);
        gBhState_0379 = duration;
        gBhState_0378 = duration;
        if (gBhState_0381 != 0) {
            gBhState_0379 = (u16)(duration - BH_OPS_PROMPT_PRE_ROLL_TICKS);
        }

        scroll_state->slide_x = 0U;
        next_slot = (u16)(gBhState_0376 + 1);
        gBhState_0376 = (next_slot == BH_OPS_PROMPT_RING_COUNT) ? 0 : next_slot;
    }

    if ((gBhState_0379 != 0) && (Comms_Routine_023() == 0)) {
        u16 remaining = (u16)(gBhState_0379 - 1);

        gBhState_0379 = remaining;
        if ((s32)remaining <= ((s32)gBhState_0378 - BH_OPS_PROMPT_PRE_ROLL_TICKS)) {
            s32 active_slot = ((s32)gBhState_0376 + (BH_OPS_PROMPT_RING_COUNT - 1)) % BH_OPS_PROMPT_RING_COUNT;

            emit_text(
                "%W",
                BH_OPS_PROMPT_WINDOW_LEFT,
                BH_OPS_PROMPT_WINDOW_TOP,
                BH_OPS_PROMPT_WINDOW_RIGHT,
                BH_OPS_PROMPT_WINDOW_BOTTOM
            );
            emit_text(
                "%C%a",
                BH_OPS_PROMPT_TEXT_RGBA,
                BH_OPS_PROMPT_TEXT_RGBA,
                BH_OPS_PROMPT_TEXT_RGBA,
                BH_OPS_PROMPT_TEXT_RGBA
            );
            emit_text("%Y", BH_OPS_PROMPT_POS_Y);
            emit_text("%X", (s32)scroll_state->slide_x * BH_OPS_PROMPT_FIXED_SHIFT);
            scroll_state->slide_x = (u16)(scroll_state->slide_x - BH_OPS_PROMPT_SLIDE_STEP);
            emit_text("%@%s", BH_OPS_PROMPT_COL_X, BH_OPS_PROMPT_ROW_Y, ring[active_slot].text);

            if (gBhState_0381 != 0) {
                gBhState_0381 -= 1;
                emit_text("%X", (s32)gBhState_0382 * BH_OPS_PROMPT_FIXED_SHIFT);
                gBhState_0382 = (u16)(gBhState_0382 - BH_OPS_PROMPT_SLIDE_STEP);
                emit_text("%@%s", BH_OPS_PROMPT_COL_X, BH_OPS_PROMPT_ROW_Y, ring[scroll_state->prev_slot].text);
            }

            emit_text(
                "%C%a",
                BH_OPS_PROMPT_RESET_RGB,
                BH_OPS_PROMPT_RESET_RGB,
                BH_OPS_PROMPT_RESET_RGB,
                BH_OPS_PROMPT_RESET_ALPHA
            );
            emit_text("%X", 0);
            emit_text("%Y", 0);
        }
    }
}

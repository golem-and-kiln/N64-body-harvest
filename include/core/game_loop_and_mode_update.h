#ifndef CORE_GAME_LOOP_AND_MODE_UPDATE_H
#define CORE_GAME_LOOP_AND_MODE_UPDATE_H

#include "common.h"

/* Mission script pool capacities and record sizes. */
#define BH_MSN_RULE_MAX          0x7F
#define BH_MSN_COND_MAX          0xFE
#define BH_MSN_CMD_MAX           0xFE
#define BH_MSN_INFO_MAX          0x3F
#define BH_MSN_RAND_OBJ_MAX      0x10
#define BH_MSN_TEXT_SLOTS_MIN    4

/* Per-mission dialogue/text table dimensions in gArenaWork_0199. */
#define BH_MSN_TEXT_BLOCK_STRIDE 0x226
#define BH_MSN_TEXT_ENTRY_STRIDE 0x32

/* Bitmasks for BhMissionInfo::mission_and_flag. */
#define BH_MSN_INFO_MISSION_MASK 0x7FU
#define BH_MSN_INFO_FLAG_ALT     0x80U

/* Sentinel value for unassigned rule action index. */
#define BH_MSN_ACTION_NONE       0xFFU

/* Mission rule trigger types stored in BhMissionRule::trigger_type. */
typedef enum BhMissionRuleType {
    BH_MSN_RULE_TYPE_1 = 1, /* Rule marker 0xB7: executed via GameLoop_060 */
    BH_MSN_RULE_TYPE_2 = 2, /* Rule marker 0x82: secondary rule group */
    BH_MSN_RULE_TYPE_3 = 3  /* Rule marker 0x83: tertiary rule group */
} BhMissionRuleType;

/* Mission bytecode tokens and condition/command opcodes. */
typedef enum BhMissionToken {
    BH_MSN_TOK_ESC_80        = 0x80, /* Two-byte text stream token */
    BH_MSN_TOK_ESC_81        = 0x81, /* Two-byte text stream token */
    BH_MSN_TOK_RULE_82       = 0x82, /* Starts a type-2 mission rule */
    BH_MSN_TOK_RULE_83       = 0x83, /* Starts a type-3 mission rule */
    BH_MSN_TOK_END_84        = 0x84, /* Terminates mission rule loop */
    BH_MSN_TOK_END_85        = 0x85, /* Terminates mission rule loop */
    BH_MSN_TOK_END_86        = 0x86, /* Terminates mission rule loop */
    BH_MSN_TOK_RAND_END      = 0x87, /* Terminates weighted random object list */
    BH_MSN_TOK_COND_PREFIX   = 0x88, /* Optional condition prefix token */
    BH_MSN_OP_CMP_A          = 0x89, /* Comparison / timer comparator A */
    BH_MSN_OP_CMP_B          = 0x8A, /* Comparison / timer comparator B */
    BH_MSN_TOK_TILES_FROM    = 0x8B, /* Expected after 0x89/0x8A object checks */
    BH_MSN_TOK_TEXT_SLOT     = 0x90, /* Advances to next 0x32-byte text slot */
    BH_MSN_OP_PAIR_91        = 0x91, /* Condition op taking secondary obj ref */
    BH_MSN_OP_PAIR_92        = 0x92, /* Condition op taking secondary obj ref */
    BH_MSN_OP_TIMER          = 0x94, /* Timer condition expecting comparator + seconds */
    BH_MSN_TOK_SECONDS       = 0x97, /* Expected after timer comparator value */
    BH_MSN_REF_1ARG_99       = 0x99, /* Object ref with 1 operand byte */
    BH_MSN_REF_1ARG_9A       = 0x9A, /* Object ref with 1 operand byte */
    BH_MSN_REF_1ARG_9B       = 0x9B, /* Object ref with 1 operand byte */
    BH_MSN_CMD_9E            = 0x9E, /* Command taking optional 0xB4 + ref index */
    BH_MSN_OP_TIMER_CMP_A    = 0xA6, /* Rewritten timer op when comparator is 0x89 */
    BH_MSN_OP_TIMER_CMP_B    = 0xA7, /* Rewritten timer op when comparator is 0x8A */
    BH_MSN_CMD_END           = 0xA9, /* Mission command stream terminator */
    BH_MSN_TOK_INFO_AC       = 0xAC, /* Mission info entry with flag bit clear */
    BH_MSN_REF_2ARG_AD       = 0xAD, /* Object ref with 2 operand bytes */
    BH_MSN_TOK_INFO_AE       = 0xAE, /* Mission info entry with flag bit set */
    BH_MSN_REF_1ARG_AF       = 0xAF, /* Object ref with 1 operand byte */
    BH_MSN_TOK_COND_B2       = 0xB2, /* Single-byte condition opcode */
    BH_MSN_TOK_COND_B3       = 0xB3, /* Single-byte condition opcode */
    BH_MSN_TOK_RAND_REF      = 0xB4, /* Prefix before nested object ref in 0x9E */
    BH_MSN_TOK_RULE_B7       = 0xB7  /* Starts a type-1 mission rule */
} BhMissionToken;

/* Union for converting between 32-bit guest addresses and host pointers without plain casts. */
typedef union BhMissionAddrConv {
    uintptr_t addr;
    void *ptr;
    u8 *u8_ptr;
    const u8 *cu8_ptr;
    s16 *s16_ptr;
} BhMissionAddrConv;

/* 3-byte object or location reference parsed by GameLoop_050. */
typedef struct BhMissionObjRef {
    u8 kind;     /* 0x00: Reference opcode byte */
    u8 param1;   /* 0x01: First operand byte */
    u8 param2;   /* 0x02: Second operand byte */
} BhMissionObjRef;

/* 3-byte mission action command stored in gArenaWork_0184. */
typedef struct BhMissionCommand {
    u8 opcode;   /* 0x00: Action command opcode (0xA9 = end) */
    u8 arg1;     /* 0x01: Primary command operand */
    u8 arg2;     /* 0x02: Secondary command operand or object-ref index */
} BhMissionCommand;

/* 2-byte mission slot entry anchored at gBhState_0184. */
typedef struct BhMissionSlotPair {
    u8 slot_00;  /* 0x00: Parsed byte written by GameLoop_054 */
    u8 slot_01;  /* 0x01: Runtime actor slot index */
} BhMissionSlotPair;

/* 4-byte mission info record stored in gArenaWork_0201. */
typedef struct BhMissionInfo {
    u8 mission_and_flag;   /* 0x00: Bits 0..6 = mission index, bit 7 = alt info flag */
    BhMissionObjRef target;/* 0x01..0x03: Parsed object reference */
} BhMissionInfo;

/* 9-byte mission condition record stored in gBhState_0190. */
typedef struct BhMissionCondition {
    BhMissionObjRef primary;   /* 0x00..0x02: Primary subject reference */
    BhMissionObjRef secondary; /* 0x03..0x05: Secondary target reference */
    u8 value_06;               /* 0x06: Scalar threshold or operand byte */
    u8 value_07;               /* 0x07: Timer threshold byte */
    u8 op;                     /* 0x08: Condition comparison/operator opcode */
} BhMissionCondition;

/* 6-byte mission rule header stored in gArenaWork_0180. */
typedef struct BhMissionRule {
    u8 trigger_type; /* 0x00: BhMissionRuleType (1, 2, or 3) */
    u8 mission_id;   /* 0x01: Owning mission index */
    u8 cond_start;   /* 0x02: Starting index in gBhState_0190 */
    u8 cond_count;   /* 0x03: Number of conditions attached to this rule */
    u8 action_idx;   /* 0x04: Starting index in gArenaWork_0184 (0xFF = none) */
    u8 slot_05;      /* 0x05: Trailing alignment byte */
} BhMissionRule;

#endif /* CORE_GAME_LOOP_AND_MODE_UPDATE_H */

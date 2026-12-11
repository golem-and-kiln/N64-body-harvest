#ifndef BH_STRUCTS_H
#define BH_STRUCTS_H

#include "common.h"

/* Shared Body Harvest geometric and engine structures. */

typedef struct Vec3f {
    f32 x;
    f32 y;
    f32 z;
} Vec3f;

typedef struct Vec3s {
    s16 x;
    s16 y;
    s16 z;
} Vec3s;

typedef struct BhMatrix4f {
    f32 m[4][4];
} BhMatrix4f;

typedef struct BhListNode {
    struct BhListNode *next;
    struct BhListNode *prev;
    u32 flags;
    void *owner;
} BhListNode;

typedef struct BhMesgQueue {
    void *mtqueue;
    void *fullqueue;
    s32 valid_count;
    s32 first_index;
    s32 msg_count;
    void **msg_buffer;
} BhMesgQueue;

typedef struct BhOsEventState {
    void *message_queue;
    void *message;
} BhOsEventState;

typedef struct BhActorWork {
    s16 type_id;
    s16 state_flags;
    s32 active_mask;
    Vec3f position;
    Vec3f velocity;
    Vec3s rotation;
    s16 health;
    s16 timer;
    s16 target_id;
    s16 owner_id;
    void *model_data;
    void *script_fn;
} BhActorWork;

typedef struct BhVehicleWork {
    s16 vehicle_type;
    s16 status_flags;
    Vec3f position;
    Vec3f velocity;
    Vec3s rotation;
    s16 hull_hp;
    s16 fuel_level;
    s16 ammo_primary;
    s16 ammo_secondary;
    void *driver_actor;
    void *turret_state;
} BhVehicleWork;

typedef struct BhBuildingWork {
    s16 building_id;
    s16 intact_flags;
    Vec3f position;
    s16 yaw;
    s16 door_state;
    void *mesh_ptr;
} BhBuildingWork;

typedef struct BhCameraWork {
    Vec3f eye;
    Vec3f look_at;
    Vec3f up;
    f32 fov_y;
    f32 near_plane;
    f32 far_plane;
    s16 mode;
    s16 shake_timer;
} BhCameraWork;

typedef struct BhLevelHeader {
    u32 post_data_size;
    u32 tex_block_size;
    u32 palette_size;
    u32 tree_count;
    u32 building_count;
    u32 trigger_count;
    u32 wave_count;
    u32 mission_count;
} BhLevelHeader;

typedef struct BhAudioChannel {
    s16 sound_id;
    s16 state;
    s16 volume;
    s16 pan;
    s32 timer;
    void *owner_obj;
} BhAudioChannel;

typedef struct BhSaveSlot {
    u32 magic_id;
    u16 checksum;
    u16 era_unlocked_mask;
    u32 score_total;
    u16 humans_saved[8];
    u16 weapons_unlocked;
} BhSaveSlot;

#endif /* BH_STRUCTS_H */

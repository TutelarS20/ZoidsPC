#ifndef ZOIDS_ZOID_VS3_H
#define ZOIDS_ZOID_VS3_H

#include "types.h"

typedef struct ZoidVs3Ext {
    f32 slide_heading;
    f32 slide_speed;
    u32 flags_1c04;
    u8 b_1e87;
    u8 object_index_1e89;
    f32 f_1e94;
    s32 drift_timer_1ca0;
    s32 flight_mode_170;
    s16 option6_16c;
    f32 child_anim_previous_1a4c[3];
    f32 child_anim_delta_1a58[3];
    f32 child_anim_current_1a64[3];
    f32 anim_rate_1de8;
    s32 ai_high_mode_98;
    f32 ai_high_target_9c;
    s32 ai_high_status_ac;
    s32 walk_block_timer_1cb8;
    f32 walk_block_heading_1cbc;
    s32 start_height_20ac;
    s32 start_height_mode_20b0;
    s32 init_field_1a74;
    s32 init_field_148;
    s32 init_field_14c;
    f32 walk_steer_rate_1cac;
    f32 walk_roll_rate_1af4;
    void *target_joint_1ae4;
    s32 step_timer_1dd8;
    u16 ground_flags_1eac;
    s32 anim_attack_flag_1df4;
    s32 anim_selected_1de4;
    s16 ground_object_1eb8;
    u16 contact_flags_1eb4;
    f32 object_distance_1e8c;
    f32 *object_position_1e90;
    f32 safe_position_1ebc[3];
    s32 field_1c14;
    s32 timer_1dfc;
    s32 timer_1ccc;
    f32 anti_vector_1cc0[3];
    f32 position_cache_1a34[3];
    f32 position_cache_1a8c[3];
    f32 horizontal_distances_1f48[16];
    f32 fly_b_pitch_1d58;
    f32 fly_b_heading_1d5c;
    f32 fly_b_speed_1d60;
    f32 pad_angle_1c68;
    f32 pad_length_sq_1c6c;
    f32 pad_length_1c70;
    s32 melee_input_frames;
    bool melee_over_fire;
} ZoidVs3Ext;

ZoidVs3Ext *zoid_vs3(const void *zoid);
void zoid_vs3_reset(void);

#endif

#ifndef ZOIDS_THP_IDCT_INTERNAL_H
#define ZOIDS_THP_IDCT_INTERNAL_H

/* Private THP IDCT macro family; expanded inside thp_decompress.c. */

#define THP_IDCT_NOYPOS_VARS(ID) \
    register THPSample *out1_##ID; \
    register THPSample *out0_##ID; \
    register u32 off1_##ID; \
    register u32 off0_##ID; \
    register u32 itmp0_2_##ID; \
    register u32 wid_##ID; \
    register THPSample *obase_##ID; \
    register u32 itmp3_##ID; \
    register u32 itmp2_##ID; \
    register u32 itmp1_##ID; \
    register u32 itmp0_##ID; \
    register f32 bias_##ID; \
    register f32 cc2c6a_##ID; \
    register f32 cc2c6s_##ID; \
    register f32 cc2_##ID; \
    register f32 cc4_##ID; \
    register f32 tmp23_##ID; \
    register f32 tmp22_##ID; \
    register f32 tmp21_##ID; \
    register f32 tmp20_##ID; \
    register f32 tmp13_##ID; \
    register f32 tmp12_##ID; \
    register f32 tmp11_##ID; \
    register f32 tmp10_##ID; \
    register f32 tmp9_##ID; \
    register f32 tmp8_##ID; \
    register f32 tmp7_##ID; \
    register f32 tmp6_##ID; \
    register f32 tmp5_##ID; \
    register f32 tmp4_##ID; \
    register f32 tmp3_##ID; \
    register f32 tmp2_##ID; \
    register f32 tmp1_##ID; \
    register f32 tmp0_##ID; \
    register f32 *ws_##ID; \
    register f32 *q_##ID; \
    register THPCoeff *in_##ID; \
    register u32 xPos_##ID;

#define THP_IDCT_NOYPOS(ID, IN_, XPOS_) { \
    xPos_##ID = (XPOS_); \
    in_##ID = (IN_); \
    cc4_##ID = 1.414213562F; \
    cc2_##ID = 1.847759065F; \
    cc2c6s_##ID = 1.082392200F; \
    cc2c6a_##ID = -2.613125930F; \
    bias_##ID = 1024.0F; \
    q_##ID = Gq; \
    ws_##ID = &__THPIDCTWorkspace[0] - 2; \
    { \
        ASM_INSN(li itmp2_##ID, 8); \
        ASM_INSN(mtctr itmp2_##ID); \
        ASM_INSN(l_loophead0_##ID: psq_l tmp10_##ID, 0(in_##ID), 0, 5); \
        ASM_INSN(psq_l tmp11_##ID, 0(q_##ID), 0, 0); \
        ASM_INSN(lwz itmp0_##ID, 12(in_##ID)); \
        ASM_INSN(lwz itmp3_##ID, 8(in_##ID)); \
        ASM_INSN(ps_mul tmp10_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(lwz itmp1_##ID, 4(in_##ID)); \
        ASM_INSN(lhz itmp2_##ID, 2(in_##ID)); \
        ASM_INSN(or. itmp0_##ID, itmp0_##ID, itmp3_##ID); \
        ASM_INSN(l_loophead1_##ID: cmpwi itmp0_##ID, 0); \
        ASM_INSN(bne l_regularidct_##ID); \
        ASM_INSN(ps_merge00 tmp0_##ID, tmp10_##ID, tmp10_##ID); \
        ASM_INSN(cmpwi itmp1_##ID, 0); \
        ASM_INSN(psq_st tmp0_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(bne l_halfidct_##ID); \
        ASM_INSN(psq_st tmp0_##ID, 16(ws_##ID), 0, 0); \
        ASM_INSN(cmpwi itmp2_##ID, 0); \
        ASM_INSN(psq_st tmp0_##ID, 24(ws_##ID), 0, 0); \
        ASM_INSN(bne l_quarteridct_##ID); \
        ASM_INSN(addi q_##ID, q_##ID, 8*sizeof(f32)); \
        ASM_INSN(psq_stu tmp0_##ID, 32(ws_##ID), 0, 0); \
        ASM_INSN(addi in_##ID, in_##ID, 8*sizeof(THPCoeff)); \
        ASM_INSN(bdnz l_loophead0_##ID); \
        ASM_INSN(b l_loopend_##ID); \
        ASM_INSN(l_quarteridct_##ID: addi in_##ID, in_##ID, 8*sizeof(THPCoeff)); \
        ASM_INSN(ps_msub tmp2_##ID, tmp10_##ID, cc2_##ID, tmp10_##ID); \
        ASM_INSN(addi q_##ID, q_##ID, 8*sizeof(f32)); \
        ASM_INSN(ps_merge00 tmp9_##ID, tmp10_##ID, tmp10_##ID); \
        ASM_INSN(lwz itmp1_##ID, 4(in_##ID)); \
        ASM_INSN(ps_sub tmp1_##ID, cc2_##ID, cc2c6s_##ID); \
        ASM_INSN(ps_msub tmp3_##ID, tmp10_##ID, cc4_##ID, tmp2_##ID); \
        ASM_INSN(lhz itmp2_##ID, 2(in_##ID)); \
        ASM_INSN(ps_merge11 tmp5_##ID, tmp10_##ID, tmp2_##ID); \
        ASM_INSN(psq_l tmp11_##ID, 0(q_##ID), 0, 0); \
        ASM_INSN(ps_nmsub tmp4_##ID, tmp10_##ID, tmp1_##ID, tmp3_##ID); \
        ASM_INSN(ps_add tmp7_##ID, tmp9_##ID, tmp5_##ID); \
        ASM_INSN(psq_l tmp10_##ID, 0(in_##ID), 0, 5); \
        ASM_INSN(ps_merge11 tmp6_##ID, tmp3_##ID, tmp4_##ID); \
        ASM_INSN(ps_sub tmp5_##ID, tmp9_##ID, tmp5_##ID); \
        ASM_INSN(lwz itmp0_##ID, 12(in_##ID)); \
        ASM_INSN(ps_add tmp8_##ID, tmp9_##ID, tmp6_##ID); \
        ASM_INSN(lwz itmp3_##ID, 8(in_##ID)); \
        ASM_INSN(ps_sub tmp6_##ID, tmp9_##ID, tmp6_##ID); \
        ASM_INSN(psq_stu tmp7_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_merge10 tmp6_##ID, tmp6_##ID, tmp6_##ID); \
        ASM_INSN(psq_stu tmp8_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_merge10 tmp5_##ID, tmp5_##ID, tmp5_##ID); \
        ASM_INSN(or itmp0_##ID, itmp0_##ID, itmp3_##ID); \
        ASM_INSN(psq_stu tmp6_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_mul tmp10_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(psq_stu tmp5_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(bdnz l_loophead1_##ID); \
        ASM_INSN(b l_loopend_##ID); \
        ASM_INSN(l_halfidct_##ID: psq_l tmp1_##ID, 4(in_##ID), 0, 5); \
        ASM_INSN(psq_l tmp9_##ID, 8(q_##ID), 0, 0); \
        ASM_INSN(addi in_##ID, in_##ID, 8*sizeof(THPCoeff)); \
        ASM_INSN(ps_mul tmp1_##ID, tmp1_##ID, tmp9_##ID); \
        ASM_INSN(addi q_##ID, q_##ID, 8*sizeof(f32)); \
        ASM_INSN(ps_sub tmp3_##ID, tmp10_##ID, tmp1_##ID); \
        ASM_INSN(ps_add tmp2_##ID, tmp10_##ID, tmp1_##ID); \
        ASM_INSN(lwz itmp0_##ID, 12(in_##ID)); \
        ASM_INSN(ps_madd tmp4_##ID, tmp1_##ID, cc4_##ID, tmp3_##ID); \
        ASM_INSN(ps_nmsub tmp5_##ID, tmp1_##ID, cc4_##ID, tmp2_##ID); \
        ASM_INSN(ps_mul tmp8_##ID, tmp3_##ID, cc2_##ID); \
        ASM_INSN(ps_merge00 tmp4_##ID, tmp2_##ID, tmp4_##ID); \
        ASM_INSN(lwz itmp3_##ID, 8(in_##ID)); \
        ASM_INSN(ps_nmsub tmp6_##ID, tmp1_##ID, cc2c6a_##ID, tmp8_##ID); \
        ASM_INSN(ps_merge00 tmp5_##ID, tmp5_##ID, tmp3_##ID); \
        ASM_INSN(lwz itmp1_##ID, 4(in_##ID)); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp2_##ID); \
        ASM_INSN(ps_msub tmp7_##ID, tmp10_##ID, cc2c6s_##ID, tmp8_##ID); \
        ASM_INSN(lhz itmp2_##ID, 2(in_##ID)); \
        ASM_INSN(ps_merge11 tmp2_##ID, tmp2_##ID, tmp6_##ID); \
        ASM_INSN(ps_msub tmp8_##ID, tmp3_##ID, cc4_##ID, tmp6_##ID); \
        ASM_INSN(psq_l tmp10_##ID, 0(in_##ID), 0, 5); \
        ASM_INSN(ps_add tmp9_##ID, tmp4_##ID, tmp2_##ID); \
        ASM_INSN(ps_add tmp7_##ID, tmp8_##ID, tmp7_##ID); \
        ASM_INSN(psq_l tmp11_##ID, 0(q_##ID), 0, 0); \
        ASM_INSN(ps_merge11 tmp3_##ID, tmp8_##ID, tmp7_##ID); \
        ASM_INSN(ps_sub tmp4_##ID, tmp4_##ID, tmp2_##ID); \
        ASM_INSN(psq_stu tmp9_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_add tmp0_##ID, tmp5_##ID, tmp3_##ID); \
        ASM_INSN(ps_sub tmp1_##ID, tmp5_##ID, tmp3_##ID); \
        ASM_INSN(or itmp0_##ID, itmp0_##ID, itmp3_##ID); \
        ASM_INSN(psq_stu tmp0_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_merge10 tmp1_##ID, tmp1_##ID, tmp1_##ID); \
        ASM_INSN(ps_merge10 tmp4_##ID, tmp4_##ID, tmp4_##ID); \
        ASM_INSN(psq_stu tmp1_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_mul tmp10_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(psq_stu tmp4_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(bdnz l_loophead1_##ID); \
        ASM_INSN(b l_loopend_##ID); \
        ASM_INSN(l_regularidct_##ID: psq_l tmp9_##ID, 4(in_##ID), 0, 5); \
        ASM_INSN(psq_l tmp5_##ID, 8(q_##ID), 0, 0); \
        ASM_INSN(ps_mul tmp9_##ID, tmp9_##ID, tmp5_##ID); \
        ASM_INSN(psq_l tmp2_##ID, 8(in_##ID), 0, 5); \
        ASM_INSN(psq_l tmp6_##ID, 16(q_##ID), 0, 0); \
        ASM_INSN(ps_merge01 tmp0_##ID, tmp10_##ID, tmp9_##ID); \
        ASM_INSN(psq_l tmp3_##ID, 12(in_##ID), 0, 5); \
        ASM_INSN(ps_merge01 tmp1_##ID, tmp9_##ID, tmp10_##ID); \
        ASM_INSN(psq_l tmp7_##ID, 24(q_##ID), 0, 0); \
        ASM_INSN(addi in_##ID, in_##ID, 8*sizeof(THPCoeff)); \
        ASM_INSN(ps_madd tmp4_##ID, tmp2_##ID, tmp6_##ID, tmp0_##ID); \
        ASM_INSN(ps_nmsub tmp5_##ID, tmp2_##ID, tmp6_##ID, tmp0_##ID); \
        ASM_INSN(ps_madd tmp6_##ID, tmp3_##ID, tmp7_##ID, tmp1_##ID); \
        ASM_INSN(ps_nmsub tmp7_##ID, tmp3_##ID, tmp7_##ID, tmp1_##ID); \
        ASM_INSN(addi q_##ID, q_##ID, 8*sizeof(f32)); \
        ASM_INSN(ps_add tmp0_##ID, tmp4_##ID, tmp6_##ID); \
        ASM_INSN(ps_sub tmp3_##ID, tmp4_##ID, tmp6_##ID); \
        ASM_INSN(ps_msub tmp2_##ID, tmp7_##ID, cc4_##ID, tmp6_##ID); \
        ASM_INSN(lwz itmp0_##ID, 12(in_##ID)); \
        ASM_INSN(ps_sub tmp8_##ID, tmp7_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp1_##ID, tmp5_##ID, tmp2_##ID); \
        ASM_INSN(ps_sub tmp2_##ID, tmp5_##ID, tmp2_##ID); \
        ASM_INSN(ps_mul tmp8_##ID, tmp8_##ID, cc2_##ID); \
        ASM_INSN(lwz itmp3_##ID, 8(in_##ID)); \
        ASM_INSN(ps_merge00 tmp1_##ID, tmp0_##ID, tmp1_##ID); \
        ASM_INSN(ps_nmsub tmp6_##ID, tmp5_##ID, cc2c6a_##ID, tmp8_##ID); \
        ASM_INSN(ps_msub tmp4_##ID, tmp7_##ID, cc2c6s_##ID, tmp8_##ID); \
        ASM_INSN(lwz itmp1_##ID, 4(in_##ID)); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp0_##ID); \
        ASM_INSN(ps_merge00 tmp2_##ID, tmp2_##ID, tmp3_##ID); \
        ASM_INSN(lhz itmp2_##ID, 2(in_##ID)); \
        ASM_INSN(ps_madd tmp5_##ID, tmp3_##ID, cc4_##ID, tmp6_##ID); \
        ASM_INSN(ps_merge11 tmp7_##ID, tmp0_##ID, tmp6_##ID); \
        ASM_INSN(psq_l tmp10_##ID, 0(in_##ID), 0, 5); \
        ASM_INSN(ps_sub tmp4_##ID, tmp4_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp3_##ID, tmp1_##ID, tmp7_##ID); \
        ASM_INSN(psq_l tmp11_##ID, 0(q_##ID), 0, 0); \
        ASM_INSN(ps_merge11 tmp4_##ID, tmp5_##ID, tmp4_##ID); \
        ASM_INSN(ps_sub tmp0_##ID, tmp1_##ID, tmp7_##ID); \
        ASM_INSN(ps_mul tmp10_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(ps_add tmp5_##ID, tmp2_##ID, tmp4_##ID); \
        ASM_INSN(ps_sub tmp6_##ID, tmp2_##ID, tmp4_##ID); \
        ASM_INSN(ps_merge10 tmp5_##ID, tmp5_##ID, tmp5_##ID); \
        ASM_INSN(psq_stu tmp3_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_merge10 tmp0_##ID, tmp0_##ID, tmp0_##ID); \
        ASM_INSN(psq_stu tmp6_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(psq_stu tmp5_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(or itmp0_##ID, itmp0_##ID, itmp3_##ID); \
        ASM_INSN(psq_stu tmp0_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(bdnz l_loophead1_##ID); \
        l_loopend_##ID:; \
    } \
    ws_##ID = &__THPIDCTWorkspace[0]; \
    { \
        obase_##ID = Gbase; \
        wid_##ID = Gwid; \
        ASM_INSN(psq_l tmp10_##ID, 8*0*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(slwi xPos_##ID, xPos_##ID, 2); \
        ASM_INSN(psq_l tmp11_##ID, 8*4*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(slwi off1_##ID, wid_##ID, 2); \
        ASM_INSN(psq_l tmp12_##ID, 8*2*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(mr off0_##ID, xPos_##ID); \
        ASM_INSN(ps_add tmp6_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(psq_l tmp13_##ID, 8*6*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp8_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(add off1_##ID, off0_##ID, off1_##ID); \
        ASM_INSN(ps_add tmp6_##ID, tmp6_##ID, bias_##ID); \
        ASM_INSN(li itmp0_2_##ID, 3); \
        ASM_INSN(ps_add tmp7_##ID, tmp12_##ID, tmp13_##ID); \
        ASM_INSN(add out0_##ID, obase_##ID, off0_##ID); \
        ASM_INSN(ps_sub tmp9_##ID, tmp12_##ID, tmp13_##ID); \
        ASM_INSN(ps_add tmp0_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(add out1_##ID, obase_##ID, off1_##ID); \
        ASM_INSN(ps_add tmp8_##ID, tmp8_##ID, bias_##ID); \
        ASM_INSN(mtctr itmp0_2_##ID); \
        ASM_INSN(l_loophead10_##ID: psq_l tmp4_##ID, 8*1*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_msub tmp9_##ID, tmp9_##ID, cc4_##ID, tmp7_##ID); \
        ASM_INSN(psq_l tmp5_##ID, 8*3*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp3_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(ps_add tmp1_##ID, tmp8_##ID, tmp9_##ID); \
        ASM_INSN(psq_l tmp6_##ID, 8*5*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp2_##ID, tmp8_##ID, tmp9_##ID); \
        ASM_INSN(psq_l tmp7_##ID, 8*7*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_add tmp8_##ID, tmp6_##ID, tmp5_##ID); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp5_##ID); \
        ASM_INSN(addi ws_##ID, ws_##ID, 2*sizeof(f32)); \
        ASM_INSN(ps_add tmp9_##ID, tmp4_##ID, tmp7_##ID); \
        ASM_INSN(ps_sub tmp4_##ID, tmp4_##ID, tmp7_##ID); \
        ASM_INSN(psq_l tmp10_##ID, 8*0*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_add tmp7_##ID, tmp9_##ID, tmp8_##ID); \
        ASM_INSN(ps_sub tmp5_##ID, tmp9_##ID, tmp8_##ID); \
        ASM_INSN(ps_add tmp8_##ID, tmp6_##ID, tmp4_##ID); \
        ASM_INSN(psq_l tmp11_##ID, 8*4*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_add tmp9_##ID, tmp0_##ID, tmp7_##ID); \
        ASM_INSN(ps_mul tmp8_##ID, tmp8_##ID, cc2_##ID); \
        ASM_INSN(psq_l tmp12_##ID, 8*2*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp23_##ID, tmp0_##ID, tmp7_##ID); \
        ASM_INSN(ps_madd tmp6_##ID, tmp6_##ID, cc2c6a_##ID, tmp8_##ID); \
        ASM_INSN(psq_l tmp13_##ID, 8*6*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(addi off0_##ID, off0_##ID, 2*sizeof(THPSample)); \
        ASM_INSN(psq_st tmp9_##ID, 0(out0_##ID), 0, 6); \
        ASM_INSN(ps_msub tmp4_##ID, tmp4_##ID, cc2c6s_##ID, tmp8_##ID); \
        ASM_INSN(ps_add tmp9_##ID, tmp1_##ID, tmp6_##ID); \
        ASM_INSN(ps_msub tmp5_##ID, tmp5_##ID, cc4_##ID, tmp6_##ID); \
        ASM_INSN(ps_sub tmp22_##ID, tmp1_##ID, tmp6_##ID); \
        ASM_INSN(psq_st tmp9_##ID, 8(out0_##ID), 0, 6); \
        ASM_INSN(ps_add tmp8_##ID, tmp2_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp4_##ID, tmp4_##ID, tmp5_##ID); \
        ASM_INSN(psq_st tmp8_##ID, 16(out0_##ID), 0, 6); \
        ASM_INSN(addi off1_##ID, off1_##ID, 2*sizeof(THPSample)); \
        ASM_INSN(ps_sub tmp9_##ID, tmp3_##ID, tmp4_##ID); \
        ASM_INSN(ps_add tmp20_##ID, tmp3_##ID, tmp4_##ID); \
        ASM_INSN(psq_st tmp9_##ID, 24(out0_##ID), 0, 6); \
        ASM_INSN(ps_sub tmp21_##ID, tmp2_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp6_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(psq_st tmp20_##ID, 0(out1_##ID), 0, 6); \
        ASM_INSN(ps_sub tmp8_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(ps_add tmp6_##ID, tmp6_##ID, bias_##ID); \
        ASM_INSN(psq_st tmp21_##ID, 8(out1_##ID), 0, 6); \
        ASM_INSN(ps_add tmp7_##ID, tmp12_##ID, tmp13_##ID); \
        ASM_INSN(ps_sub tmp9_##ID, tmp12_##ID, tmp13_##ID); \
        ASM_INSN(psq_st tmp22_##ID, 16(out1_##ID), 0, 6); \
        ASM_INSN(add out0_##ID, obase_##ID, off0_##ID); \
        ASM_INSN(ps_add tmp0_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(psq_st tmp23_##ID, 24(out1_##ID), 0, 6); \
        ASM_INSN(ps_add tmp8_##ID, tmp8_##ID, bias_##ID); \
        ASM_INSN(add out1_##ID, obase_##ID, off1_##ID); \
        ASM_INSN(bdnz l_loophead10_##ID); \
        ASM_INSN(psq_l tmp4_##ID, 8*1*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_msub tmp9_##ID, tmp9_##ID, cc4_##ID, tmp7_##ID); \
        ASM_INSN(psq_l tmp5_##ID, 8*3*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp3_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(ps_add tmp1_##ID, tmp8_##ID, tmp9_##ID); \
        ASM_INSN(psq_l tmp6_##ID, 8*5*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp2_##ID, tmp8_##ID, tmp9_##ID); \
        ASM_INSN(psq_l tmp7_##ID, 8*7*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_add tmp8_##ID, tmp6_##ID, tmp5_##ID); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp9_##ID, tmp4_##ID, tmp7_##ID); \
        ASM_INSN(ps_sub tmp4_##ID, tmp4_##ID, tmp7_##ID); \
        ASM_INSN(ps_add tmp7_##ID, tmp9_##ID, tmp8_##ID); \
        ASM_INSN(ps_sub tmp5_##ID, tmp9_##ID, tmp8_##ID); \
        ASM_INSN(ps_add tmp8_##ID, tmp6_##ID, tmp4_##ID); \
        ASM_INSN(ps_add tmp9_##ID, tmp0_##ID, tmp7_##ID); \
        ASM_INSN(ps_mul tmp8_##ID, tmp8_##ID, cc2_##ID); \
        ASM_INSN(ps_sub tmp23_##ID, tmp0_##ID, tmp7_##ID); \
        ASM_INSN(ps_madd tmp6_##ID, tmp6_##ID, cc2c6a_##ID, tmp8_##ID); \
        ASM_INSN(psq_st tmp9_##ID, 0(out0_##ID), 0, 6); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(ps_msub tmp4_##ID, tmp4_##ID, cc2c6s_##ID, tmp8_##ID); \
        ASM_INSN(psq_st tmp23_##ID, 24(out1_##ID), 0, 6); \
        ASM_INSN(ps_add tmp9_##ID, tmp1_##ID, tmp6_##ID); \
        ASM_INSN(ps_msub tmp5_##ID, tmp5_##ID, cc4_##ID, tmp6_##ID); \
        ASM_INSN(ps_sub tmp22_##ID, tmp1_##ID, tmp6_##ID); \
        ASM_INSN(psq_st tmp9_##ID, 8(out0_##ID), 0, 6); \
        ASM_INSN(ps_add tmp8_##ID, tmp2_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp4_##ID, tmp4_##ID, tmp5_##ID); \
        ASM_INSN(psq_st tmp22_##ID, 16(out1_##ID), 0, 6); \
        ASM_INSN(psq_st tmp8_##ID, 16(out0_##ID), 0, 6); \
        ASM_INSN(ps_sub tmp9_##ID, tmp3_##ID, tmp4_##ID); \
        ASM_INSN(ps_add tmp20_##ID, tmp3_##ID, tmp4_##ID); \
        ASM_INSN(psq_st tmp9_##ID, 24(out0_##ID), 0, 6); \
        ASM_INSN(ps_sub tmp21_##ID, tmp2_##ID, tmp5_##ID); \
        ASM_INSN(psq_st tmp20_##ID, 0(out1_##ID), 0, 6); \
        ASM_INSN(psq_st tmp21_##ID, 8(out1_##ID), 0, 6); \
    } \
}

#define THP_IDCT_Y8_VARS(ID) \
    register THPSample *out1_##ID; \
    register THPSample *out0_##ID; \
    register u32 off1_##ID; \
    register u32 off0_##ID; \
    register u32 itmp0_2_##ID; \
    register u32 wid_##ID; \
    register THPSample *obase_##ID; \
    register u32 itmp3_##ID; \
    register u32 itmp2_##ID; \
    register u32 itmp1_##ID; \
    register u32 itmp0_##ID; \
    register f32 bias_##ID; \
    register f32 cc2c6a_##ID; \
    register f32 cc2c6s_##ID; \
    register f32 cc2_##ID; \
    register f32 cc4_##ID; \
    register f32 tmp23_##ID; \
    register f32 tmp22_##ID; \
    register f32 tmp21_##ID; \
    register f32 tmp20_##ID; \
    register f32 tmp13_##ID; \
    register f32 tmp12_##ID; \
    register f32 tmp11_##ID; \
    register f32 tmp10_##ID; \
    register f32 tmp9_##ID; \
    register f32 tmp8_##ID; \
    register f32 tmp7_##ID; \
    register f32 tmp6_##ID; \
    register f32 tmp5_##ID; \
    register f32 tmp4_##ID; \
    register f32 tmp3_##ID; \
    register f32 tmp2_##ID; \
    register f32 tmp1_##ID; \
    register f32 tmp0_##ID; \
    register f32 *ws_##ID; \
    register f32 *q_##ID; \
    register THPCoeff *in_##ID; \
    register u32 xPos_##ID;

#define THP_IDCT_Y8(ID, IN_, XPOS_) { \
    xPos_##ID = (XPOS_); \
    in_##ID = (IN_); \
    cc4_##ID = 1.414213562F; \
    cc2_##ID = 1.847759065F; \
    cc2c6s_##ID = 1.082392200F; \
    cc2c6a_##ID = -2.613125930F; \
    bias_##ID = 1024.0F; \
    q_##ID = Gq; \
    ws_##ID = &__THPIDCTWorkspace[0] - 2; \
    { \
        ASM_INSN(li itmp2_##ID, 8); \
        ASM_INSN(mtctr itmp2_##ID); \
        ASM_INSN(l_loophead0_##ID: psq_l tmp10_##ID, 0(in_##ID), 0, 5); \
        ASM_INSN(psq_l tmp11_##ID, 0(q_##ID), 0, 0); \
        ASM_INSN(lwz itmp0_##ID, 12(in_##ID)); \
        ASM_INSN(lwz itmp3_##ID, 8(in_##ID)); \
        ASM_INSN(ps_mul tmp10_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(lwz itmp1_##ID, 4(in_##ID)); \
        ASM_INSN(lhz itmp2_##ID, 2(in_##ID)); \
        ASM_INSN(or itmp0_##ID, itmp0_##ID, itmp3_##ID); \
        ASM_INSN(l_loophead1_##ID: cmpwi itmp0_##ID, 0); \
        ASM_INSN(bne l_regularidct_##ID); \
        ASM_INSN(ps_merge00 tmp0_##ID, tmp10_##ID, tmp10_##ID); \
        ASM_INSN(cmpwi itmp1_##ID, 0); \
        ASM_INSN(psq_st tmp0_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(bne l_halfidct_##ID); \
        ASM_INSN(psq_st tmp0_##ID, 16(ws_##ID), 0, 0); \
        ASM_INSN(cmpwi itmp2_##ID, 0); \
        ASM_INSN(psq_st tmp0_##ID, 24(ws_##ID), 0, 0); \
        ASM_INSN(bne l_quarteridct_##ID); \
        ASM_INSN(addi q_##ID, q_##ID, 8*sizeof(f32)); \
        ASM_INSN(psq_stu tmp0_##ID, 32(ws_##ID), 0, 0); \
        ASM_INSN(addi in_##ID, in_##ID, 8*sizeof(THPCoeff)); \
        ASM_INSN(bdnz l_loophead0_##ID); \
        ASM_INSN(b l_loopend_##ID); \
        ASM_INSN(l_quarteridct_##ID: ps_msub tmp2_##ID, tmp10_##ID, cc2_##ID, tmp10_##ID); \
        ASM_INSN(addi in_##ID, in_##ID, 8*sizeof(THPCoeff)); \
        ASM_INSN(ps_merge00 tmp9_##ID, tmp10_##ID, tmp10_##ID); \
        ASM_INSN(addi q_##ID, q_##ID, 8*sizeof(f32)); \
        ASM_INSN(ps_sub tmp1_##ID, cc2_##ID, cc2c6s_##ID); \
        ASM_INSN(lwz itmp1_##ID, 4(in_##ID)); \
        ASM_INSN(ps_msub tmp3_##ID, tmp10_##ID, cc4_##ID, tmp2_##ID); \
        ASM_INSN(lhz itmp2_##ID, 2(in_##ID)); \
        ASM_INSN(ps_merge11 tmp5_##ID, tmp10_##ID, tmp2_##ID); \
        ASM_INSN(psq_l tmp11_##ID, 0(q_##ID), 0, 0); \
        ASM_INSN(ps_nmsub tmp4_##ID, tmp10_##ID, tmp1_##ID, tmp3_##ID); \
        ASM_INSN(ps_add tmp7_##ID, tmp9_##ID, tmp5_##ID); \
        ASM_INSN(psq_l tmp10_##ID, 0(in_##ID), 0, 5); \
        ASM_INSN(ps_merge11 tmp6_##ID, tmp3_##ID, tmp4_##ID); \
        ASM_INSN(ps_sub tmp5_##ID, tmp9_##ID, tmp5_##ID); \
        ASM_INSN(lwz itmp0_##ID, 12(in_##ID)); \
        ASM_INSN(ps_add tmp8_##ID, tmp9_##ID, tmp6_##ID); \
        ASM_INSN(lwz itmp3_##ID, 8(in_##ID)); \
        ASM_INSN(ps_sub tmp6_##ID, tmp9_##ID, tmp6_##ID); \
        ASM_INSN(psq_stu tmp7_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_merge10 tmp6_##ID, tmp6_##ID, tmp6_##ID); \
        ASM_INSN(psq_stu tmp8_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_merge10 tmp5_##ID, tmp5_##ID, tmp5_##ID); \
        ASM_INSN(or itmp0_##ID, itmp0_##ID, itmp3_##ID); \
        ASM_INSN(psq_stu tmp6_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_mul tmp10_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(psq_stu tmp5_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(bdnz l_loophead1_##ID); \
        ASM_INSN(b l_loopend_##ID); \
        ASM_INSN(l_halfidct_##ID: psq_l tmp1_##ID, 4(in_##ID), 0, 5); \
        ASM_INSN(psq_l tmp9_##ID, 8(q_##ID), 0, 0); \
        ASM_INSN(addi in_##ID, in_##ID, 8*sizeof(THPCoeff)); \
        ASM_INSN(ps_mul tmp1_##ID, tmp1_##ID, tmp9_##ID); \
        ASM_INSN(addi q_##ID, q_##ID, 8*sizeof(f32)); \
        ASM_INSN(ps_sub tmp3_##ID, tmp10_##ID, tmp1_##ID); \
        ASM_INSN(ps_add tmp2_##ID, tmp10_##ID, tmp1_##ID); \
        ASM_INSN(lwz itmp0_##ID, 12(in_##ID)); \
        ASM_INSN(ps_madd tmp4_##ID, tmp1_##ID, cc4_##ID, tmp3_##ID); \
        ASM_INSN(ps_nmsub tmp5_##ID, tmp1_##ID, cc4_##ID, tmp2_##ID); \
        ASM_INSN(ps_mul tmp8_##ID, tmp3_##ID, cc2_##ID); \
        ASM_INSN(ps_merge00 tmp4_##ID, tmp2_##ID, tmp4_##ID); \
        ASM_INSN(lwz itmp3_##ID, 8(in_##ID)); \
        ASM_INSN(ps_nmsub tmp6_##ID, tmp1_##ID, cc2c6a_##ID, tmp8_##ID); \
        ASM_INSN(ps_merge00 tmp5_##ID, tmp5_##ID, tmp3_##ID); \
        ASM_INSN(lwz itmp1_##ID, 4(in_##ID)); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp2_##ID); \
        ASM_INSN(ps_msub tmp7_##ID, tmp10_##ID, cc2c6s_##ID, tmp8_##ID); \
        ASM_INSN(lhz itmp2_##ID, 2(in_##ID)); \
        ASM_INSN(ps_merge11 tmp2_##ID, tmp2_##ID, tmp6_##ID); \
        ASM_INSN(ps_msub tmp8_##ID, tmp3_##ID, cc4_##ID, tmp6_##ID); \
        ASM_INSN(psq_l tmp10_##ID, 0(in_##ID), 0, 5); \
        ASM_INSN(ps_add tmp9_##ID, tmp4_##ID, tmp2_##ID); \
        ASM_INSN(ps_add tmp7_##ID, tmp8_##ID, tmp7_##ID); \
        ASM_INSN(psq_l tmp11_##ID, 0(q_##ID), 0, 0); \
        ASM_INSN(ps_merge11 tmp3_##ID, tmp8_##ID, tmp7_##ID); \
        ASM_INSN(ps_sub tmp4_##ID, tmp4_##ID, tmp2_##ID); \
        ASM_INSN(psq_stu tmp9_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_add tmp0_##ID, tmp5_##ID, tmp3_##ID); \
        ASM_INSN(ps_sub tmp1_##ID, tmp5_##ID, tmp3_##ID); \
        ASM_INSN(or itmp0_##ID, itmp0_##ID, itmp3_##ID); \
        ASM_INSN(psq_stu tmp0_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_merge10 tmp1_##ID, tmp1_##ID, tmp1_##ID); \
        ASM_INSN(ps_merge10 tmp4_##ID, tmp4_##ID, tmp4_##ID); \
        ASM_INSN(psq_stu tmp1_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_mul tmp10_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(psq_stu tmp4_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(bdnz l_loophead1_##ID); \
        ASM_INSN(b l_loopend_##ID); \
        ASM_INSN(l_regularidct_##ID: psq_l tmp9_##ID, 4(in_##ID), 0, 5); \
        ASM_INSN(psq_l tmp5_##ID, 8(q_##ID), 0, 0); \
        ASM_INSN(ps_mul tmp9_##ID, tmp9_##ID, tmp5_##ID); \
        ASM_INSN(psq_l tmp2_##ID, 8(in_##ID), 0, 5); \
        ASM_INSN(psq_l tmp6_##ID, 16(q_##ID), 0, 0); \
        ASM_INSN(ps_merge01 tmp0_##ID, tmp10_##ID, tmp9_##ID); \
        ASM_INSN(psq_l tmp3_##ID, 12(in_##ID), 0, 5); \
        ASM_INSN(ps_merge01 tmp1_##ID, tmp9_##ID, tmp10_##ID); \
        ASM_INSN(psq_l tmp7_##ID, 24(q_##ID), 0, 0); \
        ASM_INSN(addi in_##ID, in_##ID, 8*sizeof(THPCoeff)); \
        ASM_INSN(ps_madd tmp4_##ID, tmp2_##ID, tmp6_##ID, tmp0_##ID); \
        ASM_INSN(ps_nmsub tmp5_##ID, tmp2_##ID, tmp6_##ID, tmp0_##ID); \
        ASM_INSN(ps_madd tmp6_##ID, tmp3_##ID, tmp7_##ID, tmp1_##ID); \
        ASM_INSN(ps_nmsub tmp7_##ID, tmp3_##ID, tmp7_##ID, tmp1_##ID); \
        ASM_INSN(addi q_##ID, q_##ID, 8*sizeof(f32)); \
        ASM_INSN(ps_add tmp0_##ID, tmp4_##ID, tmp6_##ID); \
        ASM_INSN(ps_sub tmp3_##ID, tmp4_##ID, tmp6_##ID); \
        ASM_INSN(ps_msub tmp2_##ID, tmp7_##ID, cc4_##ID, tmp6_##ID); \
        ASM_INSN(lwz itmp0_##ID, 12(in_##ID)); \
        ASM_INSN(ps_sub tmp8_##ID, tmp7_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp1_##ID, tmp5_##ID, tmp2_##ID); \
        ASM_INSN(ps_sub tmp2_##ID, tmp5_##ID, tmp2_##ID); \
        ASM_INSN(ps_mul tmp8_##ID, tmp8_##ID, cc2_##ID); \
        ASM_INSN(lwz itmp3_##ID, 8(in_##ID)); \
        ASM_INSN(ps_merge00 tmp1_##ID, tmp0_##ID, tmp1_##ID); \
        ASM_INSN(ps_nmsub tmp6_##ID, tmp5_##ID, cc2c6a_##ID, tmp8_##ID); \
        ASM_INSN(ps_msub tmp4_##ID, tmp7_##ID, cc2c6s_##ID, tmp8_##ID); \
        ASM_INSN(lwz itmp1_##ID, 4(in_##ID)); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp0_##ID); \
        ASM_INSN(ps_merge00 tmp2_##ID, tmp2_##ID, tmp3_##ID); \
        ASM_INSN(lhz itmp2_##ID, 2(in_##ID)); \
        ASM_INSN(ps_madd tmp5_##ID, tmp3_##ID, cc4_##ID, tmp6_##ID); \
        ASM_INSN(ps_merge11 tmp7_##ID, tmp0_##ID, tmp6_##ID); \
        ASM_INSN(psq_l tmp10_##ID, 0(in_##ID), 0, 5); \
        ASM_INSN(ps_sub tmp4_##ID, tmp4_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp3_##ID, tmp1_##ID, tmp7_##ID); \
        ASM_INSN(psq_l tmp11_##ID, 0(q_##ID), 0, 0); \
        ASM_INSN(ps_merge11 tmp4_##ID, tmp5_##ID, tmp4_##ID); \
        ASM_INSN(ps_sub tmp0_##ID, tmp1_##ID, tmp7_##ID); \
        ASM_INSN(ps_mul tmp10_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(ps_add tmp5_##ID, tmp2_##ID, tmp4_##ID); \
        ASM_INSN(ps_sub tmp6_##ID, tmp2_##ID, tmp4_##ID); \
        ASM_INSN(ps_merge10 tmp5_##ID, tmp5_##ID, tmp5_##ID); \
        ASM_INSN(psq_stu tmp3_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(ps_merge10 tmp0_##ID, tmp0_##ID, tmp0_##ID); \
        ASM_INSN(psq_stu tmp6_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(psq_stu tmp5_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(or itmp0_##ID, itmp0_##ID, itmp3_##ID); \
        ASM_INSN(psq_stu tmp0_##ID, 8(ws_##ID), 0, 0); \
        ASM_INSN(bdnz l_loophead1_##ID); \
        l_loopend_##ID:; \
    } \
    ws_##ID = &__THPIDCTWorkspace[0]; \
    { \
        obase_##ID = Gbase; \
        wid_##ID = Gwid; \
        ASM_INSN(psq_l tmp10_##ID, 8*0*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(slwi off0_##ID, wid_##ID, 3); \
        ASM_INSN(psq_l tmp11_##ID, 8*4*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(slwi xPos_##ID, xPos_##ID, 2); \
        ASM_INSN(psq_l tmp12_##ID, 8*2*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(slwi off1_##ID, wid_##ID, 2); \
        ASM_INSN(ps_add tmp6_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(add off0_##ID, off0_##ID, xPos_##ID); \
        ASM_INSN(psq_l tmp13_##ID, 8*6*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp8_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(add off1_##ID, off0_##ID, off1_##ID); \
        ASM_INSN(ps_add tmp6_##ID, tmp6_##ID, bias_##ID); \
        ASM_INSN(li itmp0_2_##ID, 3); \
        ASM_INSN(ps_add tmp7_##ID, tmp12_##ID, tmp13_##ID); \
        ASM_INSN(add out0_##ID, obase_##ID, off0_##ID); \
        ASM_INSN(ps_sub tmp9_##ID, tmp12_##ID, tmp13_##ID); \
        ASM_INSN(ps_add tmp0_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(add out1_##ID, obase_##ID, off1_##ID); \
        ASM_INSN(ps_add tmp8_##ID, tmp8_##ID, bias_##ID); \
        ASM_INSN(mtctr itmp0_2_##ID); \
        ASM_INSN(l_loophead10_##ID: psq_l tmp4_##ID, 8*1*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_msub tmp9_##ID, tmp9_##ID, cc4_##ID, tmp7_##ID); \
        ASM_INSN(psq_l tmp5_##ID, 8*3*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp3_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(ps_add tmp1_##ID, tmp8_##ID, tmp9_##ID); \
        ASM_INSN(psq_l tmp6_##ID, 8*5*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp2_##ID, tmp8_##ID, tmp9_##ID); \
        ASM_INSN(psq_l tmp7_##ID, 8*7*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_add tmp8_##ID, tmp6_##ID, tmp5_##ID); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp5_##ID); \
        ASM_INSN(addi ws_##ID, ws_##ID, 2*sizeof(f32)); \
        ASM_INSN(ps_add tmp9_##ID, tmp4_##ID, tmp7_##ID); \
        ASM_INSN(ps_sub tmp4_##ID, tmp4_##ID, tmp7_##ID); \
        ASM_INSN(psq_l tmp10_##ID, 8*0*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_add tmp7_##ID, tmp9_##ID, tmp8_##ID); \
        ASM_INSN(ps_sub tmp5_##ID, tmp9_##ID, tmp8_##ID); \
        ASM_INSN(ps_add tmp8_##ID, tmp6_##ID, tmp4_##ID); \
        ASM_INSN(psq_l tmp11_##ID, 8*4*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_add tmp9_##ID, tmp0_##ID, tmp7_##ID); \
        ASM_INSN(ps_mul tmp8_##ID, tmp8_##ID, cc2_##ID); \
        ASM_INSN(psq_l tmp12_##ID, 8*2*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp23_##ID, tmp0_##ID, tmp7_##ID); \
        ASM_INSN(ps_madd tmp6_##ID, tmp6_##ID, cc2c6a_##ID, tmp8_##ID); \
        ASM_INSN(psq_l tmp13_##ID, 8*6*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(addi off0_##ID, off0_##ID, 2*sizeof(THPSample)); \
        ASM_INSN(psq_st tmp9_##ID, 0(out0_##ID), 0, 6); \
        ASM_INSN(ps_msub tmp4_##ID, tmp4_##ID, cc2c6s_##ID, tmp8_##ID); \
        ASM_INSN(ps_add tmp9_##ID, tmp1_##ID, tmp6_##ID); \
        ASM_INSN(ps_msub tmp5_##ID, tmp5_##ID, cc4_##ID, tmp6_##ID); \
        ASM_INSN(ps_sub tmp22_##ID, tmp1_##ID, tmp6_##ID); \
        ASM_INSN(psq_st tmp9_##ID, 8(out0_##ID), 0, 6); \
        ASM_INSN(ps_add tmp8_##ID, tmp2_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp4_##ID, tmp4_##ID, tmp5_##ID); \
        ASM_INSN(psq_st tmp8_##ID, 16(out0_##ID), 0, 6); \
        ASM_INSN(addi off1_##ID, off1_##ID, 2*sizeof(THPSample)); \
        ASM_INSN(ps_sub tmp9_##ID, tmp3_##ID, tmp4_##ID); \
        ASM_INSN(ps_add tmp20_##ID, tmp3_##ID, tmp4_##ID); \
        ASM_INSN(psq_st tmp9_##ID, 24(out0_##ID), 0, 6); \
        ASM_INSN(ps_sub tmp21_##ID, tmp2_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp6_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(psq_st tmp20_##ID, 0(out1_##ID), 0, 6); \
        ASM_INSN(ps_sub tmp8_##ID, tmp10_##ID, tmp11_##ID); \
        ASM_INSN(ps_add tmp6_##ID, tmp6_##ID, bias_##ID); \
        ASM_INSN(psq_st tmp21_##ID, 8(out1_##ID), 0, 6); \
        ASM_INSN(ps_add tmp7_##ID, tmp12_##ID, tmp13_##ID); \
        ASM_INSN(ps_sub tmp9_##ID, tmp12_##ID, tmp13_##ID); \
        ASM_INSN(psq_st tmp22_##ID, 16(out1_##ID), 0, 6); \
        ASM_INSN(add out0_##ID, obase_##ID, off0_##ID); \
        ASM_INSN(ps_add tmp0_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(psq_st tmp23_##ID, 24(out1_##ID), 0, 6); \
        ASM_INSN(ps_add tmp8_##ID, tmp8_##ID, bias_##ID); \
        ASM_INSN(add out1_##ID, obase_##ID, off1_##ID); \
        ASM_INSN(bdnz l_loophead10_##ID); \
        ASM_INSN(psq_l tmp4_##ID, 8*1*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_msub tmp9_##ID, tmp9_##ID, cc4_##ID, tmp7_##ID); \
        ASM_INSN(psq_l tmp5_##ID, 8*3*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp3_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(ps_add tmp1_##ID, tmp8_##ID, tmp9_##ID); \
        ASM_INSN(psq_l tmp6_##ID, 8*5*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_sub tmp2_##ID, tmp8_##ID, tmp9_##ID); \
        ASM_INSN(psq_l tmp7_##ID, 8*7*sizeof(f32)(ws_##ID), 0, 0); \
        ASM_INSN(ps_add tmp8_##ID, tmp6_##ID, tmp5_##ID); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp9_##ID, tmp4_##ID, tmp7_##ID); \
        ASM_INSN(ps_sub tmp4_##ID, tmp4_##ID, tmp7_##ID); \
        ASM_INSN(ps_add tmp7_##ID, tmp9_##ID, tmp8_##ID); \
        ASM_INSN(ps_sub tmp5_##ID, tmp9_##ID, tmp8_##ID); \
        ASM_INSN(ps_add tmp8_##ID, tmp6_##ID, tmp4_##ID); \
        ASM_INSN(ps_add tmp9_##ID, tmp0_##ID, tmp7_##ID); \
        ASM_INSN(ps_mul tmp8_##ID, tmp8_##ID, cc2_##ID); \
        ASM_INSN(ps_sub tmp23_##ID, tmp0_##ID, tmp7_##ID); \
        ASM_INSN(ps_madd tmp6_##ID, tmp6_##ID, cc2c6a_##ID, tmp8_##ID); \
        ASM_INSN(psq_st tmp9_##ID, 0(out0_##ID), 0, 6); \
        ASM_INSN(ps_sub tmp6_##ID, tmp6_##ID, tmp7_##ID); \
        ASM_INSN(ps_msub tmp4_##ID, tmp4_##ID, cc2c6s_##ID, tmp8_##ID); \
        ASM_INSN(psq_st tmp23_##ID, 24(out1_##ID), 0, 6); \
        ASM_INSN(ps_add tmp9_##ID, tmp1_##ID, tmp6_##ID); \
        ASM_INSN(ps_msub tmp5_##ID, tmp5_##ID, cc4_##ID, tmp6_##ID); \
        ASM_INSN(ps_sub tmp22_##ID, tmp1_##ID, tmp6_##ID); \
        ASM_INSN(psq_st tmp9_##ID, 8(out0_##ID), 0, 6); \
        ASM_INSN(ps_add tmp8_##ID, tmp2_##ID, tmp5_##ID); \
        ASM_INSN(ps_add tmp4_##ID, tmp4_##ID, tmp5_##ID); \
        ASM_INSN(psq_st tmp8_##ID, 16(out0_##ID), 0, 6); \
        ASM_INSN(ps_sub tmp9_##ID, tmp3_##ID, tmp4_##ID); \
        ASM_INSN(psq_st tmp22_##ID, 16(out1_##ID), 0, 6); \
        ASM_INSN(ps_add tmp20_##ID, tmp3_##ID, tmp4_##ID); \
        ASM_INSN(psq_st tmp9_##ID, 24(out0_##ID), 0, 6); \
        ASM_INSN(ps_sub tmp21_##ID, tmp2_##ID, tmp5_##ID); \
        ASM_INSN(psq_st tmp20_##ID, 0(out1_##ID), 0, 6); \
        ASM_INSN(psq_st tmp21_##ID, 8(out1_##ID), 0, 6); \
    } \
}

#endif

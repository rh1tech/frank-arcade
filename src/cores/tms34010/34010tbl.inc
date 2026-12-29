// license:BSD-3-Clause
// copyright-holders:Alex Pasadyn,Zsolt Vasvari
/* the TMS34010's opcodes, by their upper 12 bits (from MAME) */
static void unimpl(uint32_t op);
static void rev_a(uint32_t op);
static void rev_b(uint32_t op);
static void emu(uint32_t op);
static void exgpc_a(uint32_t op);
static void exgpc_b(uint32_t op);
static void getpc_a(uint32_t op);
static void getpc_b(uint32_t op);
static void jump_a(uint32_t op);
static void jump_b(uint32_t op);
static void getst_a(uint32_t op);
static void getst_b(uint32_t op);
static void putst_a(uint32_t op);
static void putst_b(uint32_t op);
static void popst(uint32_t op);
static void pushst(uint32_t op);
static void illop(uint32_t op);
static void nop(uint32_t op);
static void clrc(uint32_t op);
static void movb_aa(uint32_t op);
static void dint(uint32_t op);
static void abs_a(uint32_t op);
static void abs_b(uint32_t op);
static void neg_a(uint32_t op);
static void neg_b(uint32_t op);
static void negb_a(uint32_t op);
static void negb_b(uint32_t op);
static void not_a(uint32_t op);
static void not_b(uint32_t op);
static void sext0_a(uint32_t op);
static void sext0_b(uint32_t op);
static void zext0_a(uint32_t op);
static void zext0_b(uint32_t op);
static void setf0(uint32_t op);
static void move0_ra_a(uint32_t op);
static void move0_ra_b(uint32_t op);
static void move0_ar_a(uint32_t op);
static void move0_ar_b(uint32_t op);
static void move0_aa(uint32_t op);
static void movb_ra_a(uint32_t op);
static void movb_ra_b(uint32_t op);
static void sext1_a(uint32_t op);
static void sext1_b(uint32_t op);
static void zext1_a(uint32_t op);
static void zext1_b(uint32_t op);
static void setf1(uint32_t op);
static void move1_ra_a(uint32_t op);
static void move1_ra_b(uint32_t op);
static void move1_ar_a(uint32_t op);
static void move1_ar_b(uint32_t op);
static void move1_aa(uint32_t op);
static void movb_ar_a(uint32_t op);
static void movb_ar_b(uint32_t op);
static void trap(uint32_t op);
static void call_a(uint32_t op);
static void call_b(uint32_t op);
static void reti(uint32_t op);
static void rets(uint32_t op);
static void mmtm_a(uint32_t op);
static void mmtm_b(uint32_t op);
static void mmfm_a(uint32_t op);
static void mmfm_b(uint32_t op);
static void movi_w_a(uint32_t op);
static void movi_w_b(uint32_t op);
static void movi_l_a(uint32_t op);
static void movi_l_b(uint32_t op);
static void addi_w_a(uint32_t op);
static void addi_w_b(uint32_t op);
static void addi_l_a(uint32_t op);
static void addi_l_b(uint32_t op);
static void cmpi_w_a(uint32_t op);
static void cmpi_w_b(uint32_t op);
static void cmpi_l_a(uint32_t op);
static void cmpi_l_b(uint32_t op);
static void andi_a(uint32_t op);
static void andi_b(uint32_t op);
static void ori_a(uint32_t op);
static void ori_b(uint32_t op);
static void xori_a(uint32_t op);
static void xori_b(uint32_t op);
static void subi_w_a(uint32_t op);
static void subi_w_b(uint32_t op);
static void subi_l_a(uint32_t op);
static void subi_l_b(uint32_t op);
static void callr(uint32_t op);
static void calla(uint32_t op);
static void eint(uint32_t op);
static void dsj_a(uint32_t op);
static void dsj_b(uint32_t op);
static void dsjeq_a(uint32_t op);
static void dsjeq_b(uint32_t op);
static void dsjne_a(uint32_t op);
static void dsjne_b(uint32_t op);
static void setc(uint32_t op);
static void pixblt_l_l(uint32_t op);
static void pixblt_l_xy(uint32_t op);
static void pixblt_xy_l(uint32_t op);
static void pixblt_xy_xy(uint32_t op);
static void pixblt_b_l(uint32_t op);
static void pixblt_b_xy(uint32_t op);
static void fill_l(uint32_t op);
static void fill_xy(uint32_t op);
static void addk_a(uint32_t op);
static void addk_b(uint32_t op);
static void subk_a(uint32_t op);
static void subk_b(uint32_t op);
static void movk_a(uint32_t op);
static void movk_b(uint32_t op);
static void btst_k_a(uint32_t op);
static void btst_k_b(uint32_t op);
static void sla_k_a(uint32_t op);
static void sla_k_b(uint32_t op);
static void sll_k_a(uint32_t op);
static void sll_k_b(uint32_t op);
static void sra_k_a(uint32_t op);
static void sra_k_b(uint32_t op);
static void srl_k_a(uint32_t op);
static void srl_k_b(uint32_t op);
static void rl_k_a(uint32_t op);
static void rl_k_b(uint32_t op);
static void dsjs_a(uint32_t op);
static void dsjs_b(uint32_t op);
static void add_a(uint32_t op);
static void add_b(uint32_t op);
static void addc_a(uint32_t op);
static void addc_b(uint32_t op);
static void sub_a(uint32_t op);
static void sub_b(uint32_t op);
static void subb_a(uint32_t op);
static void subb_b(uint32_t op);
static void cmp_a(uint32_t op);
static void cmp_b(uint32_t op);
static void btst_r_a(uint32_t op);
static void btst_r_b(uint32_t op);
static void move_rr_a(uint32_t op);
static void move_rr_b(uint32_t op);
static void move_rr_ax(uint32_t op);
static void move_rr_bx(uint32_t op);
static void and_a(uint32_t op);
static void and_b(uint32_t op);
static void andn_a(uint32_t op);
static void andn_b(uint32_t op);
static void or_a(uint32_t op);
static void or_b(uint32_t op);
static void xor_a(uint32_t op);
static void xor_b(uint32_t op);
static void divs_a(uint32_t op);
static void divs_b(uint32_t op);
static void divu_a(uint32_t op);
static void divu_b(uint32_t op);
static void mpys_a(uint32_t op);
static void mpys_b(uint32_t op);
static void mpyu_a(uint32_t op);
static void mpyu_b(uint32_t op);
static void sla_r_a(uint32_t op);
static void sla_r_b(uint32_t op);
static void sll_r_a(uint32_t op);
static void sll_r_b(uint32_t op);
static void sra_r_a(uint32_t op);
static void sra_r_b(uint32_t op);
static void srl_r_a(uint32_t op);
static void srl_r_b(uint32_t op);
static void rl_r_a(uint32_t op);
static void rl_r_b(uint32_t op);
static void lmo_a(uint32_t op);
static void lmo_b(uint32_t op);
static void mods_a(uint32_t op);
static void mods_b(uint32_t op);
static void modu_a(uint32_t op);
static void modu_b(uint32_t op);
static void move0_rn_a(uint32_t op);
static void move0_rn_b(uint32_t op);
static void move1_rn_a(uint32_t op);
static void move1_rn_b(uint32_t op);
static void move0_nr_a(uint32_t op);
static void move0_nr_b(uint32_t op);
static void move1_nr_a(uint32_t op);
static void move1_nr_b(uint32_t op);
static void move0_nn_a(uint32_t op);
static void move0_nn_b(uint32_t op);
static void move1_nn_a(uint32_t op);
static void move1_nn_b(uint32_t op);
static void movb_rn_a(uint32_t op);
static void movb_rn_b(uint32_t op);
static void movb_nr_a(uint32_t op);
static void movb_nr_b(uint32_t op);
static void move0_r_ni_a(uint32_t op);
static void move0_r_ni_b(uint32_t op);
static void move1_r_ni_a(uint32_t op);
static void move1_r_ni_b(uint32_t op);
static void move0_ni_r_a(uint32_t op);
static void move0_ni_r_b(uint32_t op);
static void move1_ni_r_a(uint32_t op);
static void move1_ni_r_b(uint32_t op);
static void move0_ni_ni_a(uint32_t op);
static void move0_ni_ni_b(uint32_t op);
static void move1_ni_ni_a(uint32_t op);
static void move1_ni_ni_b(uint32_t op);
static void movb_nn_a(uint32_t op);
static void movb_nn_b(uint32_t op);
static void move0_r_dn_a(uint32_t op);
static void move0_r_dn_b(uint32_t op);
static void move1_r_dn_a(uint32_t op);
static void move1_r_dn_b(uint32_t op);
static void move0_dn_r_a(uint32_t op);
static void move0_dn_r_b(uint32_t op);
static void move1_dn_r_a(uint32_t op);
static void move1_dn_r_b(uint32_t op);
static void move0_dn_dn_a(uint32_t op);
static void move0_dn_dn_b(uint32_t op);
static void move1_dn_dn_a(uint32_t op);
static void move1_dn_dn_b(uint32_t op);
static void movb_r_no_a(uint32_t op);
static void movb_r_no_b(uint32_t op);
static void movb_no_r_a(uint32_t op);
static void movb_no_r_b(uint32_t op);
static void move0_r_no_a(uint32_t op);
static void move0_r_no_b(uint32_t op);
static void move1_r_no_a(uint32_t op);
static void move1_r_no_b(uint32_t op);
static void move0_no_r_a(uint32_t op);
static void move0_no_r_b(uint32_t op);
static void move1_no_r_a(uint32_t op);
static void move1_no_r_b(uint32_t op);
static void move0_no_no_a(uint32_t op);
static void move0_no_no_b(uint32_t op);
static void move1_no_no_a(uint32_t op);
static void move1_no_no_b(uint32_t op);
static void movb_no_no_a(uint32_t op);
static void movb_no_no_b(uint32_t op);
static void j_UC_0(uint32_t op);
static void j_UC_x(uint32_t op);
static void j_UC_8(uint32_t op);
static void j_P_0(uint32_t op);
static void j_P_x(uint32_t op);
static void j_P_8(uint32_t op);
static void j_LS_0(uint32_t op);
static void j_LS_x(uint32_t op);
static void j_LS_8(uint32_t op);
static void j_HI_0(uint32_t op);
static void j_HI_x(uint32_t op);
static void j_HI_8(uint32_t op);
static void j_LT_0(uint32_t op);
static void j_LT_x(uint32_t op);
static void j_LT_8(uint32_t op);
static void j_GE_0(uint32_t op);
static void j_GE_x(uint32_t op);
static void j_GE_8(uint32_t op);
static void j_LE_0(uint32_t op);
static void j_LE_x(uint32_t op);
static void j_LE_8(uint32_t op);
static void j_GT_0(uint32_t op);
static void j_GT_x(uint32_t op);
static void j_GT_8(uint32_t op);
static void j_C_0(uint32_t op);
static void j_C_x(uint32_t op);
static void j_C_8(uint32_t op);
static void j_NC_0(uint32_t op);
static void j_NC_x(uint32_t op);
static void j_NC_8(uint32_t op);
static void j_EQ_0(uint32_t op);
static void j_EQ_x(uint32_t op);
static void j_EQ_8(uint32_t op);
static void j_NE_0(uint32_t op);
static void j_NE_x(uint32_t op);
static void j_NE_8(uint32_t op);
static void j_V_0(uint32_t op);
static void j_V_x(uint32_t op);
static void j_V_8(uint32_t op);
static void j_NV_0(uint32_t op);
static void j_NV_x(uint32_t op);
static void j_NV_8(uint32_t op);
static void j_N_0(uint32_t op);
static void j_N_x(uint32_t op);
static void j_N_8(uint32_t op);
static void j_NN_0(uint32_t op);
static void j_NN_x(uint32_t op);
static void j_NN_8(uint32_t op);
static void move0_no_ni_a(uint32_t op);
static void move0_no_ni_b(uint32_t op);
static void move1_no_ni_a(uint32_t op);
static void move1_no_ni_b(uint32_t op);
static void move0_a_ni_a(uint32_t op);
static void move0_a_ni_b(uint32_t op);
static void exgf0_a(uint32_t op);
static void exgf0_b(uint32_t op);
static void move1_a_ni_a(uint32_t op);
static void move1_a_ni_b(uint32_t op);
static void exgf1_a(uint32_t op);
static void exgf1_b(uint32_t op);
static void line(uint32_t op);
static void add_xy_a(uint32_t op);
static void add_xy_b(uint32_t op);
static void sub_xy_a(uint32_t op);
static void sub_xy_b(uint32_t op);
static void cmp_xy_a(uint32_t op);
static void cmp_xy_b(uint32_t op);
static void cpw_a(uint32_t op);
static void cpw_b(uint32_t op);
static void cvxyl_a(uint32_t op);
static void cvxyl_b(uint32_t op);
static void movx_a(uint32_t op);
static void movx_b(uint32_t op);
static void movy_a(uint32_t op);
static void movy_b(uint32_t op);
static void pixt_rixy_a(uint32_t op);
static void pixt_rixy_b(uint32_t op);
static void pixt_ixyr_a(uint32_t op);
static void pixt_ixyr_b(uint32_t op);
static void pixt_ixyixy_a(uint32_t op);
static void pixt_ixyixy_b(uint32_t op);
static void drav_a(uint32_t op);
static void drav_b(uint32_t op);
static void pixt_ri_a(uint32_t op);
static void pixt_ri_b(uint32_t op);
static void pixt_ir_a(uint32_t op);
static void pixt_ir_b(uint32_t op);
static void pixt_ii_a(uint32_t op);
static void pixt_ii_b(uint32_t op);
/* An opcode's handler: s_group[op >> 12][s_opcode[op >> 4]] (a byte is enough within
 * a group; written by a script from MAME's table) */
typedef void (*tms_op_fn)(uint32_t op);
static ARC_HOT_CONST tms_op_fn s_group0[102] =
{
	unimpl, rev_a, rev_b, emu, exgpc_a, exgpc_b, getpc_a, getpc_b,
	jump_a, jump_b, getst_a, getst_b, putst_a, putst_b, popst, pushst,
	illop, nop, clrc, movb_aa, dint, abs_a, abs_b, neg_a,
	neg_b, negb_a, negb_b, not_a, not_b, sext0_a, sext0_b, zext0_a,
	zext0_b, setf0, move0_ra_a, move0_ra_b, move0_ar_a, move0_ar_b, move0_aa, movb_ra_a,
	movb_ra_b, sext1_a, sext1_b, zext1_a, zext1_b, setf1, move1_ra_a, move1_ra_b,
	move1_ar_a, move1_ar_b, move1_aa, movb_ar_a, movb_ar_b, trap, call_a, call_b,
	reti, rets, mmtm_a, mmtm_b, mmfm_a, mmfm_b, movi_w_a, movi_w_b,
	movi_l_a, movi_l_b, addi_w_a, addi_w_b, addi_l_a, addi_l_b, cmpi_w_a, cmpi_w_b,
	cmpi_l_a, cmpi_l_b, andi_a, andi_b, ori_a, ori_b, xori_a, xori_b,
	subi_w_a, subi_w_b, subi_l_a, subi_l_b, callr, calla, eint, dsj_a,
	dsj_b, dsjeq_a, dsjeq_b, dsjne_a, dsjne_b, setc, pixblt_l_l, pixblt_l_xy,
	pixblt_xy_l, pixblt_xy_xy, pixblt_b_l, pixblt_b_xy, fill_l, fill_xy
};
static ARC_HOT_CONST tms_op_fn s_group1[8] =
{
	addk_a, addk_b, subk_a, subk_b, movk_a, movk_b, btst_k_a, btst_k_b
};
static ARC_HOT_CONST tms_op_fn s_group2[8] =
{
	sla_k_a, sla_k_b, sll_k_a, sll_k_b, sra_k_a, sra_k_b, srl_k_a, srl_k_b
};
static ARC_HOT_CONST tms_op_fn s_group3[5] =
{
	rl_k_a, rl_k_b, illop, dsjs_a, dsjs_b
};
static ARC_HOT_CONST tms_op_fn s_group4[16] =
{
	add_a, add_b, addc_a, addc_b, sub_a, sub_b, subb_a, subb_b,
	cmp_a, cmp_b, btst_r_a, btst_r_b, move_rr_a, move_rr_b, move_rr_ax, move_rr_bx
};
static ARC_HOT_CONST tms_op_fn s_group5[16] =
{
	and_a, and_b, andn_a, andn_b, or_a, or_b, xor_a, xor_b,
	divs_a, divs_b, divu_a, divu_b, mpys_a, mpys_b, mpyu_a, mpyu_b
};
static ARC_HOT_CONST tms_op_fn s_group6[16] =
{
	sla_r_a, sla_r_b, sll_r_a, sll_r_b, sra_r_a, sra_r_b, srl_r_a, srl_r_b,
	rl_r_a, rl_r_b, lmo_a, lmo_b, mods_a, mods_b, modu_a, modu_b
};
static ARC_HOT_CONST tms_op_fn s_group7[1] =
{
	illop
};
static ARC_HOT_CONST tms_op_fn s_group8[16] =
{
	move0_rn_a, move0_rn_b, move1_rn_a, move1_rn_b, move0_nr_a, move0_nr_b, move1_nr_a, move1_nr_b,
	move0_nn_a, move0_nn_b, move1_nn_a, move1_nn_b, movb_rn_a, movb_rn_b, movb_nr_a, movb_nr_b
};
static ARC_HOT_CONST tms_op_fn s_group9[15] =
{
	move0_r_ni_a, move0_r_ni_b, move1_r_ni_a, move1_r_ni_b, move0_ni_r_a, move0_ni_r_b, move1_ni_r_a, move1_ni_r_b,
	move0_ni_ni_a, move0_ni_ni_b, move1_ni_ni_a, move1_ni_ni_b, movb_nn_a, movb_nn_b, illop
};
static ARC_HOT_CONST tms_op_fn s_groupA[16] =
{
	move0_r_dn_a, move0_r_dn_b, move1_r_dn_a, move1_r_dn_b, move0_dn_r_a, move0_dn_r_b, move1_dn_r_a, move1_dn_r_b,
	move0_dn_dn_a, move0_dn_dn_b, move1_dn_dn_a, move1_dn_dn_b, movb_r_no_a, movb_r_no_b, movb_no_r_a, movb_no_r_b
};
static ARC_HOT_CONST tms_op_fn s_groupB[15] =
{
	move0_r_no_a, move0_r_no_b, move1_r_no_a, move1_r_no_b, move0_no_r_a, move0_no_r_b, move1_no_r_a, move1_no_r_b,
	move0_no_no_a, move0_no_no_b, move1_no_no_a, move1_no_no_b, movb_no_no_a, movb_no_no_b, illop
};
static ARC_HOT_CONST tms_op_fn s_groupC[48] =
{
	j_UC_0, j_UC_x, j_UC_8, j_P_0, j_P_x, j_P_8, j_LS_0, j_LS_x,
	j_LS_8, j_HI_0, j_HI_x, j_HI_8, j_LT_0, j_LT_x, j_LT_8, j_GE_0,
	j_GE_x, j_GE_8, j_LE_0, j_LE_x, j_LE_8, j_GT_0, j_GT_x, j_GT_8,
	j_C_0, j_C_x, j_C_8, j_NC_0, j_NC_x, j_NC_8, j_EQ_0, j_EQ_x,
	j_EQ_8, j_NE_0, j_NE_x, j_NE_8, j_V_0, j_V_x, j_V_8, j_NV_0,
	j_NV_x, j_NV_8, j_N_0, j_N_x, j_N_8, j_NN_0, j_NN_x, j_NN_8
};
static ARC_HOT_CONST tms_op_fn s_groupD[15] =
{
	move0_no_ni_a, move0_no_ni_b, move1_no_ni_a, move1_no_ni_b, move0_a_ni_a, move0_a_ni_b, unimpl, exgf0_a,
	exgf0_b, move1_a_ni_a, move1_a_ni_b, exgf1_a, exgf1_b, illop, line
};
static ARC_HOT_CONST tms_op_fn s_groupE[15] =
{
	add_xy_a, add_xy_b, sub_xy_a, sub_xy_b, cmp_xy_a, cmp_xy_b, cpw_a, cpw_b,
	cvxyl_a, cvxyl_b, unimpl, movx_a, movx_b, movy_a, movy_b
};
static ARC_HOT_CONST tms_op_fn s_groupF[15] =
{
	pixt_rixy_a, pixt_rixy_b, pixt_ixyr_a, pixt_ixyr_b, pixt_ixyixy_a, pixt_ixyixy_b, drav_a, drav_b,
	pixt_ri_a, pixt_ri_b, pixt_ir_a, pixt_ir_b, pixt_ii_a, pixt_ii_b, illop
};
static const tms_op_fn *s_group[16] =
{
	s_group0, s_group1, s_group2, s_group3, s_group4, s_group5, s_group6, s_group7, s_group8, s_group9, s_groupA, s_groupB, s_groupC, s_groupD, s_groupE, s_groupF
};
static ARC_HOT_CONST uint8_t s_opcode[4096] =
{
	0,0,1,2,0,0,0,0,0,0,0,0,0,0,0,0,3,0,4,5,6,7,8,9,10,11,12,13,14,0,15,0,
	16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,17,0,18,0,19,0,20,0,21,22,23,24,25,26,27,28,
	16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,29,30,31,32,33,33,33,33,34,35,36,37,38,0,39,40,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,41,42,43,44,45,45,45,45,46,47,48,49,50,0,51,52,
	16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,53,53,54,55,56,0,57,57,58,59,60,61,62,63,64,65,
	16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,
	16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,82,83,0,84,0,85,86,0,87,88,89,90,91,92,93,0,
	16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,94,0,95,0,96,0,97,0,98,0,99,0,100,0,101,0,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
	2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
	3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,
	3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,
	3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,
	3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,
	10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,
	12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,
	14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,
	10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,
	12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,
	14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,
	10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,
	12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,
	14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,
	10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,
	12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,
	14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,
	10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,
	12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,
	14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,
	10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,
	12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,
	14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,14,15,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,
	10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,
	12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,
	14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,
	0,1,1,1,1,1,1,1,2,1,1,1,1,1,1,1,3,4,4,4,4,4,4,4,5,4,4,4,4,4,4,4,
	6,7,7,7,7,7,7,7,8,7,7,7,7,7,7,7,9,10,10,10,10,10,10,10,11,10,10,10,10,10,10,10,
	12,13,13,13,13,13,13,13,14,13,13,13,13,13,13,13,15,16,16,16,16,16,16,16,17,16,16,16,16,16,16,16,
	18,19,19,19,19,19,19,19,20,19,19,19,19,19,19,19,21,22,22,22,22,22,22,22,23,22,22,22,22,22,22,22,
	24,25,25,25,25,25,25,25,26,25,25,25,25,25,25,25,27,28,28,28,28,28,28,28,29,28,28,28,28,28,28,28,
	30,31,31,31,31,31,31,31,32,31,31,31,31,31,31,31,33,34,34,34,34,34,34,34,35,34,34,34,34,34,34,34,
	36,37,37,37,37,37,37,37,38,37,37,37,37,37,37,37,39,40,40,40,40,40,40,40,41,40,40,40,40,40,40,40,
	42,43,43,43,43,43,43,43,44,43,43,43,43,43,43,43,45,46,46,46,46,46,46,46,47,46,46,46,46,46,46,46,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,6,6,6,6,6,6,6,6,6,6,6,6,6,6,7,8,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
	9,10,6,6,6,6,6,6,6,6,6,6,6,6,6,6,11,12,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
	13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
	13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
	13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
	13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,6,14,6,6,6,6,6,6,6,14,6,6,6,6,6,6,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,
	10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,
	11,12,11,12,11,12,11,12,11,12,11,12,11,12,11,12,11,12,11,12,11,12,11,12,11,12,11,12,11,12,11,12,
	13,14,13,14,13,14,13,14,13,14,13,14,13,14,13,14,13,14,13,14,13,14,13,14,13,14,13,14,13,14,13,14,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
	2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,2,3,
	4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,4,5,
	6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,6,7,
	8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,8,9,
	10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,10,11,
	12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,12,13,
	14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14,14
};

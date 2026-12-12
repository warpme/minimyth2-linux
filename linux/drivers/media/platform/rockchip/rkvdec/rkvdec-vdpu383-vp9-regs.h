/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Rockchip Video Decoder VDPU383 VP9 registers description
 *
 * VP9 uses three of the four VDPU383 register blocks as they are (common,
 * h26x_params and common_addr from rkvdec-vdpu383-regs.h). The codec address
 * block has the same layout as for HEVC and H.264 but a different meaning:
 *
 *  - reg170-172 are the only reference frames (last, golden, altref), not 16
 *    DPB entries;
 *  - reg181-185 are the segment id maps, the key frame probabilities and the
 *    probability contexts the frame reads and writes;
 *  - reg217 is the only colmv reference (the previous frame).
 */

#ifndef _RKVDEC_VDPU383_VP9_REGS_H_
#define _RKVDEC_VDPU383_VP9_REGS_H_

#include <linux/build_bug.h>
#include <linux/types.h>

#include "rkvdec-vdpu383-regs.h"

struct vdpu383_regs_vp9_addr {
	u32 reg168_decout_base;
	u32 reg169_error_ref_base;
	u32 reg170_last_ref_base;
	u32 reg171_golden_ref_base;
	u32 reg172_altref_ref_base;
	u32 reg173_180_unused_ref[8];
	u32 reg181_segid_last_base;
	u32 reg182_segid_cur_base;
	u32 reg183_kf_prob_base;
	u32 reg184_lastprob_base;
	u32 reg185_updateprob_base;
	u32 reg186_191_reserved[6];
	u32 reg192_payload_cur_base;
	u32 reg193_fbc_payload_offset;
	u32 reg194_payload_error_ref_base;
	u32 reg195_payload_ref0_base;
	u32 reg196_payload_ref1_base;
	u32 reg197_payload_ref2_base;
	u32 reg198_210_unused_payload[13];
	u32 reg211_215_reserved[5];
	u32 reg216_colmv_cur_base;
	u32 reg217_colmv_ref_base;
	u32 reg218_232_unused_colmv[15];
};

struct vdpu383_regs_vp9 {
	struct vdpu383_regs_common		common;		/* 8-30 */
	struct vdpu383_regs_h26x_params		h26x_params;	/* 64-74, 80-106 */
	struct vdpu383_regs_common_addr		common_addr;	/* 128-134, 140-161 */
	struct vdpu383_regs_vp9_addr		vp9_addr;	/* 168-232 */
} __packed;

/* The codec address block must take the same space as for HEVC and H.264 */
static_assert(sizeof(struct vdpu383_regs_vp9_addr) ==
	      sizeof(struct vdpu383_regs_h26x_addr));

#endif /* _RKVDEC_VDPU383_VP9_REGS_H_ */

/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright (C) 2018 BayLibre, SAS
 * Author: Maxime Jourdan <mjourdan@baylibre.com>
 *
 * Per-compatible decoder capabilities and firmware.
 */

#ifndef __MESON_AMVDEC_PLATFORM_H_
#define __MESON_AMVDEC_PLATFORM_H_

#include "amvdec.h"

struct amvdec_format;

enum amvdec_revision {
	AMVDEC_REVISION_GXBB,
	AMVDEC_REVISION_GXL,
	AMVDEC_REVISION_GXLX,
	AMVDEC_REVISION_GXM,
	AMVDEC_REVISION_G12A,
	AMVDEC_REVISION_SM1,
	AMVDEC_REVISION_S4,
};

/**
 * struct amvdec_platform - per-compatible decoder description
 * @formats: supported OUTPUT formats
 * @num_formats: number of entries in @formats
 * @revision: SoC generation
 * @dmc_chan_sts: S4 generation: offset of the DMC channel status register
 *		  in the "dmc" window
 * @dos_canvas: the decoder has no DMC canvas LUT and uses the one inside the
 *		DOS bus (MDEC_CAV_*); output frames need the T7 byte swap
 * @av1_host_parser: the AV1 microcode does not program the stream/parser
 *		front-end itself (T7): the host must do it, as the vendor
 *		driver does, or the microcode never finds the sequence header
 * @dmc_vdec_mask: DMC port mask to park for VDEC_1 (0: BIT(21))
 * @dmc_hevc_mask: DMC port mask to park for HEVC (0: BIT(4) | BIT(8))
 * @dos_reg_s6: S6 moved some HEVC_ASSIST and related DOS registers; see
 *		meson_amvdec_dos_reg()
 * @av1_rpm_swap: the AV1 microcode writes the RPM parameter block with the
 *		order of every group of four 16-bit words reversed (T7)
 * @vc1_advanced_only: the VC-1 microcode does not decode the Simple and Main
 *		profiles (WMV3) the way the driver feeds them: only the
 *		Advanced profile is offered
 */
struct amvdec_platform {
	const struct amvdec_format *formats;
	const u32 num_formats;
	enum amvdec_revision revision;
	u32 dmc_chan_sts;
	bool dos_canvas;
	bool av1_host_parser;
	bool av1_rpm_swap;
	u32 dmc_vdec_mask;
	u32 dmc_hevc_mask;
	bool dos_reg_s6;
	bool vc1_advanced_only;
};

/* DMC port masks: G12A..SC2 defaults unless the platform overrides them */
static inline u32 amvdec_dmc_vdec_mask(const struct amvdec_platform *p)
{
	return p->dmc_vdec_mask ? p->dmc_vdec_mask : BIT(21);
}

static inline u32 amvdec_dmc_hevc_mask(const struct amvdec_platform *p)
{
	return p->dmc_hevc_mask ? p->dmc_hevc_mask : (BIT(4) | BIT(8));
}

extern const struct amvdec_platform meson_amvdec_platform_gxbb;
extern const struct amvdec_platform meson_amvdec_platform_gxm;
extern const struct amvdec_platform meson_amvdec_platform_gxl;
extern const struct amvdec_platform meson_amvdec_platform_gxlx;
extern const struct amvdec_platform meson_amvdec_platform_g12a;
extern const struct amvdec_platform meson_amvdec_platform_sm1;
extern const struct amvdec_platform meson_amvdec_platform_s4;
extern const struct amvdec_platform meson_amvdec_platform_sc2;
extern const struct amvdec_platform meson_amvdec_platform_t7;
extern const struct amvdec_platform meson_amvdec_platform_s6;
extern const struct amvdec_platform meson_amvdec_platform_s7;

#endif

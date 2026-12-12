// SPDX-License-Identifier: (GPL-2.0-only OR MIT)
/*
 * Amlogic S6 Peripherals Clock Controller Driver
 *
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include "clk-dualdiv.h"
#include "clk-regmap.h"
#include "meson-clkc-utils.h"
#include <dt-bindings/clock/amlogic,s6-peripherals-clkc.h>

#define CLKCTRL_RTC_BY_OSCIN_CTRL0              0x008
#define CLKCTRL_RTC_BY_OSCIN_CTRL1              0x00c
#define CLKCTRL_RTC_CTRL                        0x010
#define CLKCTRL_SYS_CLK_EN0_REG0                0x044
#define CLKCTRL_SYS_CLK_EN0_REG1                0x048
#define CLKCTRL_SYS_CLK_EN0_REG2                0x04c
#define CLKCTRL_SYS_CLK_EN0_REG3                0x050
#define CLKCTRL_CECB_CTRL0                      0x090
#define CLKCTRL_CECB_CTRL1                      0x094
#define CLKCTRL_SC_CLK_CTRL                     0x098
#define CLKCTRL_DSPA_CLK_CTRL0                  0x09c
#define CLKCTRL_CLK12_24_CTRL                   0x0a8
#define CLKCTRL_AXI_CLK_EN0                     0x0ac
#define CLKCTRL_VID_CLK_CTRL                    0x0c0
#define CLKCTRL_VID_CLK_CTRL2                   0x0c4
#define CLKCTRL_VID_CLK_DIV                     0x0c8
#define CLKCTRL_VIID_CLK_DIV                    0x0cc
#define CLKCTRL_VIID_CLK_CTRL                   0x0d0
#define CLKCTRL_HDMI_CLK_CTRL                   0x0e0
#define CLKCTRL_VPU_CLK_CTRL                    0x0e8
#define CLKCTRL_VPU_CLKB_CTRL                   0x0ec
#define CLKCTRL_VPU_CLKC_CTRL                   0x0f0
#define CLKCTRL_VID_LOCK_CLK_CTRL               0x0f4
#define CLKCTRL_VDIN_MEAS_CLK_CTRL              0x0f8
#define CLKCTRL_VAPBCLK_CTRL                    0x0fc
#define CLKCTRL_CDAC_CLK_CTRL                   0x108
#define CLKCTRL_MIPI_CSI_PHY_CLK_CTRL           0x10c
#define CLKCTRL_CSI2_ADAPT_CLK_CTRL             0x110
#define CLKCTRL_HTX_CLK_CTRL0                   0x11c
#define CLKCTRL_HTX_CLK_CTRL1                   0x120
#define CLKCTRL_VDEC_CLK_CTRL                   0x140
#define CLKCTRL_VDEC2_CLK_CTRL                  0x144
#define CLKCTRL_VDEC3_CLK_CTRL                  0x148
#define CLKCTRL_VDEC4_CLK_CTRL                  0x14c
#define CLKCTRL_TS_CLK_CTRL                     0x158
#define CLKCTRL_MALI_CLK_CTRL                   0x15c
#define CLKCTRL_MALI_STACK_CLK_CTRL             0x160
#define CLKCTRL_ETH_CLK_CTRL                    0x164
#define CLKCTRL_NAND_CLK_CTRL                   0x168
#define CLKCTRL_SD_EMMC_CLK_CTRL                0x16c
#define CLKCTRL_SPICC_CLK_CTRL                  0x174
#define CLKCTRL_GEN_CLK_CTRL                    0x178
#define CLKCTRL_SAR_CLK_CTRL0                   0x17c
#define CLKCTRL_PWM_CLK_AB_CTRL                 0x180
#define CLKCTRL_PWM_CLK_GH_CTRL                 0x18c
#define CLKCTRL_PWM_CLK_IJ_CTRL                 0x190
#define CLKCTRL_AMFC_CLK_CTRL                   0x194
#define CLKCTRL_VC9000E_CLK_CTRL                0x198
#define CLKCTRL_NNA_CLK_CTRL                    0x19c
#define CLKCTRL_USB_CLK_CTRL                    0x1a0
#define CLKCTRL_PCIE_CLK_CTRL                   0x1a4
#define CLKCTRL_CMPR_CLK_CTRL                   0x1a8
#define CLKCTRL_DEWARPA_CLK_CTRL                0x1ac

static struct clk_regmap s6_rtc_dual_clkin = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_RTC_BY_OSCIN_CTRL0,
		.bit_idx = 31,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "rtc_dual_clkin",
		.ops = &clk_regmap_gate_ops,
		.parent_data = &(const struct clk_parent_data) {
			.fw_name = "xtal",
		},
		.num_parents = 1,
	},
};

static const struct meson_clk_dualdiv_param s6_rtc_dual_div_table[] = {
	{ 733, 732, 8, 11, 1 },
	{ }
};

static struct clk_regmap s6_rtc_dual_div = {
	.data = &(struct meson_clk_dualdiv_data) {
		.n1 = {
			.reg_off = CLKCTRL_RTC_BY_OSCIN_CTRL0,
			.shift   = 0,
			.width   = 12,
		},
		.n2 = {
			.reg_off = CLKCTRL_RTC_BY_OSCIN_CTRL0,
			.shift   = 12,
			.width   = 12,
		},
		.m1 = {
			.reg_off = CLKCTRL_RTC_BY_OSCIN_CTRL1,
			.shift   = 0,
			.width   = 12,
		},
		.m2 = {
			.reg_off = CLKCTRL_RTC_BY_OSCIN_CTRL1,
			.shift   = 12,
			.width   = 12,
		},
		.dual = {
			.reg_off = CLKCTRL_RTC_BY_OSCIN_CTRL0,
			.shift   = 28,
			.width   = 2,
		},
		.table = s6_rtc_dual_div_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "rtc_dual_div",
		.ops = &meson_clk_dualdiv_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_rtc_dual_clkin.hw,
		},
		.num_parents = 1,
	},
};

static const struct clk_parent_data s6_rtc_dual_parent_data[] = {
	{ .hw = &s6_rtc_dual_div.hw },
	{ .hw = &s6_rtc_dual_clkin.hw }
};

static struct clk_regmap s6_rtc_dual_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_RTC_BY_OSCIN_CTRL1,
		.mask = 0x1,
		.shift = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "rtc_dual_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_rtc_dual_parent_data,
		.num_parents = ARRAY_SIZE(s6_rtc_dual_parent_data),
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_rtc_dual = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_RTC_BY_OSCIN_CTRL0,
		.bit_idx = 30,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "rtc_dual",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_rtc_dual_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_rtc_clk_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .hw = &s6_rtc_dual.hw }
};

static struct clk_regmap s6_rtc_clk = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_RTC_CTRL,
		.mask = 0x3,
		.shift = 0,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "rtc_clk",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_rtc_clk_parent_data,
		.num_parents = ARRAY_SIZE(s6_rtc_clk_parent_data),
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_clk_24m_in = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_CLK12_24_CTRL,
		.bit_idx = 11,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "clk_24m_in",
		.ops = &clk_regmap_gate_ops,
		.parent_data = &(const struct clk_parent_data) {
			.fw_name = "xtal",
		},
		.num_parents = 1,
	},
};

static struct clk_fixed_factor s6_clk_12m_div = {
	.mult = 1,
	.div = 2,
	.hw.init = &(struct clk_init_data) {
		.name = "clk_12m_div",
		.ops = &clk_fixed_factor_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_clk_24m_in.hw,
		},
		.num_parents = 1,
	},
};

static const struct clk_parent_data s6_clk_12m_parent_data[] = {
	{ .hw = &s6_clk_24m_in.hw },
	{ .hw = &s6_clk_12m_div.hw }
};

static struct clk_regmap s6_clk_12m = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_CLK12_24_CTRL,
		.mask = 0x1,
		.shift = 10,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "clk_12m",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_clk_12m_parent_data,
		.num_parents = ARRAY_SIZE(s6_clk_12m_parent_data),
	},
};

static const struct clk_parent_data s6_sar_adc_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "sys_clk" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" }
};

static struct clk_regmap s6_sar_adc_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_SAR_CLK_CTRL0,
		.mask = 0x3,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sar_adc_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_sar_adc_parent_data,
		.num_parents = ARRAY_SIZE(s6_sar_adc_parent_data),
	},
};

static struct clk_regmap s6_sar_adc_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_SAR_CLK_CTRL0,
		.shift = 0,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sar_adc_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_sar_adc_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_sar_adc = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_SAR_CLK_CTRL0,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sar_adc",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_sar_adc_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_cecb_dual_clkin = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_CECB_CTRL0,
		.bit_idx = 31,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "cecb_dual_clkin",
		.ops = &clk_regmap_gate_ops,
		.parent_data = &(const struct clk_parent_data) {
			.fw_name = "xtal",
		},
		.num_parents = 1,
	},
};

static const struct meson_clk_dualdiv_param s6_cecb_dual_div_table[] = {
	{ 733, 732, 8, 11, 1 },
	{ }
};

static struct clk_regmap s6_cecb_dual_div = {
	.data = &(struct meson_clk_dualdiv_data) {
		.n1 = {
			.reg_off = CLKCTRL_CECB_CTRL0,
			.shift   = 0,
			.width   = 12,
		},
		.n2 = {
			.reg_off = CLKCTRL_CECB_CTRL0,
			.shift   = 12,
			.width   = 12,
		},
		.m1 = {
			.reg_off = CLKCTRL_CECB_CTRL1,
			.shift   = 0,
			.width   = 12,
		},
		.m2 = {
			.reg_off = CLKCTRL_CECB_CTRL1,
			.shift   = 12,
			.width   = 12,
		},
		.dual = {
			.reg_off = CLKCTRL_CECB_CTRL0,
			.shift   = 28,
			.width   = 2,
		},
		.table = s6_cecb_dual_div_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "cecb_dual_div",
		.ops = &meson_clk_dualdiv_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_cecb_dual_clkin.hw,
		},
		.num_parents = 1,
	},
};

static const struct clk_parent_data s6_cecb_dual_parent_data[] = {
	{ .hw = &s6_cecb_dual_div.hw },
	{ .hw = &s6_cecb_dual_clkin.hw }
};

static struct clk_regmap s6_cecb_dual_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_CECB_CTRL1,
		.mask = 0x1,
		.shift = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "cecb_dual_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_cecb_dual_parent_data,
		.num_parents = ARRAY_SIZE(s6_cecb_dual_parent_data),
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_cecb_dual = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_CECB_CTRL0,
		.bit_idx = 30,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "cecb_dual",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_cecb_dual_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_cecb_clk_parent_data[] = {
	{ .hw = &s6_cecb_dual.hw },
	{ .hw = &s6_rtc_clk.hw }
};

static struct clk_regmap s6_cecb_clk = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_CECB_CTRL1,
		.mask = 0x1,
		.shift = 31,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "cecb_clk",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_cecb_clk_parent_data,
		.num_parents = ARRAY_SIZE(s6_cecb_clk_parent_data),
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_sc_pre_parent_data[] = {
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "xtal" }
};

static struct clk_regmap s6_sc_pre_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_SC_CLK_CTRL,
		.mask = 0x3,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sc_pre_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_sc_pre_parent_data,
		.num_parents = ARRAY_SIZE(s6_sc_pre_parent_data),
	},
};

static struct clk_regmap s6_sc_pre_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_SC_CLK_CTRL,
		.shift = 0,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sc_pre_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_sc_pre_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_sc_pre = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_SC_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sc_pre",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_sc_pre_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_sc = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_SC_CLK_CTRL,
		.shift = 16,
		.width = 4,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sc",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_sc_pre.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_cdac_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div5" }
};

static struct clk_regmap s6_cdac_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_CDAC_CLK_CTRL,
		.mask = 0x3,
		.shift = 16,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "cdac_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_cdac_parent_data,
		.num_parents = ARRAY_SIZE(s6_cdac_parent_data),
	},
};

static struct clk_regmap s6_cdac_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_CDAC_CLK_CTRL,
		.shift = 0,
		.width = 16,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "cdac_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_cdac_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_cdac = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_CDAC_CLK_CTRL,
		.bit_idx = 20,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "cdac",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_cdac_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static u32 s6_video_src_01_parent_table[] = { 1, 2, 4, 5, 6, 7 };
static const struct clk_parent_data s6_video_src_01_parent_data[] = {
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" }
};

static struct clk_regmap s6_video_src0_in_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VID_CLK_CTRL,
		.mask = 0x7,
		.shift = 16,
		.table = s6_video_src_01_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video_src0_in_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_video_src_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_video_src_01_parent_data),
	},
};

static struct clk_regmap s6_video_src0_in = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_DIV,
		.bit_idx = 16,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video_src0_in",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src0_in_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_video_src0_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VID_CLK_DIV,
		.shift = 0,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video_src0_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src0_in.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_video_src0 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL,
		.bit_idx = 19,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video_src0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src0_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_video_src1_in_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VIID_CLK_CTRL,
		.mask = 0x7,
		.shift = 16,
		.table = s6_video_src_01_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video_src1_in_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_video_src_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_video_src_01_parent_data),
	},
};

static struct clk_regmap s6_video_src1_in = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VIID_CLK_DIV,
		.bit_idx = 16,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video_src1_in",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src1_in_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_video_src1_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VIID_CLK_DIV,
		.shift = 0,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video_src1_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src1_in.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_video_src1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VIID_CLK_CTRL,
		.bit_idx = 19,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video_src1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src1_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_video0_div1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL,
		.bit_idx = 0,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video0_div1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src0.hw,
		},
		.num_parents = 1,
		.flags = CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_video0_div2_gate = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL,
		.bit_idx = 1,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video0_div2_gate",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src0.hw,
		},
		.num_parents = 1,
		.flags = CLK_IGNORE_UNUSED,
	},
};

static struct clk_fixed_factor s6_video0_div2 = {
	.mult = 1,
	.div = 2,
	.hw.init = &(struct clk_init_data) {
		.name = "video0_div2",
		.ops = &clk_fixed_factor_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video0_div2_gate.hw,
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_video0_div4_gate = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL,
		.bit_idx = 2,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video0_div4_gate",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src0.hw,
		},
		.num_parents = 1,
		.flags = CLK_IGNORE_UNUSED,
	},
};

static struct clk_fixed_factor s6_video0_div4 = {
	.mult = 1,
	.div = 4,
	.hw.init = &(struct clk_init_data) {
		.name = "video0_div4",
		.ops = &clk_fixed_factor_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video0_div4_gate.hw,
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_video0_div6_gate = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL,
		.bit_idx = 3,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video0_div6_gate",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src0.hw,
		},
		.num_parents = 1,
		.flags = CLK_IGNORE_UNUSED,
	},
};

static struct clk_fixed_factor s6_video0_div6 = {
	.mult = 1,
	.div = 6,
	.hw.init = &(struct clk_init_data) {
		.name = "video0_div6",
		.ops = &clk_fixed_factor_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video0_div6_gate.hw,
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_video0_div12_gate = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL,
		.bit_idx = 4,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video0_div12_gate",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src0.hw,
		},
		.num_parents = 1,
		.flags = CLK_IGNORE_UNUSED,
	},
};

static struct clk_fixed_factor s6_video0_div12 = {
	.mult = 1,
	.div = 12,
	.hw.init = &(struct clk_init_data) {
		.name = "video0_div12",
		.ops = &clk_fixed_factor_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video0_div12_gate.hw,
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_video2_div1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VIID_CLK_CTRL,
		.bit_idx = 0,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video2_div1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src1.hw,
		},
		.num_parents = 1,
		.flags = CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_video2_div2_gate = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VIID_CLK_CTRL,
		.bit_idx = 1,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video2_div2_gate",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src1.hw,
		},
		.num_parents = 1,
		.flags = CLK_IGNORE_UNUSED,
	},
};

static struct clk_fixed_factor s6_video2_div2 = {
	.mult = 1,
	.div = 2,
	.hw.init = &(struct clk_init_data) {
		.name = "video2_div2",
		.ops = &clk_fixed_factor_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video2_div2_gate.hw,
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_video2_div4_gate = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VIID_CLK_CTRL,
		.bit_idx = 2,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video2_div4_gate",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src1.hw,
		},
		.num_parents = 1,
		.flags = CLK_IGNORE_UNUSED,
	},
};

static struct clk_fixed_factor s6_video2_div4 = {
	.mult = 1,
	.div = 4,
	.hw.init = &(struct clk_init_data) {
		.name = "video2_div4",
		.ops = &clk_fixed_factor_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video2_div4_gate.hw,
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_video2_div6_gate = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VIID_CLK_CTRL,
		.bit_idx = 3,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video2_div6_gate",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src1.hw,
		},
		.num_parents = 1,
		.flags = CLK_IGNORE_UNUSED,
	},
};

static struct clk_fixed_factor s6_video2_div6 = {
	.mult = 1,
	.div = 6,
	.hw.init = &(struct clk_init_data) {
		.name = "video2_div6",
		.ops = &clk_fixed_factor_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video2_div6_gate.hw,
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_video2_div12_gate = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VIID_CLK_CTRL,
		.bit_idx = 4,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "video2_div12_gate",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video_src1.hw,
		},
		.num_parents = 1,
		.flags = CLK_IGNORE_UNUSED,
	},
};

static struct clk_fixed_factor s6_video2_div12 = {
	.mult = 1,
	.div = 12,
	.hw.init = &(struct clk_init_data) {
		.name = "video2_div12",
		.ops = &clk_fixed_factor_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_video2_div12_gate.hw,
		},
		.num_parents = 1,
	},
};

static const struct clk_parent_data s6_lcd_an_parent_data[] = {
	{ .hw = &s6_video0_div6.hw },
	{ .hw = &s6_video0_div12.hw }
};

static struct clk_regmap s6_lcd_an_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VID_CLK_CTRL,
		.mask = 0x1,
		.shift = 13,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "lcd_an_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_lcd_an_parent_data,
		.num_parents = ARRAY_SIZE(s6_lcd_an_parent_data),
	},
};

static struct clk_regmap s6_lcd_an = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL,
		.bit_idx = 14,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "lcd_an",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_lcd_an_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_lcd_an_ph2 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL2,
		.bit_idx = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "lcd_an_ph2",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_lcd_an.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_lcd_an_ph3 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL2,
		.bit_idx = 6,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "lcd_an_ph3",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_lcd_an.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static u32 s6_hdmitx_parent_table[] = { 0, 1, 2, 3, 4, 8, 9, 10, 11, 12 };
static const struct clk_parent_data s6_hdmitx_parent_data[] = {
	{ .hw = &s6_video0_div1.hw },
	{ .hw = &s6_video0_div2.hw },
	{ .hw = &s6_video0_div4.hw },
	{ .hw = &s6_video0_div6.hw },
	{ .hw = &s6_video0_div12.hw },
	{ .hw = &s6_video2_div1.hw },
	{ .hw = &s6_video2_div2.hw },
	{ .hw = &s6_video2_div4.hw },
	{ .hw = &s6_video2_div6.hw },
	{ .hw = &s6_video2_div12.hw }
};

static struct clk_regmap s6_enci_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VID_CLK_DIV,
		.mask = 0xf,
		.shift = 28,
		.table = s6_hdmitx_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "enci_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hdmitx_parent_data,
		.num_parents = ARRAY_SIZE(s6_hdmitx_parent_data),
	},
};

static struct clk_regmap s6_enci = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL2,
		.bit_idx = 0,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "enci",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_enci_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_encp_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VID_CLK_DIV,
		.mask = 0xf,
		.shift = 24,
		.table = s6_hdmitx_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "encp_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hdmitx_parent_data,
		.num_parents = ARRAY_SIZE(s6_hdmitx_parent_data),
	},
};

static struct clk_regmap s6_encp = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL2,
		.bit_idx = 2,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "encp",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_encp_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_encl_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VIID_CLK_DIV,
		.mask = 0xf,
		.shift = 12,
		.table = s6_hdmitx_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "encl_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hdmitx_parent_data,
		.num_parents = ARRAY_SIZE(s6_hdmitx_parent_data),
	},
};

static struct clk_regmap s6_encl = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL2,
		.bit_idx = 3,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "encl",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_encl_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_vdac_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VIID_CLK_DIV,
		.mask = 0xf,
		.shift = 28,
		.table = s6_hdmitx_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdac_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hdmitx_parent_data,
		.num_parents = ARRAY_SIZE(s6_hdmitx_parent_data),
	},
};

static struct clk_regmap s6_vdac = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL2,
		.bit_idx = 4,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdac",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vdac_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_hdmitx_pixel_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_HDMI_CLK_CTRL,
		.mask = 0xf,
		.shift = 16,
		.table = s6_hdmitx_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_pixel_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hdmitx_parent_data,
		.num_parents = ARRAY_SIZE(s6_hdmitx_parent_data),
	},
};

static struct clk_regmap s6_hdmitx_pixel = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL2,
		.bit_idx = 5,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_pixel",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hdmitx_pixel_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static struct clk_regmap s6_hdmitx_fe_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_HDMI_CLK_CTRL,
		.mask = 0xf,
		.shift = 20,
		.table = s6_hdmitx_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_fe_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hdmitx_parent_data,
		.num_parents = ARRAY_SIZE(s6_hdmitx_parent_data),
	},
};

static struct clk_regmap s6_hdmitx_fe = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_CLK_CTRL2,
		.bit_idx = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_fe",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hdmitx_fe_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static const struct clk_parent_data s6_mali_01_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" }
};

static struct clk_regmap s6_mali_0_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_MALI_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_0_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_mali_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_mali_01_parent_data),
	},
};

static struct clk_regmap s6_mali_0_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_MALI_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_0_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mali_0_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_mali_0 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_MALI_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mali_0_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static struct clk_regmap s6_mali_1_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_MALI_CLK_CTRL,
		.mask = 0x7,
		.shift = 25,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_1_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_mali_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_mali_01_parent_data),
	},
};

static struct clk_regmap s6_mali_1_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_MALI_CLK_CTRL,
		.shift = 16,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_1_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mali_1_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_mali_1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_MALI_CLK_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mali_1_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static const struct clk_parent_data s6_mali_parent_data[] = {
	{ .hw = &s6_mali_0.hw },
	{ .hw = &s6_mali_1.hw }
};

static struct clk_regmap s6_mali = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_MALI_CLK_CTRL,
		.mask = 0x1,
		.shift = 31,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_mali_parent_data,
		.num_parents = ARRAY_SIZE(s6_mali_parent_data),
		.flags = CLK_SET_RATE_PARENT |
			 CLK_OPS_PARENT_ENABLE,
	},
};

static const struct clk_parent_data s6_mali_stack_01_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" }
};

static struct clk_regmap s6_mali_stack_0_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_MALI_STACK_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_stack_0_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_mali_stack_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_mali_stack_01_parent_data),
	},
};

static struct clk_regmap s6_mali_stack_0_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_MALI_STACK_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_stack_0_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mali_stack_0_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_mali_stack_0 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_MALI_STACK_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_stack_0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mali_stack_0_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static struct clk_regmap s6_mali_stack_1_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_MALI_STACK_CLK_CTRL,
		.mask = 0x7,
		.shift = 25,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_stack_1_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_mali_stack_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_mali_stack_01_parent_data),
	},
};

static struct clk_regmap s6_mali_stack_1_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_MALI_STACK_CLK_CTRL,
		.shift = 16,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_stack_1_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mali_stack_1_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_mali_stack_1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_MALI_STACK_CLK_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_stack_1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mali_stack_1_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static const struct clk_parent_data s6_mali_stack_parent_data[] = {
	{ .hw = &s6_mali_stack_0.hw },
	{ .hw = &s6_mali_stack_1.hw }
};

static struct clk_regmap s6_mali_stack = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_MALI_STACK_CLK_CTRL,
		.mask = 0x1,
		.shift = 31,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mali_stack",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_mali_stack_parent_data,
		.num_parents = ARRAY_SIZE(s6_mali_stack_parent_data),
		.flags = CLK_SET_RATE_PARENT |
			 CLK_OPS_PARENT_ENABLE,
	},
};

static const struct clk_parent_data s6_vdec_01_parent_data[] = {
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "xtal" }
};

static struct clk_regmap s6_vdec_0_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VDEC_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdec_0_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vdec_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_vdec_01_parent_data),
	},
};

static struct clk_regmap s6_vdec_0_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VDEC_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdec_0_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vdec_0_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vdec_0 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VDEC_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdec_0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vdec_0_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static struct clk_regmap s6_vdec_1_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VDEC3_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdec_1_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vdec_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_vdec_01_parent_data),
	},
};

static struct clk_regmap s6_vdec_1_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VDEC3_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdec_1_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vdec_1_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vdec_1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VDEC3_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdec_1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vdec_1_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static const struct clk_parent_data s6_vdec_parent_data[] = {
	{ .hw = &s6_vdec_0.hw },
	{ .hw = &s6_vdec_1.hw }
};

static struct clk_regmap s6_vdec = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VDEC3_CLK_CTRL,
		.mask = 0x1,
		.shift = 15,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdec",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vdec_parent_data,
		.num_parents = ARRAY_SIZE(s6_vdec_parent_data),
		.flags = CLK_SET_RATE_PARENT |
			 CLK_OPS_PARENT_ENABLE,
	},
};

static const struct clk_parent_data s6_hevcf_01_parent_data[] = {
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "xtal" }
};

static struct clk_regmap s6_hevcf_0_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VDEC2_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hevcf_0_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hevcf_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_hevcf_01_parent_data),
	},
};

static struct clk_regmap s6_hevcf_0_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VDEC2_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hevcf_0_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hevcf_0_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_hevcf_0 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VDEC2_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hevcf_0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hevcf_0_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static struct clk_regmap s6_hevcf_1_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VDEC4_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hevcf_1_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hevcf_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_hevcf_01_parent_data),
	},
};

static struct clk_regmap s6_hevcf_1_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VDEC4_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hevcf_1_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hevcf_1_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_hevcf_1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VDEC4_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hevcf_1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hevcf_1_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static const struct clk_parent_data s6_hevcf_parent_data[] = {
	{ .hw = &s6_hevcf_0.hw },
	{ .hw = &s6_hevcf_1.hw }
};

static struct clk_regmap s6_hevcf = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VDEC4_CLK_CTRL,
		.mask = 0x1,
		.shift = 15,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hevcf",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hevcf_parent_data,
		.num_parents = ARRAY_SIZE(s6_hevcf_parent_data),
		.flags = CLK_SET_RATE_PARENT |
			 CLK_OPS_PARENT_ENABLE,
	},
};

static u32 s6_vpu_01_parent_table[] = { 0, 1, 2, 3, 4, 6, 7 };
static const struct clk_parent_data s6_vpu_01_parent_data[] = {
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "gp1_pll" }
};

static struct clk_regmap s6_vpu_0_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VPU_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
		.table = s6_vpu_01_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_0_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vpu_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_vpu_01_parent_data),
	},
};

static struct clk_regmap s6_vpu_0_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VPU_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_0_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_0_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vpu_0 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VPU_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_0_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static struct clk_regmap s6_vpu_1_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VPU_CLK_CTRL,
		.mask = 0x7,
		.shift = 25,
		.table = s6_vpu_01_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_1_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vpu_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_vpu_01_parent_data),
	},
};

static struct clk_regmap s6_vpu_1_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VPU_CLK_CTRL,
		.shift = 16,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_1_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_1_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vpu_1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VPU_CLK_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_1_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static const struct clk_parent_data s6_vpu_parent_data[] = {
	{ .hw = &s6_vpu_0.hw },
	{ .hw = &s6_vpu_1.hw }
};

static struct clk_regmap s6_vpu = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VPU_CLK_CTRL,
		.mask = 0x1,
		.shift = 31,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vpu_parent_data,
		.num_parents = ARRAY_SIZE(s6_vpu_parent_data),
		.flags = CLK_SET_RATE_PARENT |
			 CLK_OPS_PARENT_ENABLE,
	},
};

static const struct clk_parent_data s6_vpu_clkb_tmp_parent_data[] = {
	{ .hw = &s6_vpu.hw },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" }
};

static struct clk_regmap s6_vpu_clkb_tmp_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VPU_CLKB_CTRL,
		.mask = 0x3,
		.shift = 20,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkb_tmp_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vpu_clkb_tmp_parent_data,
		.num_parents = ARRAY_SIZE(s6_vpu_clkb_tmp_parent_data),
	},
};

static struct clk_regmap s6_vpu_clkb_tmp_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VPU_CLKB_CTRL,
		.shift = 16,
		.width = 4,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkb_tmp_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_clkb_tmp_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vpu_clkb_tmp = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VPU_CLKB_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkb_tmp",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_clkb_tmp_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vpu_clkb_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VPU_CLKB_CTRL,
		.shift = 0,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkb_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_clkb_tmp.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vpu_clkb = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VPU_CLKB_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkb",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_clkb_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static u32 s6_vpu_clkc_01_parent_table[] = { 0, 1, 2, 3, 4, 6, 7 };
static const struct clk_parent_data s6_vpu_clkc_01_parent_data[] = {
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "gp1_pll" }
};

static struct clk_regmap s6_vpu_clkc_0_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VPU_CLKC_CTRL,
		.mask = 0x7,
		.shift = 9,
		.table = s6_vpu_clkc_01_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkc_0_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vpu_clkc_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_vpu_clkc_01_parent_data),
	},
};

static struct clk_regmap s6_vpu_clkc_0_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VPU_CLKC_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkc_0_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_clkc_0_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vpu_clkc_0 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VPU_CLKC_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkc_0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_clkc_0_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static struct clk_regmap s6_vpu_clkc_1_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VPU_CLKC_CTRL,
		.mask = 0x7,
		.shift = 25,
		.table = s6_vpu_clkc_01_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkc_1_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vpu_clkc_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_vpu_clkc_01_parent_data),
	},
};

static struct clk_regmap s6_vpu_clkc_1_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VPU_CLKC_CTRL,
		.shift = 16,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkc_1_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_clkc_1_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vpu_clkc_1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VPU_CLKC_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkc_1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vpu_clkc_1_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static const struct clk_parent_data s6_vpu_clkc_parent_data[] = {
	{ .hw = &s6_vpu_clkc_0.hw },
	{ .hw = &s6_vpu_clkc_1.hw }
};

static struct clk_regmap s6_vpu_clkc = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VPU_CLKC_CTRL,
		.mask = 0x1,
		.shift = 31,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vpu_clkc",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vpu_clkc_parent_data,
		.num_parents = ARRAY_SIZE(s6_vpu_clkc_parent_data),
		.flags = CLK_SET_RATE_PARENT |
			 CLK_OPS_PARENT_ENABLE,
	},
};

static u32 s6_vapb_01_parent_table[] = { 0, 1, 2, 3, 4, 6, 7 };
static const struct clk_parent_data s6_vapb_01_parent_data[] = {
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "fclk_div2p5" }
};

static struct clk_regmap s6_vapb_0_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VAPBCLK_CTRL,
		.mask = 0x7,
		.shift = 9,
		.table = s6_vapb_01_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vapb_0_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vapb_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_vapb_01_parent_data),
	},
};

static struct clk_regmap s6_vapb_0_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VAPBCLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vapb_0_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vapb_0_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vapb_0 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VAPBCLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vapb_0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vapb_0_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static struct clk_regmap s6_vapb_1_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VAPBCLK_CTRL,
		.mask = 0x7,
		.shift = 25,
		.table = s6_vapb_01_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vapb_1_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vapb_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_vapb_01_parent_data),
	},
};

static struct clk_regmap s6_vapb_1_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VAPBCLK_CTRL,
		.shift = 16,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vapb_1_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vapb_1_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vapb_1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VAPBCLK_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vapb_1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vapb_1_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static const struct clk_parent_data s6_vapb_parent_data[] = {
	{ .hw = &s6_vapb_0.hw },
	{ .hw = &s6_vapb_1.hw }
};

static struct clk_regmap s6_vapb = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VAPBCLK_CTRL,
		.mask = 0x1,
		.shift = 31,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vapb",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vapb_parent_data,
		.num_parents = ARRAY_SIZE(s6_vapb_parent_data),
		.flags = CLK_SET_RATE_PARENT |
			 CLK_OPS_PARENT_ENABLE,
	},
};

static struct clk_regmap s6_ge2d = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VAPBCLK_CTRL,
		.bit_idx = 30,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "ge2d",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vapb.hw,
		},
		.num_parents = 1,
	},
};

static const struct clk_parent_data s6_dewarpa_parent_data[] = {
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "gp0_pll" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "gp1_pll" }
};

static struct clk_regmap s6_dewarpa_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_DEWARPA_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "dewarpa_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_dewarpa_parent_data,
		.num_parents = ARRAY_SIZE(s6_dewarpa_parent_data),
	},
};

static struct clk_regmap s6_dewarpa_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_DEWARPA_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "dewarpa_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_dewarpa_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_dewarpa = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_DEWARPA_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "dewarpa",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_dewarpa_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_cmpr_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "gp1_pll" }
};

static struct clk_regmap s6_cmpr_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_CMPR_CLK_CTRL,
		.mask = 0x7,
		.shift = 25,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "cmpr_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_cmpr_parent_data,
		.num_parents = ARRAY_SIZE(s6_cmpr_parent_data),
	},
};

static struct clk_regmap s6_cmpr_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_CMPR_CLK_CTRL,
		.shift = 16,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "cmpr_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_cmpr_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_cmpr = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_CMPR_CLK_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "cmpr",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_cmpr_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_hdmitx_sys_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" }
};

static struct clk_regmap s6_hdmitx_sys_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_HDMI_CLK_CTRL,
		.mask = 0x3,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_sys_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hdmitx_sys_parent_data,
		.num_parents = ARRAY_SIZE(s6_hdmitx_sys_parent_data),
	},
};

static struct clk_regmap s6_hdmitx_sys_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_HDMI_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_sys_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hdmitx_sys_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_hdmitx_sys = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_HDMI_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_sys",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hdmitx_sys_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static const struct clk_parent_data s6_hdmitx_prif_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" }
};

static struct clk_regmap s6_hdmitx_prif_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_HTX_CLK_CTRL0,
		.mask = 0x3,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_prif_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hdmitx_prif_parent_data,
		.num_parents = ARRAY_SIZE(s6_hdmitx_prif_parent_data),
	},
};

static struct clk_regmap s6_hdmitx_prif_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_HTX_CLK_CTRL0,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_prif_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hdmitx_prif_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_hdmitx_prif = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_HTX_CLK_CTRL0,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_prif",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hdmitx_prif_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static const struct clk_parent_data s6_hdmitx_200m_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" }
};

static struct clk_regmap s6_hdmitx_200m_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_HTX_CLK_CTRL0,
		.mask = 0x3,
		.shift = 25,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_200m_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hdmitx_200m_parent_data,
		.num_parents = ARRAY_SIZE(s6_hdmitx_200m_parent_data),
	},
};

static struct clk_regmap s6_hdmitx_200m_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_HTX_CLK_CTRL0,
		.shift = 16,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_200m_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hdmitx_200m_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_hdmitx_200m = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_HTX_CLK_CTRL0,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_200m",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hdmitx_200m_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static const struct clk_parent_data s6_hdmitx_aud_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" }
};

static struct clk_regmap s6_hdmitx_aud_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_HTX_CLK_CTRL1,
		.mask = 0x3,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_aud_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_hdmitx_aud_parent_data,
		.num_parents = ARRAY_SIZE(s6_hdmitx_aud_parent_data),
	},
};

static struct clk_regmap s6_hdmitx_aud_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_HTX_CLK_CTRL1,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_aud_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hdmitx_aud_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_hdmitx_aud = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_HTX_CLK_CTRL1,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "hdmitx_aud",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_hdmitx_aud_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT | CLK_IGNORE_UNUSED,
	},
};

static u32 s6_pwm_a_parent_table[] = { 0, 2, 3 };
static const struct clk_parent_data s6_pwm_a_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" }
};

static struct clk_regmap s6_pwm_a_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_PWM_CLK_AB_CTRL,
		.mask = 0x3,
		.shift = 9,
		.table = s6_pwm_a_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_a_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_pwm_a_parent_data,
		.num_parents = ARRAY_SIZE(s6_pwm_a_parent_data),
	},
};

static struct clk_regmap s6_pwm_a_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_PWM_CLK_AB_CTRL,
		.shift = 0,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_a_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_a_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_pwm_a = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_PWM_CLK_AB_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_a",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_a_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static u32 s6_pwm_b_parent_table[] = { 0, 2, 3 };
static const struct clk_parent_data s6_pwm_b_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" }
};

static struct clk_regmap s6_pwm_b_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_PWM_CLK_AB_CTRL,
		.mask = 0x3,
		.shift = 25,
		.table = s6_pwm_b_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_b_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_pwm_b_parent_data,
		.num_parents = ARRAY_SIZE(s6_pwm_b_parent_data),
	},
};

static struct clk_regmap s6_pwm_b_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_PWM_CLK_AB_CTRL,
		.shift = 16,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_b_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_b_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_pwm_b = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_PWM_CLK_AB_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_b",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_b_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static u32 s6_pwm_g_parent_table[] = { 0, 2, 3 };
static const struct clk_parent_data s6_pwm_g_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" }
};

static struct clk_regmap s6_pwm_g_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_PWM_CLK_GH_CTRL,
		.mask = 0x3,
		.shift = 9,
		.table = s6_pwm_g_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_g_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_pwm_g_parent_data,
		.num_parents = ARRAY_SIZE(s6_pwm_g_parent_data),
	},
};

static struct clk_regmap s6_pwm_g_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_PWM_CLK_GH_CTRL,
		.shift = 0,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_g_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_g_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_pwm_g = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_PWM_CLK_GH_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_g",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_g_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static u32 s6_pwm_h_parent_table[] = { 0, 2, 3 };
static const struct clk_parent_data s6_pwm_h_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" }
};

static struct clk_regmap s6_pwm_h_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_PWM_CLK_GH_CTRL,
		.mask = 0x3,
		.shift = 25,
		.table = s6_pwm_h_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_h_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_pwm_h_parent_data,
		.num_parents = ARRAY_SIZE(s6_pwm_h_parent_data),
	},
};

static struct clk_regmap s6_pwm_h_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_PWM_CLK_GH_CTRL,
		.shift = 16,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_h_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_h_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_pwm_h = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_PWM_CLK_GH_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_h",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_h_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static u32 s6_pwm_i_parent_table[] = { 0, 2, 3 };
static const struct clk_parent_data s6_pwm_i_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" }
};

static struct clk_regmap s6_pwm_i_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_PWM_CLK_IJ_CTRL,
		.mask = 0x3,
		.shift = 9,
		.table = s6_pwm_i_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_i_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_pwm_i_parent_data,
		.num_parents = ARRAY_SIZE(s6_pwm_i_parent_data),
	},
};

static struct clk_regmap s6_pwm_i_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_PWM_CLK_IJ_CTRL,
		.shift = 0,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_i_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_i_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_pwm_i = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_PWM_CLK_IJ_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_i",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_i_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static u32 s6_pwm_j_parent_table[] = { 0, 2, 3 };
static const struct clk_parent_data s6_pwm_j_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" }
};

static struct clk_regmap s6_pwm_j_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_PWM_CLK_IJ_CTRL,
		.mask = 0x3,
		.shift = 25,
		.table = s6_pwm_j_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_j_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_pwm_j_parent_data,
		.num_parents = ARRAY_SIZE(s6_pwm_j_parent_data),
	},
};

static struct clk_regmap s6_pwm_j_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_PWM_CLK_IJ_CTRL,
		.shift = 16,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_j_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_j_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_pwm_j = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_PWM_CLK_IJ_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pwm_j",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pwm_j_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_spicc0_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "sys_clk" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "gp1_pll" }
};

static struct clk_regmap s6_spicc0_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_SPICC_CLK_CTRL,
		.mask = 0x7,
		.shift = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "spicc0_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_spicc0_parent_data,
		.num_parents = ARRAY_SIZE(s6_spicc0_parent_data),
	},
};

static struct clk_regmap s6_spicc0_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_SPICC_CLK_CTRL,
		.shift = 0,
		.width = 6,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "spicc0_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_spicc0_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_spicc0 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_SPICC_CLK_CTRL,
		.bit_idx = 6,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "spicc0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_spicc0_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static u32 s6_sd_emmc_a_parent_table[] = { 0, 1, 2, 3, 4, 6, 7 };
static const struct clk_parent_data s6_sd_emmc_a_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "gp0_pll" }
};

static struct clk_regmap s6_sd_emmc_a_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_SD_EMMC_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
		.table = s6_sd_emmc_a_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sd_emmc_a_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_sd_emmc_a_parent_data,
		.num_parents = ARRAY_SIZE(s6_sd_emmc_a_parent_data),
	},
};

static struct clk_regmap s6_sd_emmc_a_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_SD_EMMC_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sd_emmc_a_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_sd_emmc_a_mux.hw,
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_sd_emmc_a = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_SD_EMMC_CLK_CTRL,
		.bit_idx = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sd_emmc_a",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_sd_emmc_a_div.hw,
		},
		.num_parents = 1,
	},
};

static u32 s6_sd_emmc_b_parent_table[] = { 0, 1, 2, 3, 4, 6, 7 };
static const struct clk_parent_data s6_sd_emmc_b_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "gp0_pll" }
};

static struct clk_regmap s6_sd_emmc_b_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_SD_EMMC_CLK_CTRL,
		.mask = 0x7,
		.shift = 25,
		.table = s6_sd_emmc_b_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sd_emmc_b_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_sd_emmc_b_parent_data,
		.num_parents = ARRAY_SIZE(s6_sd_emmc_b_parent_data),
	},
};

static struct clk_regmap s6_sd_emmc_b_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_SD_EMMC_CLK_CTRL,
		.shift = 16,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sd_emmc_b_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_sd_emmc_b_mux.hw,
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_sd_emmc_b = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_SD_EMMC_CLK_CTRL,
		.bit_idx = 23,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sd_emmc_b",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_sd_emmc_b_div.hw,
		},
		.num_parents = 1,
	},
};

static u32 s6_sd_emmc_c_parent_table[] = { 0, 1, 2, 3, 4, 6, 7 };
static const struct clk_parent_data s6_sd_emmc_c_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "gp0_pll" }
};

static struct clk_regmap s6_sd_emmc_c_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_NAND_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
		.table = s6_sd_emmc_c_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sd_emmc_c_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_sd_emmc_c_parent_data,
		.num_parents = ARRAY_SIZE(s6_sd_emmc_c_parent_data),
	},
};

static struct clk_regmap s6_sd_emmc_c_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_NAND_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sd_emmc_c_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_sd_emmc_c_mux.hw,
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_sd_emmc_c = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_NAND_CLK_CTRL,
		.bit_idx = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "sd_emmc_c",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_sd_emmc_c_div.hw,
		},
		.num_parents = 1,
	},
};

static const struct clk_parent_data s6_vdin_meas_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" }
};

static struct clk_regmap s6_vdin_meas_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VDIN_MEAS_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdin_meas_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vdin_meas_parent_data,
		.num_parents = ARRAY_SIZE(s6_vdin_meas_parent_data),
	},
};

static struct clk_regmap s6_vdin_meas_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VDIN_MEAS_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdin_meas_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vdin_meas_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vdin_meas = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VDIN_MEAS_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vdin_meas",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vdin_meas_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_vid_lock_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .hw = &s6_encl.hw },
	{ .hw = &s6_enci.hw },
	{ .hw = &s6_encp.hw }
};

static struct clk_regmap s6_vid_lock_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VID_LOCK_CLK_CTRL,
		.mask = 0x3,
		.shift = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vid_lock_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vid_lock_parent_data,
		.num_parents = ARRAY_SIZE(s6_vid_lock_parent_data),
	},
};

static struct clk_regmap s6_vid_lock_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VID_LOCK_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vid_lock_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vid_lock_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vid_lock = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VID_LOCK_CLK_CTRL,
		.bit_idx = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vid_lock",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vid_lock_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_eth_clk_rmii_parent_data[] = {
	{ .fw_name = "fclk_div2" }
};

static struct clk_regmap s6_eth_clk_rmii_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_ETH_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "eth_clk_rmii_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_eth_clk_rmii_parent_data,
		.num_parents = ARRAY_SIZE(s6_eth_clk_rmii_parent_data),
	},
};

static struct clk_regmap s6_eth_clk_rmii_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_ETH_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "eth_clk_rmii_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_eth_clk_rmii_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_eth_clk_rmii = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_ETH_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "eth_clk_rmii",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_eth_clk_rmii_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_fixed_factor s6_eth_clk125m_div = {
	.mult = 1,
	.div = 8,
	.hw.init = &(struct clk_init_data) {
		.name = "eth_clk125m_div",
		.ops = &clk_fixed_factor_ops,
		.parent_data = &(const struct clk_parent_data) {
			.fw_name = "fclk_div2",
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_eth_clk125m = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_ETH_CLK_CTRL,
		.bit_idx = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "eth_clk125m",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_eth_clk125m_div.hw,
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_ts_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_TS_CLK_CTRL,
		.shift = 0,
		.width = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "ts_div",
		.ops = &clk_regmap_divider_ops,
		.parent_data = &(const struct clk_parent_data) {
			.fw_name = "xtal"
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_ts = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_TS_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "ts",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_ts_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_amfc_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "sys_clk" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" }
};

static struct clk_regmap s6_amfc_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_AMFC_CLK_CTRL,
		.mask = 0x7,
		.shift = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "amfc_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_amfc_parent_data,
		.num_parents = ARRAY_SIZE(s6_amfc_parent_data),
	},
};

static struct clk_regmap s6_amfc_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_AMFC_CLK_CTRL,
		.shift = 0,
		.width = 6,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "amfc_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_amfc_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_amfc = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_AMFC_CLK_CTRL,
		.bit_idx = 6,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "amfc",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_amfc_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_csi2_adapt_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "gp0_pll" }
};

static struct clk_regmap s6_csi2_adapt_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_CSI2_ADAPT_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "csi2_adapt_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_csi2_adapt_parent_data,
		.num_parents = ARRAY_SIZE(s6_csi2_adapt_parent_data),
	},
};

static struct clk_regmap s6_csi2_adapt_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_CSI2_ADAPT_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "csi2_adapt_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_csi2_adapt_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_csi2_adapt = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_CSI2_ADAPT_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "csi2_adapt",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_csi2_adapt_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_mipi_csi_phy_01_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "gp0_pll" },
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" }
};

static struct clk_regmap s6_mipi_csi_phy_0_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_MIPI_CSI_PHY_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mipi_csi_phy_0_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_mipi_csi_phy_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_mipi_csi_phy_01_parent_data),
	},
};

static struct clk_regmap s6_mipi_csi_phy_0_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_MIPI_CSI_PHY_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mipi_csi_phy_0_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mipi_csi_phy_0_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_mipi_csi_phy_0 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_MIPI_CSI_PHY_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mipi_csi_phy_0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mipi_csi_phy_0_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static struct clk_regmap s6_mipi_csi_phy_1_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_MIPI_CSI_PHY_CLK_CTRL,
		.mask = 0x7,
		.shift = 25,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mipi_csi_phy_1_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_mipi_csi_phy_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_mipi_csi_phy_01_parent_data),
	},
};

static struct clk_regmap s6_mipi_csi_phy_1_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_MIPI_CSI_PHY_CLK_CTRL,
		.shift = 16,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mipi_csi_phy_1_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mipi_csi_phy_1_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_mipi_csi_phy_1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_MIPI_CSI_PHY_CLK_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mipi_csi_phy_1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mipi_csi_phy_1_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static const struct clk_parent_data s6_mipi_csi_phy_parent_data[] = {
	{ .hw = &s6_mipi_csi_phy_0.hw },
	{ .hw = &s6_mipi_csi_phy_1.hw }
};

static struct clk_regmap s6_mipi_csi_phy = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_MIPI_CSI_PHY_CLK_CTRL,
		.mask = 0x1,
		.shift = 31,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mipi_csi_phy",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_mipi_csi_phy_parent_data,
		.num_parents = ARRAY_SIZE(s6_mipi_csi_phy_parent_data),
		.flags = CLK_SET_RATE_PARENT |
			 CLK_OPS_PARENT_ENABLE,
	},
};

static u32 s6_mipi_dsi_meas_parent_table[] = { 0, 1, 2, 3, 5, 6, 7 };
static const struct clk_parent_data s6_mipi_dsi_meas_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "gp0_pll" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "fclk_div7" }
};

static struct clk_regmap s6_mipi_dsi_meas_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VDIN_MEAS_CLK_CTRL,
		.mask = 0x7,
		.shift = 21,
		.table = s6_mipi_dsi_meas_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mipi_dsi_meas_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_mipi_dsi_meas_parent_data,
		.num_parents = ARRAY_SIZE(s6_mipi_dsi_meas_parent_data),
	},
};

static struct clk_regmap s6_mipi_dsi_meas_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VDIN_MEAS_CLK_CTRL,
		.shift = 12,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mipi_dsi_meas_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mipi_dsi_meas_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_mipi_dsi_meas = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VDIN_MEAS_CLK_CTRL,
		.bit_idx = 20,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "mipi_dsi_meas",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mipi_dsi_meas_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_nna_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "hifi_pll" }
};

static struct clk_regmap s6_nna_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_NNA_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "nna_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_nna_parent_data,
		.num_parents = ARRAY_SIZE(s6_nna_parent_data),
	},
};

static struct clk_regmap s6_nna_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_NNA_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "nna_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_nna_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_nna = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_NNA_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "nna",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_nna_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_vc9000e_axi_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "gp0_pll" }
};

static struct clk_regmap s6_vc9000e_axi_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VC9000E_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vc9000e_axi_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vc9000e_axi_parent_data,
		.num_parents = ARRAY_SIZE(s6_vc9000e_axi_parent_data),
	},
};

static struct clk_regmap s6_vc9000e_axi_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VC9000E_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vc9000e_axi_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vc9000e_axi_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vc9000e_axi = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VC9000E_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vc9000e_axi",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vc9000e_axi_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_vc9000e_core_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "gp0_pll" }
};

static struct clk_regmap s6_vc9000e_core_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_VC9000E_CLK_CTRL,
		.mask = 0x7,
		.shift = 25,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vc9000e_core_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_vc9000e_core_parent_data,
		.num_parents = ARRAY_SIZE(s6_vc9000e_core_parent_data),
	},
};

static struct clk_regmap s6_vc9000e_core_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_VC9000E_CLK_CTRL,
		.shift = 16,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vc9000e_core_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vc9000e_core_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_vc9000e_core = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_VC9000E_CLK_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "vc9000e_core",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_vc9000e_core_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_dspa_01_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "gp2_pll" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "hifi_pll" },
	{ .hw = &s6_rtc_clk.hw }
};

static struct clk_regmap s6_dspa_0_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_DSPA_CLK_CTRL0,
		.mask = 0x7,
		.shift = 10,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "dspa_0_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_dspa_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_dspa_01_parent_data),
	},
};

static struct clk_regmap s6_dspa_0_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_DSPA_CLK_CTRL0,
		.shift = 0,
		.width = 10,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "dspa_0_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_dspa_0_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_dspa_0 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_DSPA_CLK_CTRL0,
		.bit_idx = 13,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "dspa_0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_dspa_0_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static struct clk_regmap s6_dspa_1_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_DSPA_CLK_CTRL0,
		.mask = 0x7,
		.shift = 26,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "dspa_1_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_dspa_01_parent_data,
		.num_parents = ARRAY_SIZE(s6_dspa_01_parent_data),
	},
};

static struct clk_regmap s6_dspa_1_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_DSPA_CLK_CTRL0,
		.shift = 16,
		.width = 10,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "dspa_1_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_dspa_1_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_dspa_1 = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_DSPA_CLK_CTRL0,
		.bit_idx = 29,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "dspa_1",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_dspa_1_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT |
			 CLK_SET_RATE_GATE,
	},
};

static const struct clk_parent_data s6_dspa_parent_data[] = {
	{ .hw = &s6_dspa_0.hw },
	{ .hw = &s6_dspa_1.hw }
};

static struct clk_regmap s6_dspa = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_DSPA_CLK_CTRL0,
		.mask = 0x1,
		.shift = 15,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "dspa",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_dspa_parent_data,
		.num_parents = ARRAY_SIZE(s6_dspa_parent_data),
		.flags = CLK_SET_RATE_PARENT |
			 CLK_OPS_PARENT_ENABLE,
	},
};

static const struct clk_parent_data s6_pcie_tl_parent_data[] = {
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "gp0_pll" },
	{ .fw_name = "sys_clk" },
	{ .fw_name = "xtal" }
};

static struct clk_regmap s6_pcie_tl_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_PCIE_CLK_CTRL,
		.mask = 0x7,
		.shift = 25,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pcie_tl_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_pcie_tl_parent_data,
		.num_parents = ARRAY_SIZE(s6_pcie_tl_parent_data),
	},
};

static struct clk_regmap s6_pcie_tl_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_PCIE_CLK_CTRL,
		.shift = 16,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pcie_tl_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pcie_tl_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_pcie_tl = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_PCIE_CLK_CTRL,
		.bit_idx = 24,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "pcie_tl",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_pcie_tl_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static u32 s6_usb_250m_parent_table[] = { 0, 1, 2, 3, 4, 7 };
static const struct clk_parent_data s6_usb_250m_parent_data[] = {
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "fclk_div7" },
	{ .fw_name = "fclk_div2p5" }
};

static struct clk_regmap s6_usb_250m_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_USB_CLK_CTRL,
		.mask = 0x7,
		.shift = 9,
		.table = s6_usb_250m_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "usb_250m_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_usb_250m_parent_data,
		.num_parents = ARRAY_SIZE(s6_usb_250m_parent_data),
	},
};

static struct clk_regmap s6_usb_250m_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_USB_CLK_CTRL,
		.shift = 0,
		.width = 7,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "usb_250m_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_usb_250m_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_usb_250m = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_USB_CLK_CTRL,
		.bit_idx = 8,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "usb_250m",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_usb_250m_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static u32 s6_gen_parent_table[] = { 0, 1, 5, 6, 7, 8, 9, 19, 20, 21, 22, 23,
				 24, 29 };
static const struct clk_parent_data s6_gen_parent_data[] = {
	{ .fw_name = "xtal" },
	{ .hw = &s6_rtc_clk.hw },
	{ .fw_name = "gp0_pll" },
	{ .fw_name = "hifi1_pll" },
	{ .fw_name = "hifi_pll" },
	{ .fw_name = "gp1_pll" },
	{ .fw_name = "gp2_pll" },
	{ .fw_name = "fclk_div2" },
	{ .fw_name = "fclk_div2p5" },
	{ .fw_name = "fclk_div3" },
	{ .fw_name = "fclk_div4" },
	{ .fw_name = "fclk_div5" },
	{ .fw_name = "fclk_div7" },
	{ .hw = &s6_mipi_csi_phy.hw }
};

static struct clk_regmap s6_gen_mux = {
	.data = &(struct clk_regmap_mux_data) {
		.offset = CLKCTRL_GEN_CLK_CTRL,
		.mask = 0x1f,
		.shift = 12,
		.table = s6_gen_parent_table,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "gen_mux",
		.ops = &clk_regmap_mux_ops,
		.parent_data = s6_gen_parent_data,
		.num_parents = ARRAY_SIZE(s6_gen_parent_data),
	},
};

static struct clk_regmap s6_gen_div = {
	.data = &(struct clk_regmap_div_data) {
		.offset = CLKCTRL_GEN_CLK_CTRL,
		.shift = 0,
		.width = 11,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "gen_div",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_gen_mux.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_gen = {
	.data = &(struct clk_regmap_gate_data) {
		.offset = CLKCTRL_GEN_CLK_CTRL,
		.bit_idx = 11,
	},
	.hw.init = &(struct clk_init_data) {
		.name = "gen",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_gen_div.hw,
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static const struct clk_parent_data s6_sys_clk_pdata = { .fw_name = "sys_clk" };
static const struct clk_parent_data s6_axi_clk_pdata = { .fw_name = "axi_clk" };

#define S6_GATE(_name, _reg, _bit, _pdata)				\
static struct clk_regmap s6_##_name = {					\
	.data = &(struct clk_regmap_gate_data) {			\
		.offset = (_reg),					\
		.bit_idx = (_bit),					\
	},								\
	.hw.init = &(struct clk_init_data) {				\
		.name = #_name,						\
		.ops = &clk_regmap_gate_ops,				\
		.parent_data = (_pdata),				\
		.num_parents = 1,					\
		.flags = CLK_IGNORE_UNUSED,				\
	},								\
}

#define S6_GATE_HW(_name, _reg, _bit, _parent)				\
static struct clk_regmap s6_##_name = {					\
	.data = &(struct clk_regmap_gate_data) {			\
		.offset = (_reg),					\
		.bit_idx = (_bit),					\
	},								\
	.hw.init = &(struct clk_init_data) {				\
		.name = #_name,						\
		.ops = &clk_regmap_gate_ops,				\
		.parent_hws = (const struct clk_hw *[]) {		\
			&(_parent).hw					\
		},							\
		.num_parents = 1,					\
		.flags = CLK_IGNORE_UNUSED,				\
	},								\
}

S6_GATE(sys_am_axi, CLKCTRL_SYS_CLK_EN0_REG0, 0, &s6_sys_clk_pdata);
S6_GATE(sys_dos, CLKCTRL_SYS_CLK_EN0_REG0, 1, &s6_sys_clk_pdata);
S6_GATE(sys_vc9000e, CLKCTRL_SYS_CLK_EN0_REG0, 2, &s6_sys_clk_pdata);
S6_GATE(sys_mipi_dsi, CLKCTRL_SYS_CLK_EN0_REG0, 3, &s6_sys_clk_pdata);
S6_GATE(sys_eth_phy, CLKCTRL_SYS_CLK_EN0_REG0, 4, &s6_sys_clk_pdata);
S6_GATE(sys_amfc, CLKCTRL_SYS_CLK_EN0_REG0, 5, &s6_sys_clk_pdata);
S6_GATE(sys_mali, CLKCTRL_SYS_CLK_EN0_REG0, 6, &s6_sys_clk_pdata);
S6_GATE(sys_nna, CLKCTRL_SYS_CLK_EN0_REG0, 7, &s6_sys_clk_pdata);
S6_GATE(sys_eth_mac, CLKCTRL_SYS_CLK_EN0_REG0, 8, &s6_sys_clk_pdata);
S6_GATE(sys_aocpu, CLKCTRL_SYS_CLK_EN0_REG0, 13, &s6_sys_clk_pdata);
S6_GATE(sys_aucpu, CLKCTRL_SYS_CLK_EN0_REG0, 14, &s6_sys_clk_pdata);
S6_GATE(sys_cec, CLKCTRL_SYS_CLK_EN0_REG0, 16, &s6_sys_clk_pdata);
S6_GATE(sys_mipi_dsi_phy, CLKCTRL_SYS_CLK_EN0_REG0, 20, &s6_sys_clk_pdata);
S6_GATE(sys_sd_emmc_a, CLKCTRL_SYS_CLK_EN0_REG0, 24, &s6_sys_clk_pdata);
S6_GATE(sys_sd_emmc_b, CLKCTRL_SYS_CLK_EN0_REG0, 25, &s6_sys_clk_pdata);
S6_GATE(sys_sd_emmc_c, CLKCTRL_SYS_CLK_EN0_REG0, 26, &s6_sys_clk_pdata);
S6_GATE(sys_smartcard, CLKCTRL_SYS_CLK_EN0_REG0, 27, &s6_sys_clk_pdata);
S6_GATE(sys_acodec, CLKCTRL_SYS_CLK_EN0_REG0, 28, &s6_sys_clk_pdata);
S6_GATE(sys_msr_clk, CLKCTRL_SYS_CLK_EN0_REG0, 30, &s6_sys_clk_pdata);
S6_GATE(sys_ir_ctrl, CLKCTRL_SYS_CLK_EN0_REG0, 31, &s6_sys_clk_pdata);
S6_GATE(sys_audio, CLKCTRL_SYS_CLK_EN0_REG1, 0, &s6_sys_clk_pdata);
S6_GATE(sys_eth, CLKCTRL_SYS_CLK_EN0_REG1, 3, &s6_sys_clk_pdata);
S6_GATE(sys_uart_a, CLKCTRL_SYS_CLK_EN0_REG1, 5, &s6_sys_clk_pdata);
S6_GATE(sys_uart_b, CLKCTRL_SYS_CLK_EN0_REG1, 6, &s6_sys_clk_pdata);
S6_GATE(sys_uart_c, CLKCTRL_SYS_CLK_EN0_REG1, 7, &s6_sys_clk_pdata);
S6_GATE(sys_uart_d, CLKCTRL_SYS_CLK_EN0_REG1, 8, &s6_sys_clk_pdata);
S6_GATE(sys_uart_e, CLKCTRL_SYS_CLK_EN0_REG1, 9, &s6_sys_clk_pdata);
S6_GATE(sys_ts_core, CLKCTRL_SYS_CLK_EN0_REG1, 15, &s6_sys_clk_pdata);
S6_GATE(sys_ts_pll, CLKCTRL_SYS_CLK_EN0_REG1, 16, &s6_sys_clk_pdata);
S6_GATE(sys_csi_dig_clkin, CLKCTRL_SYS_CLK_EN0_REG1, 18, &s6_sys_clk_pdata);
S6_GATE(sys_ge2d, CLKCTRL_SYS_CLK_EN0_REG1, 20, &s6_sys_clk_pdata);
S6_GATE(sys_spicc0, CLKCTRL_SYS_CLK_EN0_REG1, 21, &s6_sys_clk_pdata);
S6_GATE(sys_usb3drd, CLKCTRL_SYS_CLK_EN0_REG1, 25, &s6_sys_clk_pdata);
S6_GATE(sys_usb2drd, CLKCTRL_SYS_CLK_EN0_REG1, 26, &s6_sys_clk_pdata);
S6_GATE(sys_pcie_phy, CLKCTRL_SYS_CLK_EN0_REG1, 27, &s6_sys_clk_pdata);
S6_GATE(sys_pcie_mac, CLKCTRL_SYS_CLK_EN0_REG1, 28, &s6_sys_clk_pdata);
S6_GATE(sys_i2c_m_a, CLKCTRL_SYS_CLK_EN0_REG1, 30, &s6_sys_clk_pdata);
S6_GATE_HW(sys_i2c_m_b, CLKCTRL_SYS_CLK_EN0_REG1, 31, s6_sys_i2c_m_a);
S6_GATE_HW(sys_i2c_m_c, CLKCTRL_SYS_CLK_EN0_REG2, 0, s6_sys_i2c_m_a);
S6_GATE_HW(sys_i2c_m_d, CLKCTRL_SYS_CLK_EN0_REG2, 1, s6_sys_i2c_m_a);
S6_GATE_HW(sys_i2c_m_e, CLKCTRL_SYS_CLK_EN0_REG2, 2, s6_sys_i2c_m_a);
S6_GATE_HW(sys_i2c_m_f, CLKCTRL_SYS_CLK_EN0_REG2, 3, s6_sys_i2c_m_a);
S6_GATE(sys_hdmitx_apb, CLKCTRL_SYS_CLK_EN0_REG2, 4, &s6_sys_clk_pdata);
S6_GATE(sys_i2c_s_a, CLKCTRL_SYS_CLK_EN0_REG2, 5, &s6_sys_clk_pdata);
S6_GATE(sys_hdmi20_aes, CLKCTRL_SYS_CLK_EN0_REG2, 9, &s6_sys_clk_pdata);
S6_GATE(sys_mmc_apb, CLKCTRL_SYS_CLK_EN0_REG2, 11, &s6_sys_clk_pdata);
S6_GATE(sys_csi2_host, CLKCTRL_SYS_CLK_EN0_REG2, 16, &s6_sys_clk_pdata);
S6_GATE(sys_csi2_adapt, CLKCTRL_SYS_CLK_EN0_REG2, 17, &s6_sys_clk_pdata);
S6_GATE(sys_cpu_apb, CLKCTRL_SYS_CLK_EN0_REG2, 19, &s6_sys_clk_pdata);
S6_GATE(sys_dspa, CLKCTRL_SYS_CLK_EN0_REG2, 21, &s6_sys_clk_pdata);
S6_GATE(sys_vpu_intr, CLKCTRL_SYS_CLK_EN0_REG2, 25, &s6_sys_clk_pdata);
S6_GATE(sys_csi2_phy0, CLKCTRL_SYS_CLK_EN0_REG2, 27, &s6_sys_clk_pdata);
S6_GATE(sys_sar_adc, CLKCTRL_SYS_CLK_EN0_REG2, 28, &s6_sys_clk_pdata);
static struct clk_regmap s6_sys_pwm_a;
S6_GATE_HW(sys_pwm_j, CLKCTRL_SYS_CLK_EN0_REG2, 29, s6_sys_pwm_a);
S6_GATE(sys_gic, CLKCTRL_SYS_CLK_EN0_REG2, 30, &s6_sys_clk_pdata);
S6_GATE_HW(sys_pwm_i, CLKCTRL_SYS_CLK_EN0_REG2, 31, s6_sys_pwm_a);
S6_GATE_HW(sys_pwm_h, CLKCTRL_SYS_CLK_EN0_REG3, 0, s6_sys_pwm_a);
S6_GATE_HW(sys_pwm_g, CLKCTRL_SYS_CLK_EN0_REG3, 1, s6_sys_pwm_a);
S6_GATE_HW(sys_pwm_f, CLKCTRL_SYS_CLK_EN0_REG3, 2, s6_sys_pwm_a);
S6_GATE_HW(sys_pwm_e, CLKCTRL_SYS_CLK_EN0_REG3, 3, s6_sys_pwm_a);
S6_GATE_HW(sys_pwm_d, CLKCTRL_SYS_CLK_EN0_REG3, 4, s6_sys_pwm_a);
S6_GATE_HW(sys_pwm_c, CLKCTRL_SYS_CLK_EN0_REG3, 5, s6_sys_pwm_a);
S6_GATE_HW(sys_pwm_b, CLKCTRL_SYS_CLK_EN0_REG3, 6, s6_sys_pwm_a);
S6_GATE(sys_pwm_a, CLKCTRL_SYS_CLK_EN0_REG3, 7, &s6_sys_clk_pdata);
S6_GATE(axi_ao_nic, CLKCTRL_AXI_CLK_EN0, 0, &s6_axi_clk_pdata);
S6_GATE(axi_sram, CLKCTRL_AXI_CLK_EN0, 1, &s6_axi_clk_pdata);
S6_GATE(axi_dev0_mmc, CLKCTRL_AXI_CLK_EN0, 2, &s6_axi_clk_pdata);
S6_GATE(axi_cpu_sram, CLKCTRL_AXI_CLK_EN0, 4, &s6_axi_clk_pdata);

/* Array of all clocks provided by this provider */
static struct clk_hw *s6_peripherals_hw_clks[] = {
	[CLKID_RTC_DUAL_CLKIN]	= &s6_rtc_dual_clkin.hw,
	[CLKID_RTC_DUAL_DIV]	= &s6_rtc_dual_div.hw,
	[CLKID_RTC_DUAL_MUX]	= &s6_rtc_dual_mux.hw,
	[CLKID_RTC_DUAL]	= &s6_rtc_dual.hw,
	[CLKID_RTC_CLK]	= &s6_rtc_clk.hw,
	[CLKID_CLK_24M_IN]	= &s6_clk_24m_in.hw,
	[CLKID_CLK_12M_DIV]	= &s6_clk_12m_div.hw,
	[CLKID_CLK_12M]	= &s6_clk_12m.hw,
	[CLKID_SAR_ADC_MUX]	= &s6_sar_adc_mux.hw,
	[CLKID_SAR_ADC_DIV]	= &s6_sar_adc_div.hw,
	[CLKID_SAR_ADC]	= &s6_sar_adc.hw,
	[CLKID_CECB_DUAL_CLKIN]	= &s6_cecb_dual_clkin.hw,
	[CLKID_CECB_DUAL_DIV]	= &s6_cecb_dual_div.hw,
	[CLKID_CECB_DUAL_MUX]	= &s6_cecb_dual_mux.hw,
	[CLKID_CECB_DUAL]	= &s6_cecb_dual.hw,
	[CLKID_CECB_CLK]	= &s6_cecb_clk.hw,
	[CLKID_SC_PRE_MUX]	= &s6_sc_pre_mux.hw,
	[CLKID_SC_PRE_DIV]	= &s6_sc_pre_div.hw,
	[CLKID_SC_PRE]	= &s6_sc_pre.hw,
	[CLKID_SC]	= &s6_sc.hw,
	[CLKID_CDAC_MUX]	= &s6_cdac_mux.hw,
	[CLKID_CDAC_DIV]	= &s6_cdac_div.hw,
	[CLKID_CDAC]	= &s6_cdac.hw,
	[CLKID_VIDEO_SRC0_IN_MUX]	= &s6_video_src0_in_mux.hw,
	[CLKID_VIDEO_SRC0_IN]	= &s6_video_src0_in.hw,
	[CLKID_VIDEO_SRC0_DIV]	= &s6_video_src0_div.hw,
	[CLKID_VIDEO_SRC0]	= &s6_video_src0.hw,
	[CLKID_VIDEO_SRC1_IN_MUX]	= &s6_video_src1_in_mux.hw,
	[CLKID_VIDEO_SRC1_IN]	= &s6_video_src1_in.hw,
	[CLKID_VIDEO_SRC1_DIV]	= &s6_video_src1_div.hw,
	[CLKID_VIDEO_SRC1]	= &s6_video_src1.hw,
	[CLKID_VIDEO0_DIV1]	= &s6_video0_div1.hw,
	[CLKID_VIDEO0_DIV2_GATE]	= &s6_video0_div2_gate.hw,
	[CLKID_VIDEO0_DIV2]	= &s6_video0_div2.hw,
	[CLKID_VIDEO0_DIV4_GATE]	= &s6_video0_div4_gate.hw,
	[CLKID_VIDEO0_DIV4]	= &s6_video0_div4.hw,
	[CLKID_VIDEO0_DIV6_GATE]	= &s6_video0_div6_gate.hw,
	[CLKID_VIDEO0_DIV6]	= &s6_video0_div6.hw,
	[CLKID_VIDEO0_DIV12_GATE]	= &s6_video0_div12_gate.hw,
	[CLKID_VIDEO0_DIV12]	= &s6_video0_div12.hw,
	[CLKID_VIDEO2_DIV1]	= &s6_video2_div1.hw,
	[CLKID_VIDEO2_DIV2_GATE]	= &s6_video2_div2_gate.hw,
	[CLKID_VIDEO2_DIV2]	= &s6_video2_div2.hw,
	[CLKID_VIDEO2_DIV4_GATE]	= &s6_video2_div4_gate.hw,
	[CLKID_VIDEO2_DIV4]	= &s6_video2_div4.hw,
	[CLKID_VIDEO2_DIV6_GATE]	= &s6_video2_div6_gate.hw,
	[CLKID_VIDEO2_DIV6]	= &s6_video2_div6.hw,
	[CLKID_VIDEO2_DIV12_GATE]	= &s6_video2_div12_gate.hw,
	[CLKID_VIDEO2_DIV12]	= &s6_video2_div12.hw,
	[CLKID_LCD_AN_MUX]	= &s6_lcd_an_mux.hw,
	[CLKID_LCD_AN]	= &s6_lcd_an.hw,
	[CLKID_LCD_AN_PH2]	= &s6_lcd_an_ph2.hw,
	[CLKID_LCD_AN_PH3]	= &s6_lcd_an_ph3.hw,
	[CLKID_ENCI_MUX]	= &s6_enci_mux.hw,
	[CLKID_ENCI]	= &s6_enci.hw,
	[CLKID_ENCP_MUX]	= &s6_encp_mux.hw,
	[CLKID_ENCP]	= &s6_encp.hw,
	[CLKID_ENCL_MUX]	= &s6_encl_mux.hw,
	[CLKID_ENCL]	= &s6_encl.hw,
	[CLKID_VDAC_MUX]	= &s6_vdac_mux.hw,
	[CLKID_VDAC]	= &s6_vdac.hw,
	[CLKID_HDMITX_PIXEL_MUX]	= &s6_hdmitx_pixel_mux.hw,
	[CLKID_HDMITX_PIXEL]	= &s6_hdmitx_pixel.hw,
	[CLKID_HDMITX_FE_MUX]	= &s6_hdmitx_fe_mux.hw,
	[CLKID_HDMITX_FE]	= &s6_hdmitx_fe.hw,
	[CLKID_MALI_0_MUX]	= &s6_mali_0_mux.hw,
	[CLKID_MALI_0_DIV]	= &s6_mali_0_div.hw,
	[CLKID_MALI_0]	= &s6_mali_0.hw,
	[CLKID_MALI_1_MUX]	= &s6_mali_1_mux.hw,
	[CLKID_MALI_1_DIV]	= &s6_mali_1_div.hw,
	[CLKID_MALI_1]	= &s6_mali_1.hw,
	[CLKID_MALI]	= &s6_mali.hw,
	[CLKID_MALI_STACK_0_MUX]	= &s6_mali_stack_0_mux.hw,
	[CLKID_MALI_STACK_0_DIV]	= &s6_mali_stack_0_div.hw,
	[CLKID_MALI_STACK_0]	= &s6_mali_stack_0.hw,
	[CLKID_MALI_STACK_1_MUX]	= &s6_mali_stack_1_mux.hw,
	[CLKID_MALI_STACK_1_DIV]	= &s6_mali_stack_1_div.hw,
	[CLKID_MALI_STACK_1]	= &s6_mali_stack_1.hw,
	[CLKID_MALI_STACK]	= &s6_mali_stack.hw,
	[CLKID_VDEC_0_MUX]	= &s6_vdec_0_mux.hw,
	[CLKID_VDEC_0_DIV]	= &s6_vdec_0_div.hw,
	[CLKID_VDEC_0]	= &s6_vdec_0.hw,
	[CLKID_VDEC_1_MUX]	= &s6_vdec_1_mux.hw,
	[CLKID_VDEC_1_DIV]	= &s6_vdec_1_div.hw,
	[CLKID_VDEC_1]	= &s6_vdec_1.hw,
	[CLKID_VDEC]	= &s6_vdec.hw,
	[CLKID_HEVCF_0_MUX]	= &s6_hevcf_0_mux.hw,
	[CLKID_HEVCF_0_DIV]	= &s6_hevcf_0_div.hw,
	[CLKID_HEVCF_0]	= &s6_hevcf_0.hw,
	[CLKID_HEVCF_1_MUX]	= &s6_hevcf_1_mux.hw,
	[CLKID_HEVCF_1_DIV]	= &s6_hevcf_1_div.hw,
	[CLKID_HEVCF_1]	= &s6_hevcf_1.hw,
	[CLKID_HEVCF]	= &s6_hevcf.hw,
	[CLKID_VPU_0_MUX]	= &s6_vpu_0_mux.hw,
	[CLKID_VPU_0_DIV]	= &s6_vpu_0_div.hw,
	[CLKID_VPU_0]	= &s6_vpu_0.hw,
	[CLKID_VPU_1_MUX]	= &s6_vpu_1_mux.hw,
	[CLKID_VPU_1_DIV]	= &s6_vpu_1_div.hw,
	[CLKID_VPU_1]	= &s6_vpu_1.hw,
	[CLKID_VPU]	= &s6_vpu.hw,
	[CLKID_VPU_CLKB_TMP_MUX]	= &s6_vpu_clkb_tmp_mux.hw,
	[CLKID_VPU_CLKB_TMP_DIV]	= &s6_vpu_clkb_tmp_div.hw,
	[CLKID_VPU_CLKB_TMP]	= &s6_vpu_clkb_tmp.hw,
	[CLKID_VPU_CLKB_DIV]	= &s6_vpu_clkb_div.hw,
	[CLKID_VPU_CLKB]	= &s6_vpu_clkb.hw,
	[CLKID_VPU_CLKC_0_MUX]	= &s6_vpu_clkc_0_mux.hw,
	[CLKID_VPU_CLKC_0_DIV]	= &s6_vpu_clkc_0_div.hw,
	[CLKID_VPU_CLKC_0]	= &s6_vpu_clkc_0.hw,
	[CLKID_VPU_CLKC_1_MUX]	= &s6_vpu_clkc_1_mux.hw,
	[CLKID_VPU_CLKC_1_DIV]	= &s6_vpu_clkc_1_div.hw,
	[CLKID_VPU_CLKC_1]	= &s6_vpu_clkc_1.hw,
	[CLKID_VPU_CLKC]	= &s6_vpu_clkc.hw,
	[CLKID_VAPB_0_MUX]	= &s6_vapb_0_mux.hw,
	[CLKID_VAPB_0_DIV]	= &s6_vapb_0_div.hw,
	[CLKID_VAPB_0]	= &s6_vapb_0.hw,
	[CLKID_VAPB_1_MUX]	= &s6_vapb_1_mux.hw,
	[CLKID_VAPB_1_DIV]	= &s6_vapb_1_div.hw,
	[CLKID_VAPB_1]	= &s6_vapb_1.hw,
	[CLKID_VAPB]	= &s6_vapb.hw,
	[CLKID_GE2D]	= &s6_ge2d.hw,
	[CLKID_DEWARPA_MUX]	= &s6_dewarpa_mux.hw,
	[CLKID_DEWARPA_DIV]	= &s6_dewarpa_div.hw,
	[CLKID_DEWARPA]	= &s6_dewarpa.hw,
	[CLKID_CMPR_MUX]	= &s6_cmpr_mux.hw,
	[CLKID_CMPR_DIV]	= &s6_cmpr_div.hw,
	[CLKID_CMPR]	= &s6_cmpr.hw,
	[CLKID_HDMITX_SYS_MUX]	= &s6_hdmitx_sys_mux.hw,
	[CLKID_HDMITX_SYS_DIV]	= &s6_hdmitx_sys_div.hw,
	[CLKID_HDMITX_SYS]	= &s6_hdmitx_sys.hw,
	[CLKID_HDMITX_PRIF_MUX]	= &s6_hdmitx_prif_mux.hw,
	[CLKID_HDMITX_PRIF_DIV]	= &s6_hdmitx_prif_div.hw,
	[CLKID_HDMITX_PRIF]	= &s6_hdmitx_prif.hw,
	[CLKID_HDMITX_200M_MUX]	= &s6_hdmitx_200m_mux.hw,
	[CLKID_HDMITX_200M_DIV]	= &s6_hdmitx_200m_div.hw,
	[CLKID_HDMITX_200M]	= &s6_hdmitx_200m.hw,
	[CLKID_HDMITX_AUD_MUX]	= &s6_hdmitx_aud_mux.hw,
	[CLKID_HDMITX_AUD_DIV]	= &s6_hdmitx_aud_div.hw,
	[CLKID_HDMITX_AUD]	= &s6_hdmitx_aud.hw,
	[CLKID_PWM_A_MUX]	= &s6_pwm_a_mux.hw,
	[CLKID_PWM_A_DIV]	= &s6_pwm_a_div.hw,
	[CLKID_PWM_A]	= &s6_pwm_a.hw,
	[CLKID_PWM_B_MUX]	= &s6_pwm_b_mux.hw,
	[CLKID_PWM_B_DIV]	= &s6_pwm_b_div.hw,
	[CLKID_PWM_B]	= &s6_pwm_b.hw,
	[CLKID_PWM_G_MUX]	= &s6_pwm_g_mux.hw,
	[CLKID_PWM_G_DIV]	= &s6_pwm_g_div.hw,
	[CLKID_PWM_G]	= &s6_pwm_g.hw,
	[CLKID_PWM_H_MUX]	= &s6_pwm_h_mux.hw,
	[CLKID_PWM_H_DIV]	= &s6_pwm_h_div.hw,
	[CLKID_PWM_H]	= &s6_pwm_h.hw,
	[CLKID_PWM_I_MUX]	= &s6_pwm_i_mux.hw,
	[CLKID_PWM_I_DIV]	= &s6_pwm_i_div.hw,
	[CLKID_PWM_I]	= &s6_pwm_i.hw,
	[CLKID_PWM_J_MUX]	= &s6_pwm_j_mux.hw,
	[CLKID_PWM_J_DIV]	= &s6_pwm_j_div.hw,
	[CLKID_PWM_J]	= &s6_pwm_j.hw,
	[CLKID_SPICC0_MUX]	= &s6_spicc0_mux.hw,
	[CLKID_SPICC0_DIV]	= &s6_spicc0_div.hw,
	[CLKID_SPICC0]	= &s6_spicc0.hw,
	[CLKID_SD_EMMC_A_MUX]	= &s6_sd_emmc_a_mux.hw,
	[CLKID_SD_EMMC_A_DIV]	= &s6_sd_emmc_a_div.hw,
	[CLKID_SD_EMMC_A]	= &s6_sd_emmc_a.hw,
	[CLKID_SD_EMMC_B_MUX]	= &s6_sd_emmc_b_mux.hw,
	[CLKID_SD_EMMC_B_DIV]	= &s6_sd_emmc_b_div.hw,
	[CLKID_SD_EMMC_B]	= &s6_sd_emmc_b.hw,
	[CLKID_SD_EMMC_C_MUX]	= &s6_sd_emmc_c_mux.hw,
	[CLKID_SD_EMMC_C_DIV]	= &s6_sd_emmc_c_div.hw,
	[CLKID_SD_EMMC_C]	= &s6_sd_emmc_c.hw,
	[CLKID_VDIN_MEAS_MUX]	= &s6_vdin_meas_mux.hw,
	[CLKID_VDIN_MEAS_DIV]	= &s6_vdin_meas_div.hw,
	[CLKID_VDIN_MEAS]	= &s6_vdin_meas.hw,
	[CLKID_VID_LOCK_MUX]	= &s6_vid_lock_mux.hw,
	[CLKID_VID_LOCK_DIV]	= &s6_vid_lock_div.hw,
	[CLKID_VID_LOCK]	= &s6_vid_lock.hw,
	[CLKID_ETH_CLK_RMII_MUX]	= &s6_eth_clk_rmii_mux.hw,
	[CLKID_ETH_CLK_RMII_DIV]	= &s6_eth_clk_rmii_div.hw,
	[CLKID_ETH_CLK_RMII]	= &s6_eth_clk_rmii.hw,
	[CLKID_ETH_CLK125M_DIV]	= &s6_eth_clk125m_div.hw,
	[CLKID_ETH_CLK125M]	= &s6_eth_clk125m.hw,
	[CLKID_TS_DIV]	= &s6_ts_div.hw,
	[CLKID_TS]	= &s6_ts.hw,
	[CLKID_AMFC_MUX]	= &s6_amfc_mux.hw,
	[CLKID_AMFC_DIV]	= &s6_amfc_div.hw,
	[CLKID_AMFC]	= &s6_amfc.hw,
	[CLKID_CSI2_ADAPT_MUX]	= &s6_csi2_adapt_mux.hw,
	[CLKID_CSI2_ADAPT_DIV]	= &s6_csi2_adapt_div.hw,
	[CLKID_CSI2_ADAPT]	= &s6_csi2_adapt.hw,
	[CLKID_MIPI_CSI_PHY_0_MUX]	= &s6_mipi_csi_phy_0_mux.hw,
	[CLKID_MIPI_CSI_PHY_0_DIV]	= &s6_mipi_csi_phy_0_div.hw,
	[CLKID_MIPI_CSI_PHY_0]	= &s6_mipi_csi_phy_0.hw,
	[CLKID_MIPI_CSI_PHY_1_MUX]	= &s6_mipi_csi_phy_1_mux.hw,
	[CLKID_MIPI_CSI_PHY_1_DIV]	= &s6_mipi_csi_phy_1_div.hw,
	[CLKID_MIPI_CSI_PHY_1]	= &s6_mipi_csi_phy_1.hw,
	[CLKID_MIPI_CSI_PHY]	= &s6_mipi_csi_phy.hw,
	[CLKID_MIPI_DSI_MEAS_MUX]	= &s6_mipi_dsi_meas_mux.hw,
	[CLKID_MIPI_DSI_MEAS_DIV]	= &s6_mipi_dsi_meas_div.hw,
	[CLKID_MIPI_DSI_MEAS]	= &s6_mipi_dsi_meas.hw,
	[CLKID_NNA_MUX]	= &s6_nna_mux.hw,
	[CLKID_NNA_DIV]	= &s6_nna_div.hw,
	[CLKID_NNA]	= &s6_nna.hw,
	[CLKID_VC9000E_AXI_MUX]	= &s6_vc9000e_axi_mux.hw,
	[CLKID_VC9000E_AXI_DIV]	= &s6_vc9000e_axi_div.hw,
	[CLKID_VC9000E_AXI]	= &s6_vc9000e_axi.hw,
	[CLKID_VC9000E_CORE_MUX]	= &s6_vc9000e_core_mux.hw,
	[CLKID_VC9000E_CORE_DIV]	= &s6_vc9000e_core_div.hw,
	[CLKID_VC9000E_CORE]	= &s6_vc9000e_core.hw,
	[CLKID_DSPA_0_MUX]	= &s6_dspa_0_mux.hw,
	[CLKID_DSPA_0_DIV]	= &s6_dspa_0_div.hw,
	[CLKID_DSPA_0]	= &s6_dspa_0.hw,
	[CLKID_DSPA_1_MUX]	= &s6_dspa_1_mux.hw,
	[CLKID_DSPA_1_DIV]	= &s6_dspa_1_div.hw,
	[CLKID_DSPA_1]	= &s6_dspa_1.hw,
	[CLKID_DSPA]	= &s6_dspa.hw,
	[CLKID_PCIE_TL_MUX]	= &s6_pcie_tl_mux.hw,
	[CLKID_PCIE_TL_DIV]	= &s6_pcie_tl_div.hw,
	[CLKID_PCIE_TL]	= &s6_pcie_tl.hw,
	[CLKID_USB_250M_MUX]	= &s6_usb_250m_mux.hw,
	[CLKID_USB_250M_DIV]	= &s6_usb_250m_div.hw,
	[CLKID_USB_250M]	= &s6_usb_250m.hw,
	[CLKID_GEN_MUX]	= &s6_gen_mux.hw,
	[CLKID_GEN_DIV]	= &s6_gen_div.hw,
	[CLKID_GEN]	= &s6_gen.hw,
	[CLKID_SYS_AM_AXI]	= &s6_sys_am_axi.hw,
	[CLKID_SYS_DOS]	= &s6_sys_dos.hw,
	[CLKID_SYS_VC9000E]	= &s6_sys_vc9000e.hw,
	[CLKID_SYS_MIPI_DSI]	= &s6_sys_mipi_dsi.hw,
	[CLKID_SYS_ETH_PHY]	= &s6_sys_eth_phy.hw,
	[CLKID_SYS_AMFC]	= &s6_sys_amfc.hw,
	[CLKID_SYS_MALI]	= &s6_sys_mali.hw,
	[CLKID_SYS_NNA]	= &s6_sys_nna.hw,
	[CLKID_SYS_ETH_MAC]	= &s6_sys_eth_mac.hw,
	[CLKID_SYS_AOCPU]	= &s6_sys_aocpu.hw,
	[CLKID_SYS_AUCPU]	= &s6_sys_aucpu.hw,
	[CLKID_SYS_CEC]	= &s6_sys_cec.hw,
	[CLKID_SYS_MIPI_DSI_PHY]	= &s6_sys_mipi_dsi_phy.hw,
	[CLKID_SYS_SD_EMMC_A]	= &s6_sys_sd_emmc_a.hw,
	[CLKID_SYS_SD_EMMC_B]	= &s6_sys_sd_emmc_b.hw,
	[CLKID_SYS_SD_EMMC_C]	= &s6_sys_sd_emmc_c.hw,
	[CLKID_SYS_SMARTCARD]	= &s6_sys_smartcard.hw,
	[CLKID_SYS_ACODEC]	= &s6_sys_acodec.hw,
	[CLKID_SYS_MSR_CLK]	= &s6_sys_msr_clk.hw,
	[CLKID_SYS_IR_CTRL]	= &s6_sys_ir_ctrl.hw,
	[CLKID_SYS_AUDIO]	= &s6_sys_audio.hw,
	[CLKID_SYS_ETH]	= &s6_sys_eth.hw,
	[CLKID_SYS_UART_A]	= &s6_sys_uart_a.hw,
	[CLKID_SYS_UART_B]	= &s6_sys_uart_b.hw,
	[CLKID_SYS_UART_C]	= &s6_sys_uart_c.hw,
	[CLKID_SYS_UART_D]	= &s6_sys_uart_d.hw,
	[CLKID_SYS_UART_E]	= &s6_sys_uart_e.hw,
	[CLKID_SYS_TS_CORE]	= &s6_sys_ts_core.hw,
	[CLKID_SYS_TS_PLL]	= &s6_sys_ts_pll.hw,
	[CLKID_SYS_CSI_DIG_CLKIN]	= &s6_sys_csi_dig_clkin.hw,
	[CLKID_SYS_GE2D]	= &s6_sys_ge2d.hw,
	[CLKID_SYS_SPICC0]	= &s6_sys_spicc0.hw,
	[CLKID_SYS_USB3DRD]	= &s6_sys_usb3drd.hw,
	[CLKID_SYS_USB2DRD]	= &s6_sys_usb2drd.hw,
	[CLKID_SYS_PCIE_PHY]	= &s6_sys_pcie_phy.hw,
	[CLKID_SYS_PCIE_MAC]	= &s6_sys_pcie_mac.hw,
	[CLKID_SYS_I2C_M_A]	= &s6_sys_i2c_m_a.hw,
	[CLKID_SYS_I2C_M_B]	= &s6_sys_i2c_m_b.hw,
	[CLKID_SYS_I2C_M_C]	= &s6_sys_i2c_m_c.hw,
	[CLKID_SYS_I2C_M_D]	= &s6_sys_i2c_m_d.hw,
	[CLKID_SYS_I2C_M_E]	= &s6_sys_i2c_m_e.hw,
	[CLKID_SYS_I2C_M_F]	= &s6_sys_i2c_m_f.hw,
	[CLKID_SYS_HDMITX_APB]	= &s6_sys_hdmitx_apb.hw,
	[CLKID_SYS_I2C_S_A]	= &s6_sys_i2c_s_a.hw,
	[CLKID_SYS_HDMI20_AES]	= &s6_sys_hdmi20_aes.hw,
	[CLKID_SYS_MMC_APB]	= &s6_sys_mmc_apb.hw,
	[CLKID_SYS_CSI2_HOST]	= &s6_sys_csi2_host.hw,
	[CLKID_SYS_CSI2_ADAPT]	= &s6_sys_csi2_adapt.hw,
	[CLKID_SYS_CPU_APB]	= &s6_sys_cpu_apb.hw,
	[CLKID_SYS_DSPA]	= &s6_sys_dspa.hw,
	[CLKID_SYS_VPU_INTR]	= &s6_sys_vpu_intr.hw,
	[CLKID_SYS_CSI2_PHY0]	= &s6_sys_csi2_phy0.hw,
	[CLKID_SYS_SAR_ADC]	= &s6_sys_sar_adc.hw,
	[CLKID_SYS_PWM_J]	= &s6_sys_pwm_j.hw,
	[CLKID_SYS_GIC]	= &s6_sys_gic.hw,
	[CLKID_SYS_PWM_I]	= &s6_sys_pwm_i.hw,
	[CLKID_SYS_PWM_H]	= &s6_sys_pwm_h.hw,
	[CLKID_SYS_PWM_G]	= &s6_sys_pwm_g.hw,
	[CLKID_SYS_PWM_F]	= &s6_sys_pwm_f.hw,
	[CLKID_SYS_PWM_E]	= &s6_sys_pwm_e.hw,
	[CLKID_SYS_PWM_D]	= &s6_sys_pwm_d.hw,
	[CLKID_SYS_PWM_C]	= &s6_sys_pwm_c.hw,
	[CLKID_SYS_PWM_B]	= &s6_sys_pwm_b.hw,
	[CLKID_SYS_PWM_A]	= &s6_sys_pwm_a.hw,
	[CLKID_AXI_AO_NIC]	= &s6_axi_ao_nic.hw,
	[CLKID_AXI_SRAM]	= &s6_axi_sram.hw,
	[CLKID_AXI_DEV0_MMC]	= &s6_axi_dev0_mmc.hw,
	[CLKID_AXI_CPU_SRAM]	= &s6_axi_cpu_sram.hw,
};

static const struct meson_clkc_data s6_peripherals_clkc_data = {
	.hw_clks = {
		.hws = s6_peripherals_hw_clks,
		.num = ARRAY_SIZE(s6_peripherals_hw_clks),
	},
};

static const struct of_device_id s6_peripherals_clkc_match_table[] = {
	{
		.compatible = "amlogic,s6-peripherals-clkc",
		.data = &s6_peripherals_clkc_data,
	},
	{}
};
MODULE_DEVICE_TABLE(of, s6_peripherals_clkc_match_table);

static struct platform_driver s6_peripherals_clkc_driver = {
	.probe		= meson_clkc_mmio_probe,
	.driver		= {
		.name	= "s6-peripherals-clkc",
		.of_match_table = s6_peripherals_clkc_match_table,
	},
};
module_platform_driver(s6_peripherals_clkc_driver);

MODULE_DESCRIPTION("Amlogic S6 Peripherals Clock Controller driver");
MODULE_AUTHOR("Amlogic, Inc.");
MODULE_LICENSE("GPL");
MODULE_IMPORT_NS("CLK_MESON");

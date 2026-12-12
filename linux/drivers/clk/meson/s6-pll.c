// SPDX-License-Identifier: (GPL-2.0-only OR MIT)
/*
 * Amlogic S6 PLL Clock Controller Driver
 *
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include "clk-pll.h"
#include "clk-regmap.h"
#include "meson-clkc-utils.h"
#include <dt-bindings/clock/amlogic,s6-pll-clkc.h>

#define ANACTRL_FIXPLL_CTRL1			0x044
#define ANACTRL_GP0PLL_CTRL0			0x080
#define ANACTRL_GP0PLL_CTRL1			0x084
#define ANACTRL_GP0PLL_CTRL2			0x088
#define ANACTRL_GP0PLL_CTRL3			0x08c
#define ANACTRL_GP0PLL_CTRL4			0x090
#define ANACTRL_HIFI0PLL_CTRL0			0x100
#define ANACTRL_HIFI0PLL_CTRL1			0x104
#define ANACTRL_HIFI0PLL_CTRL2			0x108
#define ANACTRL_HIFI0PLL_CTRL3			0x10c
#define ANACTRL_HIFI0PLL_CTRL4			0x110
#define ANACTRL_HIFI1PLL_CTRL0			0x114
#define ANACTRL_HIFI1PLL_CTRL1			0x118
#define ANACTRL_HIFI1PLL_CTRL2			0x11c
#define ANACTRL_HIFI1PLL_CTRL3			0x120
#define ANACTRL_HIFI1PLL_CTRL4			0x124
#define ANACTRL_CSIPLL_CTRL0			0x260
#define ANACTRL_CSIPLL_CTRL1			0x264
#define ANACTRL_CSIPLL_CTRL2			0x268
#define ANACTRL_CSIPLL_CTRL3			0x26c

/*
 * The S6 PLLs use a power of two N divider, a multiplier given in half
 * steps (the input is halved), and active low resets. The PLL output
 * divider (OD) is a power of two divider modeled as a separate clock.
 */
#define S6_PLL_DCO_FLAGS	(CLK_MESON_PLL_POWER_OF_TWO |	\
				 CLK_MESON_PLL_FIXED_EN0P5 |	\
				 CLK_MESON_PLL_RSTN |		\
				 CLK_MESON_PLL_L_RSTN)

/* GP0 PLL */
static const struct pll_params_table s6_gp0_pll_table[] = {
	PLL_PARAMS(192, 0), /* DCO = 2304M */
	{ /* sentinel */ }
};

static const struct reg_sequence s6_gp0_pll_init_regs[] = {
	{ .reg = ANACTRL_GP0PLL_CTRL0, .def = 0x01010000 },
	{ .reg = ANACTRL_GP0PLL_CTRL1, .def = 0x11480000 },
	{ .reg = ANACTRL_GP0PLL_CTRL2, .def = 0x1215b010 },
	{ .reg = ANACTRL_GP0PLL_CTRL3, .def = 0x20008010 },
	{ .reg = ANACTRL_GP0PLL_CTRL4, .def = 0x00001000 }
};

static struct clk_regmap s6_gp0_pll_dco = {
	.data = &(struct meson_clk_pll_data){
		.en = {
			.reg_off = ANACTRL_GP0PLL_CTRL0,
			.shift   = 28,
			.width   = 1,
		},
		.m = {
			.reg_off = ANACTRL_GP0PLL_CTRL0,
			.shift   = 0,
			.width   = 9,
		},
		.n = {
			.reg_off = ANACTRL_GP0PLL_CTRL0,
			.shift   = 12,
			.width   = 3,
		},
		.frac = {
			.reg_off = ANACTRL_GP0PLL_CTRL1,
			.shift   = 0,
			.width   = 19,
		},
		.l = {
			.reg_off = ANACTRL_GP0PLL_CTRL0,
			.shift   = 31,
			.width   = 1,
		},
		.rst = {
			.reg_off = ANACTRL_GP0PLL_CTRL0,
			.shift   = 29,
			.width   = 1,
		},
		.l_rst = {
			.reg_off = ANACTRL_GP0PLL_CTRL3,
			.shift   = 29,
			.width   = 1,
		},
		.table = s6_gp0_pll_table,
		.init_regs = s6_gp0_pll_init_regs,
		.init_count = ARRAY_SIZE(s6_gp0_pll_init_regs),
		.flags = S6_PLL_DCO_FLAGS | CLK_MESON_PLL_NOINIT_ENABLED,
	},
	.hw.init = &(struct clk_init_data){
		.name = "gp0_pll_dco",
		.ops = &meson_clk_pll_ops,
		.parent_data = &(const struct clk_parent_data) {
			.fw_name = "gp0_pll_src",
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_gp0_pll = {
	.data = &(struct clk_regmap_div_data){
		.offset = ANACTRL_GP0PLL_CTRL0,
		.shift = 20,
		.width = 3,
		.flags = CLK_DIVIDER_POWER_OF_TWO,
	},
	.hw.init = &(struct clk_init_data){
		.name = "gp0_pll",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_gp0_pll_dco.hw
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

/* HIFI and HIFI1 PLLs */
static const struct pll_params_table s6_hifi_pll_table[] = {
	PLL_PARAMS(150, 0), /* DCO = 1800M */
	PLL_PARAMS(163, 0), /* DCO = 1956M */
	{ /* sentinel */ }
};

#define S6_HIFI_PLL(_name, _pfx, _flags)					\
static const struct reg_sequence s6_##_name##_init_regs[] = {		\
	{ .reg = ANACTRL_##_pfx##_CTRL0, .def = 0x01010000 },		\
	{ .reg = ANACTRL_##_pfx##_CTRL1, .def = 0x11480000 },		\
	{ .reg = ANACTRL_##_pfx##_CTRL2, .def = 0x121db010 },		\
	{ .reg = ANACTRL_##_pfx##_CTRL3, .def = 0x20008010 },		\
	{ .reg = ANACTRL_##_pfx##_CTRL4, .def = 0x00001000 }		\
};									\
									\
static struct clk_regmap s6_##_name##_dco = {				\
	.data = &(struct meson_clk_pll_data){				\
		.en = {							\
			.reg_off = ANACTRL_##_pfx##_CTRL0,		\
			.shift   = 28,					\
			.width   = 1,					\
		},							\
		.m = {							\
			.reg_off = ANACTRL_##_pfx##_CTRL0,		\
			.shift   = 0,					\
			.width   = 9,					\
		},							\
		.n = {							\
			.reg_off = ANACTRL_##_pfx##_CTRL0,		\
			.shift   = 12,					\
			.width   = 3,					\
		},							\
		.frac = {						\
			.reg_off = ANACTRL_##_pfx##_CTRL1,		\
			.shift   = 0,					\
			.width   = 19,					\
		},							\
		.l = {							\
			.reg_off = ANACTRL_##_pfx##_CTRL0,		\
			.shift   = 31,					\
			.width   = 1,					\
		},							\
		.rst = {						\
			.reg_off = ANACTRL_##_pfx##_CTRL0,		\
			.shift   = 29,					\
			.width   = 1,					\
		},							\
		.l_rst = {						\
			.reg_off = ANACTRL_##_pfx##_CTRL3,		\
			.shift   = 29,					\
			.width   = 1,					\
		},							\
		.frac_max = 100000,					\
		.table = s6_hifi_pll_table,				\
		.init_regs = s6_##_name##_init_regs,			\
		.init_count = ARRAY_SIZE(s6_##_name##_init_regs),	\
		.flags = S6_PLL_DCO_FLAGS | CLK_MESON_PLL_ROUND_CLOSEST |	\
			 (_flags),					\
	},								\
	.hw.init = &(struct clk_init_data){				\
		.name = #_name "_dco",					\
		.ops = &meson_clk_pll_ops,				\
		.parent_data = &(const struct clk_parent_data) {	\
			.fw_name = #_name "_src",			\
		},							\
		.num_parents = 1,					\
	},								\
};									\
									\
static struct clk_regmap s6_##_name = {					\
	.data = &(struct clk_regmap_div_data){				\
		.offset = ANACTRL_##_pfx##_CTRL0,			\
		.shift = 20,						\
		.width = 3,						\
		.flags = CLK_DIVIDER_POWER_OF_TWO,			\
	},								\
	.hw.init = &(struct clk_init_data){				\
		.name = #_name,						\
		.ops = &clk_regmap_divider_ops,				\
		.parent_hws = (const struct clk_hw *[]) {		\
			&s6_##_name##_dco.hw				\
		},							\
		.num_parents = 1,					\
		.flags = CLK_SET_RATE_PARENT,				\
	},								\
}

S6_HIFI_PLL(hifi_pll, HIFI0PLL, CLK_MESON_PLL_NOINIT_ENABLED);
S6_HIFI_PLL(hifi1_pll, HIFI1PLL, 0);

/* MCLK PLL, built on the CSI PLL registers */
static const struct pll_params_table s6_mclk_pll_table[] = {
	PLL_PARAMS(198, 0), /* DCO = 2376M */
	PLL_PARAMS(200, 0), /* DCO = 2400M */
	{ /* sentinel */ }
};

static const struct reg_sequence s6_mclk_pll_init_regs[] = {
	{ .reg = ANACTRL_CSIPLL_CTRL1, .def = 0x20627000 },
	{ .reg = ANACTRL_CSIPLL_CTRL2, .def = 0x60000201 },
	{ .reg = ANACTRL_CSIPLL_CTRL3, .def = 0x03180260 }
};

static struct clk_regmap s6_mclk_pll_dco = {
	.data = &(struct meson_clk_pll_data){
		.en = {
			.reg_off = ANACTRL_CSIPLL_CTRL0,
			.shift   = 28,
			.width   = 1,
		},
		.m = {
			.reg_off = ANACTRL_CSIPLL_CTRL0,
			.shift   = 0,
			.width   = 8,
		},
		.n = {
			.reg_off = ANACTRL_CSIPLL_CTRL0,
			.shift   = 16,
			.width   = 3,
		},
		.l = {
			.reg_off = ANACTRL_CSIPLL_CTRL0,
			.shift   = 31,
			.width   = 1,
		},
		.rst = {
			.reg_off = ANACTRL_CSIPLL_CTRL0,
			.shift   = 29,
			.width   = 1,
		},
		.l_rst = {
			.reg_off = ANACTRL_CSIPLL_CTRL1,
			.shift   = 29,
			.width   = 1,
		},
		.table = s6_mclk_pll_table,
		.init_regs = s6_mclk_pll_init_regs,
		.init_count = ARRAY_SIZE(s6_mclk_pll_init_regs),
		.flags = S6_PLL_DCO_FLAGS,
	},
	.hw.init = &(struct clk_init_data){
		.name = "mclk_pll_dco",
		.ops = &meson_clk_pll_ops,
		.parent_data = &(const struct clk_parent_data) {
			.fw_name = "mclk_pll_src",
		},
		.num_parents = 1,
	},
};

static struct clk_regmap s6_mclk_pll = {
	.data = &(struct clk_regmap_div_data){
		.offset = ANACTRL_CSIPLL_CTRL1,
		.shift = 0,
		.width = 3,
		.flags = CLK_DIVIDER_POWER_OF_TWO,
	},
	.hw.init = &(struct clk_init_data){
		.name = "mclk_pll",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mclk_pll_dco.hw
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_mclk_pll_clk = {
	.data = &(struct clk_regmap_div_data){
		.offset = ANACTRL_CSIPLL_CTRL1,
		.shift = 3,
		.width = 5,
		.flags = CLK_DIVIDER_MAX_AT_ZERO,
	},
	.hw.init = &(struct clk_init_data){
		.name = "mclk_pll_clk",
		.ops = &clk_regmap_divider_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mclk_pll.hw
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_mclk0_div = {
	.data = &(struct clk_regmap_gate_data){
		.offset = ANACTRL_CSIPLL_CTRL3,
		.bit_idx = 10,
	},
	.hw.init = &(struct clk_init_data){
		.name = "mclk0_div",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mclk_pll_clk.hw
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_fixed_factor s6_mclk0_div2 = {
	.mult = 1,
	.div = 2,
	.hw.init = &(struct clk_init_data){
		.name = "mclk0_div2",
		.ops = &clk_fixed_factor_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mclk0_div.hw
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

static struct clk_regmap s6_mclk0 = {
	.data = &(struct clk_regmap_gate_data){
		.offset = ANACTRL_CSIPLL_CTRL3,
		.bit_idx = 11,
	},
	.hw.init = &(struct clk_init_data){
		.name = "mclk0",
		.ops = &clk_regmap_gate_ops,
		.parent_hws = (const struct clk_hw *[]) {
			&s6_mclk0_div2.hw
		},
		.num_parents = 1,
		.flags = CLK_SET_RATE_PARENT,
	},
};

/*
 * The fixed PLL is owned by the firmware and reached through SCMI, the
 * dividers and gates below are only handed out for the consumers. The
 * gates are initialized by the firmware as well and must not be changed.
 */
static const struct clk_parent_data s6_fixed_pll_pdata = { .fw_name = "fixed_pll" };

#define S6_FCLK_DIV(_name, _m, _d, _bit)				\
static struct clk_fixed_factor s6_##_name##_div = {			\
	.mult = (_m),						\
	.div = (_d),							\
	.hw.init = &(struct clk_init_data) {				\
		.name = #_name "_div",					\
		.ops = &clk_fixed_factor_ops,				\
		.parent_data = &s6_fixed_pll_pdata,			\
		.num_parents = 1,					\
	},								\
};									\
									\
static struct clk_regmap s6_##_name = {					\
	.data = &(struct clk_regmap_gate_data) {			\
		.offset = ANACTRL_FIXPLL_CTRL1,				\
		.bit_idx = (_bit),					\
	},								\
	.hw.init = &(struct clk_init_data) {				\
		.name = #_name,						\
		.ops = &clk_regmap_gate_ro_ops,				\
		.parent_hws = (const struct clk_hw *[]) {		\
			&s6_##_name##_div.hw				\
		},							\
		.num_parents = 1,					\
	},								\
}

S6_FCLK_DIV(fclk50m, 1, 40, 4);
S6_FCLK_DIV(fclk_div2, 1, 2, 20);
S6_FCLK_DIV(fclk_div2p5, 2, 5, 8);
S6_FCLK_DIV(fclk_div3, 1, 3, 16);
S6_FCLK_DIV(fclk_div4, 1, 4, 17);
S6_FCLK_DIV(fclk_div5, 1, 5, 18);
S6_FCLK_DIV(fclk_div7, 1, 7, 19);

/* Array of all clocks provided by this provider */
static struct clk_hw *s6_pll_hw_clks[] = {
	[CLKID_GP0_PLL_DCO]	= &s6_gp0_pll_dco.hw,
	[CLKID_GP0_PLL]		= &s6_gp0_pll.hw,
	[CLKID_HIFI_PLL_DCO]	= &s6_hifi_pll_dco.hw,
	[CLKID_HIFI_PLL]	= &s6_hifi_pll.hw,
	[CLKID_HIFI1_PLL_DCO]	= &s6_hifi1_pll_dco.hw,
	[CLKID_HIFI1_PLL]	= &s6_hifi1_pll.hw,
	[CLKID_MCLK_PLL_DCO]	= &s6_mclk_pll_dco.hw,
	[CLKID_MCLK_PLL]	= &s6_mclk_pll.hw,
	[CLKID_MCLK_PLL_CLK]	= &s6_mclk_pll_clk.hw,
	[CLKID_MCLK0_DIV]	= &s6_mclk0_div.hw,
	[CLKID_MCLK0_DIV2]	= &s6_mclk0_div2.hw,
	[CLKID_MCLK0]		= &s6_mclk0.hw,
	[CLKID_FCLK50M_DIV]	= &s6_fclk50m_div.hw,
	[CLKID_FCLK50M]		= &s6_fclk50m.hw,
	[CLKID_FCLK_DIV2_DIV]	= &s6_fclk_div2_div.hw,
	[CLKID_FCLK_DIV2]	= &s6_fclk_div2.hw,
	[CLKID_FCLK_DIV2P5_DIV]	= &s6_fclk_div2p5_div.hw,
	[CLKID_FCLK_DIV2P5]	= &s6_fclk_div2p5.hw,
	[CLKID_FCLK_DIV3_DIV]	= &s6_fclk_div3_div.hw,
	[CLKID_FCLK_DIV3]	= &s6_fclk_div3.hw,
	[CLKID_FCLK_DIV4_DIV]	= &s6_fclk_div4_div.hw,
	[CLKID_FCLK_DIV4]	= &s6_fclk_div4.hw,
	[CLKID_FCLK_DIV5_DIV]	= &s6_fclk_div5_div.hw,
	[CLKID_FCLK_DIV5]	= &s6_fclk_div5.hw,
	[CLKID_FCLK_DIV7_DIV]	= &s6_fclk_div7_div.hw,
	[CLKID_FCLK_DIV7]	= &s6_fclk_div7.hw,
};

static const struct meson_clkc_data s6_pll_clkc_data = {
	.hw_clks = {
		.hws = s6_pll_hw_clks,
		.num = ARRAY_SIZE(s6_pll_hw_clks),
	},
};

static const struct of_device_id s6_pll_clkc_match_table[] = {
	{
		.compatible = "amlogic,s6-pll-clkc",
		.data = &s6_pll_clkc_data,
	},
	{}
};
MODULE_DEVICE_TABLE(of, s6_pll_clkc_match_table);

static struct platform_driver s6_pll_clkc_driver = {
	.probe		= meson_clkc_mmio_probe,
	.driver		= {
		.name	= "s6-pll-clkc",
		.of_match_table = s6_pll_clkc_match_table,
	},
};
module_platform_driver(s6_pll_clkc_driver);

MODULE_DESCRIPTION("Amlogic S6 PLL Clock Controller driver");
MODULE_AUTHOR("Amlogic, Inc.");
MODULE_LICENSE("GPL");
MODULE_IMPORT_NS("CLK_MESON");

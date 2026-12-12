// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2025
 */

 #include <linux/clk.h>
 #include <linux/clk-provider.h>
 #include <linux/io.h>
 #include <linux/iopoll.h>
 #include <linux/module.h>
 #include <linux/platform_device.h>
 
 #include "ccu_common.h"
 #include "ccu_reset.h"
 
 #include "ccu_div.h"
 #include "ccu_gate.h"
 #include "ccu_mp.h"
 #include "ccu_mult.h"
 #include "ccu_nk.h"
 #include "ccu_nkm.h"
 #include "ccu_nkmp.h"
 #include "ccu_nm.h"

#include "ccu-sun55i-a523-cpu.h"

#define SUN55I_A523_PLL_SSC_OFFSET   0x50

#define SUN55I_A523_PLL_CPUL_REG	0x004
static struct ccu_nkmp pll_cpul_clk = {
	.enable		= BIT(27),
	.lock		= BIT(28),
	.n		= _SUNXI_CCU_MULT_OFFSET_MIN_MAX(8, 8, 0, 20, 108), /* form shc */
	.p		= _SUNXI_CCU_DIV(16, 2), /* P in CPUL reg */
	.p_reg		= 0x0060,
	.common		= {
		.reg		= 0x0004,
		.features	= CCU_FEATURE_CLEAR_MOD | CCU_FEATURE_CLAC_CACHED,
		.hw.init	= CLK_HW_INIT("pll-cpul", "osc24M",
				&ccu_nkmp_ops,
				CLK_GET_RATE_NOCACHE | CLK_IS_CRITICAL \
				| CLK_SET_RATE_UNGATE),
	},
};

#define SUN55I_A523_PLL_CPUB_REG	0x00c
static struct ccu_nkmp pll_cpub_clk = {
	.enable		= BIT(27),
	.lock		= BIT(28),
	.n		= _SUNXI_CCU_MULT_OFFSET_MIN_MAX(8, 8, 0, 20, 108),
	.p		= _SUNXI_CCU_DIV(16, 2), /* P in CPUB reg */
	.p_reg		= 0x0064,
	.common		= {
		.reg		= 0x000c,
		.features	= CCU_FEATURE_CLEAR_MOD | CCU_FEATURE_CLAC_CACHED,
		.hw.init	= CLK_HW_INIT("pll-cpub", "osc24M",
				&ccu_nkmp_ops,
				CLK_GET_RATE_NOCACHE | CLK_IS_CRITICAL \
				| CLK_SET_RATE_UNGATE),
	},
};

#define SUN55I_A523_CPUL_REG	0x0060
#define SUN55I_A523_CPUB_REG	0x0064
static const char * const cpul_parents[] = { "osc24M", "osc32k", "iosc", "pll-cpul", "pll-periph0-600M" };

static SUNXI_CCU_MUX(cpul_clk, "cpul", cpul_parents,
		     0x0060, 24, 3, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL);

static const char * const cpub_parents[] = { "osc24M", "osc32k", "iosc", "pll-cpub", "pll-periph0-600M" };

static SUNXI_CCU_MUX(cpub_clk, "cpub", cpub_parents,
		     0x0064, 24, 3, CLK_SET_RATE_PARENT | CLK_IS_CRITICAL);

static struct ccu_common *sun55i_a523_ccu_cpu_clks[] = {
	&pll_cpul_clk.common,
	&pll_cpub_clk.common,
	&cpul_clk.common,
	&cpub_clk.common,
};

static struct clk_hw_onecell_data sun55i_a523_ccu_cpu_hw_clks = {
	.hws	= {
		[CLK_CPUL]		= &pll_cpul_clk.common.hw,
		[CLK_CPUB]		= &pll_cpub_clk.common.hw,
		[CLK_PLL_CPUL]		= &cpul_clk.common.hw,
		[CLK_PLL_CPUB]		= &cpub_clk.common.hw,
	},
	.num = CLK_CPU_MAX_NO,
};

static const struct sunxi_ccu_desc sun55i_a523_ccu_cpu_desc = {
	.ccu_clks	= sun55i_a523_ccu_cpu_clks,
	.num_ccu_clks	= ARRAY_SIZE(sun55i_a523_ccu_cpu_clks),
	.hw_clks	= &sun55i_a523_ccu_cpu_hw_clks,
	.resets		= NULL,
	.num_resets	= 0,
};

static const u32 pll_regs[] = {
	SUN55I_A523_PLL_CPUL_REG,
	SUN55I_A523_PLL_CPUB_REG,
};

static int cpupll_notifier_cb(struct notifier_block *nb,
	unsigned long event, void *data)
{
	struct ccu_pll_nb *pll = to_ccu_pll_nb(nb);
	int ret = 0;

	if (event == PRE_RATE_CHANGE) {
		/* Enable ssc function */
		set_reg(pll->common->base + pll->common->reg + SUN55I_A523_PLL_SSC_OFFSET, 1, 1, pll->enable);
	} else if (event == POST_RATE_CHANGE) {
		/* Disable ssc function */
		set_reg(pll->common->base + pll->common->reg + SUN55I_A523_PLL_SSC_OFFSET, 0, 1, pll->enable);
	}

	ccu_helper_wait_for_clear(pll->common, BIT(26));

	return notifier_from_errno(ret);
}

static struct ccu_pll_nb sun55i_a523_pll_cpul_nb = {
	.common = &pll_cpul_clk.common,
	.enable = BIT(31), /* switch ssc mode */
	.clk_nb = {
		.notifier_call = cpupll_notifier_cb,
	},
};

static struct ccu_pll_nb sun55i_a523_pll_cpub_nb = {
	.common = &pll_cpub_clk.common,
	.enable = BIT(31),
	.clk_nb = {
		.notifier_call = cpupll_notifier_cb,
	},
};

static void ccupll_helper_wait_for_lock(void __iomem *addr, u32 lock)
{
	u32 reg;

	WARN_ON(readl_relaxed_poll_timeout(addr, reg, reg & lock, 100, 70000));
}

static void cpupll_helper_wait_for_clear(void __iomem *addr, u32 clear)
{
	u32 reg;

	reg = readl(addr);
	writel(reg | clear, addr);

	WARN_ON(readl_relaxed_poll_timeout_atomic(addr, reg, !(reg & clear), 100, 10000));
}

static inline unsigned int calc_pll_ssc(unsigned int step, unsigned int scale,
	unsigned int ssc)
{
	return (unsigned int)(((1 << 17) * ssc) - (scale * (1 << step))) / scale;
}

static int sun55i_a523_ccu_cpu_probe(struct platform_device *pdev)
{
	void __iomem *reg;
	u32 val;
	int ret, i;
	unsigned int step = 0x9, scale = 0xa, ssc = 0x1;

	reg = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(reg))
		return PTR_ERR(reg);

	for (i = 0; i < ARRAY_SIZE(pll_regs); i++) {
		val = readl(reg + pll_regs[i]);
		val |= BIT(27) | BIT(29) | BIT(30) | BIT(31);
		set_reg(reg + pll_regs[i], val, 32, 0);
		cpupll_helper_wait_for_clear(reg + pll_regs[i], BIT(26));
		ccupll_helper_wait_for_lock(reg + pll_regs[i], BIT(28));

		val = 0;
		ssc = calc_pll_ssc(step, scale, ssc);
		val = (ssc << 12 | step << 0);
		set_reg(reg + pll_regs[i] + SUN55I_A523_PLL_SSC_OFFSET, val, 29, 0);
		cpupll_helper_wait_for_clear(reg + pll_regs[i], BIT(26));
	}

	set_reg(reg + SUN55I_A523_CPUL_REG, 0x3, 3, 24);
	set_reg(reg + SUN55I_A523_CPUB_REG, 0x3, 3, 24);

	ret = devm_sunxi_ccu_probe(&pdev->dev, reg, &sun55i_a523_ccu_cpu_desc);
	if (ret)
		return ret;

	/* Re-lock the CPU PLL after any rate changes */
	ccu_pll_notifier_register(&sun55i_a523_pll_cpul_nb);
	ccu_pll_notifier_register(&sun55i_a523_pll_cpub_nb);

	return 0;
}

static const struct of_device_id sun55i_a523_ccu_cpu_ids[] = {
	{ .compatible = "allwinner,sun55i-a523-ccu-cpu" },
	{ }
};
MODULE_DEVICE_TABLE(of, sun55i_a523_ccu_cpu_ids);

static struct platform_driver sun55i_a523_ccu_cpu_driver = {
	.probe	= sun55i_a523_ccu_cpu_probe,
	.driver	= {
		.name	= "sun55i-a523-ccu-cpu",
		.of_match_table	= sun55i_a523_ccu_cpu_ids,
	},
};
module_platform_driver(sun55i_a523_ccu_cpu_driver);

MODULE_IMPORT_NS("SUNXI_CCU");
MODULE_DESCRIPTION("Support for the Allwinner A523 CPU CCU");
MODULE_LICENSE("GPL");

// SPDX-License-Identifier: GPL-2.0
/*
 * Amlogic S6 and S7 USB2 and USB3 PHY driver
 *
 * The S6 has two USB controllers (CRG DRD, "U2DRD" and "U3DRD"), each of them
 * with its own USB2 PHY, and a USB3 PHY next to the second one. The PHYs
 * are programmed with sequences derived from the vendor BSP.
 *
 * The S7 has the same two CRG controllers with USB2 PHYs only. Its USB2 PHY
 * has a different PLL (programmed with two setting words) and a different
 * squelch/disconnect tuning.
 *
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <linux/bitfield.h>
#include <linux/bits.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/reset.h>

/* USB2 PHY "ctrl" registers (reg index 0) */
#define U2P_R0				0x0
#define  U2P_R0_HOST_DEVICE		BIT(0)
#define  U2P_R0_POR			BIT(3)
#define  U2P_R0_IDPULLUP0		BIT(4)
#define U2P_R1				0x4
#define  U2P_R1_PHY_RDY			BIT(0)

/* USB2 PHY "cfg" registers (reg index 1) */
#define U2_CFG_DISC_SQUELCH		0x0c
#define  U2_CFG_DISC_SQUELCH_VAL	0x39
#define U2_CFG_TRIM			0x10
#define  U2_CFG_TRIM_MASK		GENMASK(11, 0)
#define U2_CFG_MISC			0x38
#define  U2_CFG_MISC_REG_CFG_DIS	BIT(27)
#define U2_CFG_PLL			0x40
#define  U2_PLL_DONE			BIT(31)
#define  U2_PLL_MPLL_EN_CTRL		BIT(27)
#define  U2_PLL_BIAS_EN			BIT(26)
#define  U2_PLL_RSTN			BIT(25)
#define  U2_PLL_LOCK_EN			BIT(24)
#define  U2_PLL_DEFAULT			0x549540
#define U2_CFG_EDGEDRV			0x50
#define  U2_EDGEDRV_VAL			0x7e18
#define U2_CFG_OTG			0x54

/* S7 USB2 PLL (cfg 0x40/0x44) */
#define S7_U2_CFG_PLL0			0x40
#define  S7_U2_PLL0_LOCKED		BIT(31)
#define  S7_U2_PLL0_LK_RST		BIT(28)
#define  S7_U2_PLL0_EN			BIT(11)
#define  S7_U2_PLL0_MPLL_EN_CTRL	BIT(1)
#define  S7_U2_PLL0_RST			BIT(0)
#define  S7_U2_PLL0_DEFAULT		0x244a0030
#define S7_U2_CFG_PLL1			0x44
#define  S7_U2_PLL1_DEFAULT		0x03200022
#define  S7_U2_CFG_DISC_SQUELCH_VAL	0x07
#define  U2_OTG_ACA_EN			BIT(2)

/* USB2 PHY efuse trim shadow register (reg index 2) */
#define U2_TRIM_EN			BIT(12)
#define U2_TRIM_VAL			GENMASK(11, 8)
#define U2_TRIM_MAX			12
#define U2_TRIM_DEFAULT			7

/* USB3 PHY "ctrl" registers (reg index 0) */
#define U3_CTRL_AFE0			0x04
#define U3_CTRL_RX_CAL			0x10
#define U3_CTRL_CFG_RXLDO		0x20
#define U3_CTRL_CFG_IGEN		0x28
#define U3_CTRL_PLL_CFG0		0x2c
#define U3_CTRL_PLL_CFG1		0x30
#define U3_CTRL_PLL_CFG2		0x34
#define U3_CTRL_PLL_CFG3		0x38
#define U3_CTRL_PLL_CFG4		0x3c
#define U3_CTRL_PLL_CFG5		0x40
#define U3_CTRL_PLL_CFG6		0x44
#define  U3_PLL0_BIAS_EN		BIT(9)
#define  U3_PLL0_RSTN			BIT(10)
#define  U3_PLL0_LOCK_EN		BIT(11)
#define  U3_PLL_HCSL_LDO_EN_TM		BIT(16)
#define  U3_PLL_HCSL_DREN0_TM		BIT(17)
#define  U3_PLL1_BIAS_EN		BIT(20)
#define  U3_PLL1_RSTN			BIT(21)
#define  U3_PLL1_RSTN_LOCK		BIT(22)
#define  U3_PLL1_LOCK_START		BIT(23)
#define U3_CTRL_PLL_SW			0x50
#define  U3_PLL_SW_EN			GENMASK(31, 25)
#define U3_CTRL_TRAIN_TIMER		0x9c
#define U3_CTRL_TX_CAL0			0xcc
#define U3_CTRL_TX_CAL1			0xf0
#define U3_CTRL_TX_CAL2			0xfc
#define U3_CTRL_TXDETRX_TIMER		0x104
#define U3_CTRL_TX_CFG0			0xbc
#define U3_CTRL_TX_CFG1			0xc0
#define U3_CTRL_TX_TERM			0x16c
#define U3_CTRL_PLL_STATUS		0x154
#define  U3_PLL1_LOCK_FLAG		BIT(24)
#define  U3_PLL0_DONE			BIT(25)
#define  U3_PLL_LOCKED			(U3_PLL1_LOCK_FLAG | U3_PLL0_DONE)

/* USB3 PHY efuse trim shadow register (reg index 1) */
#define U3_TRIM_TX_TERM_EN		BIT(5)
#define U3_TRIM_TX_TERM			GENMASK(4, 0)
#define U3_TRIM_RX_TERM_EN		BIT(10)
#define U3_TRIM_RX_TERM			GENMASK(9, 6)

struct meson_s6_usb2_phy {
	struct device *dev;
	void __iomem *ctrl;
	void __iomem *cfg;
	void __iomem *trim;
	struct clk *clk;
	struct reset_control *phy_rst;
	struct reset_control *comb_rst;
	struct regulator *vbus;
	enum phy_mode mode;
	bool vbus_on;
	bool s7;
};

struct meson_s6_usb3_phy {
	struct device *dev;
	void __iomem *ctrl;
	void __iomem *trim;
	struct clk_bulk_data clks[2];
	struct reset_control *phy_rst;
	struct reset_control *apb_rst;
	bool pll_sw_cfg;
};

static void meson_s6_modify(void __iomem *reg, u32 clear, u32 set)
{
	u32 val = readl(reg);

	val &= ~clear;
	val |= set;
	writel(val, reg);
}

/*
 * The trim registers are efuse shadow registers in the middle of another
 * block, shared by both USB2 PHYs: map them without claiming the region.
 */
static void __iomem *meson_s6_usb_map_trim(struct platform_device *pdev,
					   unsigned int index)
{
	struct resource *res;

	res = platform_get_resource(pdev, IORESOURCE_MEM, index);
	if (!res)
		return NULL;

	return devm_ioremap(&pdev->dev, res->start, resource_size(res));
}

/* ---------------------------------- USB2 -------------------------------- */

static int meson_s6_usb2_set_pll(struct meson_s6_usb2_phy *priv)
{
	void __iomem *pll = priv->cfg + U2_CFG_PLL;
	u32 val;
	int retry, i;

	meson_s6_modify(pll, 0, U2_PLL_MPLL_EN_CTRL);
	usleep_range(10, 20);

	for (retry = 0; retry < 5; retry++) {
		val = U2_PLL_DEFAULT | U2_PLL_MPLL_EN_CTRL;
		writel(val, pll);
		usleep_range(10, 20);
		val |= U2_PLL_BIAS_EN;
		writel(val, pll);
		usleep_range(20, 30);
		val |= U2_PLL_RSTN;
		writel(val, pll);
		usleep_range(20, 30);
		val |= U2_PLL_LOCK_EN;
		writel(val, pll);

		for (i = 0; i < 5; i++) {
			usleep_range(20, 30);
			if (readl(pll) & U2_PLL_DONE)
				return 0;
		}
	}

	dev_err(priv->dev, "USB2 PLL did not lock (0x%08x)\n", readl(pll));
	return -ETIMEDOUT;
}

static int meson_s7_usb2_set_pll(struct meson_s6_usb2_phy *priv)
{
	void __iomem *pll0 = priv->cfg + S7_U2_CFG_PLL0;
	u32 base = S7_U2_PLL0_DEFAULT | S7_U2_PLL0_MPLL_EN_CTRL;
	int retry;

	for (retry = 0; retry < 5; retry++) {
		writel(base | S7_U2_PLL0_LK_RST | S7_U2_PLL0_RST, pll0);
		usleep_range(100, 150);
		writel(S7_U2_PLL1_DEFAULT, priv->cfg + S7_U2_CFG_PLL1);
		usleep_range(100, 150);
		writel(base | S7_U2_PLL0_LK_RST | S7_U2_PLL0_RST |
		       S7_U2_PLL0_EN, pll0);
		usleep_range(100, 150);
		writel(base | S7_U2_PLL0_LK_RST | S7_U2_PLL0_EN, pll0);
		usleep_range(100, 150);
		writel(base | S7_U2_PLL0_EN, pll0);
		usleep_range(100, 150);

		if (readl(pll0) & S7_U2_PLL0_LOCKED)
			return 0;
	}

	dev_err(priv->dev, "USB2 PLL did not lock (0x%08x)\n", readl(pll0));
	return -ETIMEDOUT;
}

static void meson_s6_usb2_calibrate(struct meson_s6_usb2_phy *priv)
{
	u32 cali = U2_TRIM_DEFAULT, val;

	if (priv->trim) {
		val = readl(priv->trim);
		if (val & U2_TRIM_EN)
			cali = min_t(u32, FIELD_GET(U2_TRIM_VAL, val),
				     U2_TRIM_MAX);
	}

	/* The trim code is thermometer coded */
	meson_s6_modify(priv->cfg + U2_CFG_TRIM, U2_CFG_TRIM_MASK,
			(1U << cali) - 1);

	if (priv->s7) {
		/* squelch trim 0b111, disconnect trim 0b000 */
		writel(S7_U2_CFG_DISC_SQUELCH_VAL,
		       priv->cfg + U2_CFG_DISC_SQUELCH);
		usleep_range(200, 300);
		return;
	}

	/*
	 * The default disconnect threshold of 0 leads to HS handshake errors.
	 * REG_CFG_DIS is unused but set by default, clear it.
	 */
	writel(U2_CFG_DISC_SQUELCH_VAL, priv->cfg + U2_CFG_DISC_SQUELCH);
	meson_s6_modify(priv->cfg + U2_CFG_MISC, U2_CFG_MISC_REG_CFG_DIS, 0);

	/* Edge driver calibration for signal quality */
	writel(U2_EDGEDRV_VAL, priv->cfg + U2_CFG_EDGEDRV);
}

static int meson_s6_usb2_apply_mode(struct meson_s6_usb2_phy *priv,
				    enum phy_mode mode)
{
	switch (mode) {
	case PHY_MODE_USB_HOST:
		meson_s6_modify(priv->ctrl + U2P_R0, U2P_R0_POR,
				U2P_R0_HOST_DEVICE);
		break;
	case PHY_MODE_USB_DEVICE:
		meson_s6_modify(priv->ctrl + U2P_R0,
				U2P_R0_POR | U2P_R0_HOST_DEVICE, 0);
		break;
	case PHY_MODE_USB_OTG:
		meson_s6_modify(priv->ctrl + U2P_R0, 0, U2P_R0_IDPULLUP0);
		meson_s6_modify(priv->cfg + U2_CFG_OTG, U2_OTG_ACA_EN, 0);
		break;
	default:
		return -EINVAL;
	}

	return 0;
}

static int meson_s6_usb2_set_mode(struct phy *phy, enum phy_mode mode,
				  int submode)
{
	struct meson_s6_usb2_phy *priv = phy_get_drvdata(phy);
	int ret;

	ret = meson_s6_usb2_apply_mode(priv, mode);
	if (ret)
		return ret;

	priv->mode = mode;

	if (priv->vbus_on && mode == PHY_MODE_USB_DEVICE) {
		regulator_disable(priv->vbus);
		priv->vbus_on = false;
	} else if (!priv->vbus_on && mode == PHY_MODE_USB_HOST && priv->vbus) {
		ret = regulator_enable(priv->vbus);
		if (ret)
			return ret;
		priv->vbus_on = true;
	}

	return 0;
}

static int meson_s6_usb2_init(struct phy *phy)
{
	struct meson_s6_usb2_phy *priv = phy_get_drvdata(phy);
	u32 val;
	int ret;

	ret = clk_prepare_enable(priv->clk);
	if (ret)
		return ret;

	ret = reset_control_deassert(priv->phy_rst);
	if (ret)
		goto err_clk;

	ret = reset_control_deassert(priv->comb_rst);
	if (ret)
		goto err_clk;
	usleep_range(50, 100);

	meson_s6_usb2_apply_mode(priv, priv->mode);

	/* Reset the PHY configuration state machine */
	reset_control_assert(priv->phy_rst);
	usleep_range(50, 100);
	reset_control_deassert(priv->phy_rst);
	usleep_range(50, 100);

	meson_s6_usb2_calibrate(priv);

	ret = readl_poll_timeout(priv->ctrl + U2P_R1, val,
				 val & U2P_R1_PHY_RDY, 5, 2500);
	if (ret)
		dev_warn(priv->dev, "timeout waiting for PHY ready\n");

	if (priv->s7)
		ret = meson_s7_usb2_set_pll(priv);
	else
		ret = meson_s6_usb2_set_pll(priv);
	if (ret)
		goto err_rst;

	return 0;

err_rst:
	reset_control_assert(priv->phy_rst);
err_clk:
	clk_disable_unprepare(priv->clk);
	return ret;
}

static int meson_s6_usb2_exit(struct phy *phy)
{
	struct meson_s6_usb2_phy *priv = phy_get_drvdata(phy);

	reset_control_assert(priv->phy_rst);
	clk_disable_unprepare(priv->clk);

	return 0;
}

static int meson_s6_usb2_power_on(struct phy *phy)
{
	struct meson_s6_usb2_phy *priv = phy_get_drvdata(phy);
	int ret;

	if (priv->vbus && priv->mode != PHY_MODE_USB_DEVICE && !priv->vbus_on) {
		ret = regulator_enable(priv->vbus);
		if (ret)
			return ret;
		priv->vbus_on = true;
	}

	return 0;
}

static int meson_s6_usb2_power_off(struct phy *phy)
{
	struct meson_s6_usb2_phy *priv = phy_get_drvdata(phy);

	if (priv->vbus_on) {
		regulator_disable(priv->vbus);
		priv->vbus_on = false;
	}

	return 0;
}

static const struct phy_ops meson_s6_usb2_ops = {
	.init		= meson_s6_usb2_init,
	.exit		= meson_s6_usb2_exit,
	.power_on	= meson_s6_usb2_power_on,
	.power_off	= meson_s6_usb2_power_off,
	.set_mode	= meson_s6_usb2_set_mode,
	.owner		= THIS_MODULE,
};

static int meson_usb2_probe(struct platform_device *pdev, bool s7)
{
	struct device *dev = &pdev->dev;
	struct meson_s6_usb2_phy *priv;
	struct phy_provider *provider;
	struct phy *phy;

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->dev = dev;
	priv->s7 = s7;
	priv->mode = PHY_MODE_USB_HOST;

	priv->ctrl = devm_platform_ioremap_resource_byname(pdev, "ctrl");
	if (IS_ERR(priv->ctrl))
		return PTR_ERR(priv->ctrl);

	priv->cfg = devm_platform_ioremap_resource_byname(pdev, "cfg");
	if (IS_ERR(priv->cfg))
		return PTR_ERR(priv->cfg);

	/*
	 * The trim register is an efuse shadow register that lives in the
	 * middle of another block, do not claim the region.
	 */
	priv->trim = meson_s6_usb_map_trim(pdev, 2);

	priv->clk = devm_clk_get(dev, NULL);
	if (IS_ERR(priv->clk))
		return dev_err_probe(dev, PTR_ERR(priv->clk), "failed to get clock\n");

	priv->phy_rst = devm_reset_control_get_exclusive(dev, "phy");
	if (IS_ERR(priv->phy_rst))
		return dev_err_probe(dev, PTR_ERR(priv->phy_rst),
				     "failed to get phy reset\n");

	priv->comb_rst = devm_reset_control_get_exclusive(dev, "comb");
	if (IS_ERR(priv->comb_rst))
		return dev_err_probe(dev, PTR_ERR(priv->comb_rst),
				     "failed to get comb reset\n");

	priv->vbus = devm_regulator_get_optional(dev, "phy");
	if (IS_ERR(priv->vbus)) {
		if (PTR_ERR(priv->vbus) != -ENODEV)
			return dev_err_probe(dev, PTR_ERR(priv->vbus),
					     "failed to get supply\n");
		priv->vbus = NULL;
	}

	/* Keep the PHY in reset until it is initialized */
	reset_control_assert(priv->phy_rst);

	phy = devm_phy_create(dev, NULL, &meson_s6_usb2_ops);
	if (IS_ERR(phy))
		return dev_err_probe(dev, PTR_ERR(phy), "failed to create PHY\n");

	phy_set_drvdata(phy, priv);

	provider = devm_of_phy_provider_register(dev, of_phy_simple_xlate);

	return PTR_ERR_OR_ZERO(provider);
}

static int meson_s6_usb2_probe(struct platform_device *pdev)
{
	return meson_usb2_probe(pdev, false);
}

static int meson_s7_usb2_probe(struct platform_device *pdev)
{
	return meson_usb2_probe(pdev, true);
}

/* ---------------------------------- USB3 -------------------------------- */

static int meson_s6_usb3_wait_pll(struct meson_s6_usb3_phy *priv)
{
	u32 val;

	return readl_poll_timeout(priv->ctrl + U3_CTRL_PLL_STATUS, val,
				  (val & U3_PLL_LOCKED) == U3_PLL_LOCKED,
				  150, 15000);
}

static void meson_s6_usb3_power_down(struct meson_s6_usb3_phy *priv)
{
	reset_control_assert(priv->phy_rst);
	reset_control_assert(priv->apb_rst);

	/* The APB must be accessible to program the low power defaults */
	reset_control_deassert(priv->apb_rst);

	/* The default register values are power consuming */
	writel(0x71, priv->ctrl + U3_CTRL_AFE0);
	writel(0x0, priv->ctrl + 0x8);
	writel(0x0, priv->ctrl + U3_CTRL_RX_CAL);
	writel(0x0, priv->ctrl + 0x14);
	usleep_range(100, 200);
}

static void meson_s6_usb3_pll_cfg(struct meson_s6_usb3_phy *priv)
{
	void __iomem *ctrl = priv->ctrl;

	/* Delay frequency tracking start: fr_en 1us -> 300us (41.668ns unit) */
	writel(0x1c20, ctrl + U3_CTRL_TRAIN_TIMER);
	/* Software control of upcrx_igen_en and upcrx_ldo_en */
	meson_s6_modify(ctrl + U3_CTRL_CFG_RXLDO, 0, 0x3 << 14);
	meson_s6_modify(ctrl + U3_CTRL_CFG_IGEN, 0, 0x3);

	if (priv->pll_sw_cfg)
		meson_s6_modify(ctrl + U3_CTRL_PLL_SW, 0, U3_PLL_SW_EN);

	writel(0x00fa114d, ctrl + U3_CTRL_PLL_CFG0);
	writel(0x72007820, ctrl + U3_CTRL_PLL_CFG1);
	writel(0xa0900000, ctrl + U3_CTRL_PLL_CFG2);
	writel(0x081c1c23, ctrl + U3_CTRL_PLL_CFG3);
	writel(0x1435dc92, ctrl + U3_CTRL_PLL_CFG4);
	writel(0x00000000, ctrl + U3_CTRL_PLL_CFG5);

	if (!priv->pll_sw_cfg) {
		/* The hardware sequencer starts the PLLs, drop unused clock */
		meson_s6_modify(ctrl + U3_CTRL_PLL_CFG6,
				U3_PLL_HCSL_LDO_EN_TM | U3_PLL_HCSL_DREN0_TM, 0);
		return;
	}

	meson_s6_modify(ctrl + U3_CTRL_PLL_CFG6, 0, U3_PLL0_BIAS_EN);
	udelay(5);
	meson_s6_modify(ctrl + U3_CTRL_PLL_CFG6, 0, U3_PLL0_RSTN);
	usleep_range(40, 140);
	meson_s6_modify(ctrl + U3_CTRL_PLL_CFG6, 0, U3_PLL0_LOCK_EN);
	usleep_range(160, 260);
	/* Switch off the unused USB3 PHY digital 100M clock */
	meson_s6_modify(ctrl + U3_CTRL_PLL_CFG6,
			U3_PLL_HCSL_LDO_EN_TM | U3_PLL_HCSL_DREN0_TM, 0);
	usleep_range(20, 120);
	meson_s6_modify(ctrl + U3_CTRL_PLL_CFG6, 0, U3_PLL1_BIAS_EN);
	usleep_range(50, 150);
	meson_s6_modify(ctrl + U3_CTRL_PLL_CFG6, 0, U3_PLL1_RSTN);
	usleep_range(40, 140);
	meson_s6_modify(ctrl + U3_CTRL_PLL_CFG6, 0, U3_PLL1_RSTN_LOCK);
	udelay(1);
	meson_s6_modify(ctrl + U3_CTRL_PLL_CFG6, 0, U3_PLL1_LOCK_START);
}

static void meson_s6_usb3_trim(struct meson_s6_usb3_phy *priv)
{
	u32 raw, val;

	if (!priv->trim)
		return;

	raw = readl(priv->trim);

	/* TX termination impedance */
	val = (raw & U3_TRIM_TX_TERM_EN) ? FIELD_GET(U3_TRIM_TX_TERM, raw) : 0x10;
	meson_s6_modify(priv->ctrl + U3_CTRL_TX_TERM, 0xffU << 24, val << 24);

	/* RX termination impedance */
	val = (raw & U3_TRIM_RX_TERM_EN) ? FIELD_GET(U3_TRIM_RX_TERM, raw) : 0x7;
	meson_s6_modify(priv->ctrl + U3_CTRL_AFE0, 0xf << 4, val << 4);
}

static void meson_s6_usb3_txrx_cali(struct meson_s6_usb3_phy *priv)
{
	void __iomem *ctrl = priv->ctrl;

	writel(0x240014a4, ctrl + U3_CTRL_RX_CAL);

	writel(0x003154da, ctrl + U3_CTRL_TX_CAL0);
	writel(0x003154da, ctrl + U3_CTRL_TX_CAL1);
	writel(0x00f154da, ctrl + U3_CTRL_TX_CAL2);
	/* txdetrx_1st_timer -> 5us */
	meson_s6_modify(ctrl + U3_CTRL_TXDETRX_TIMER, GENMASK(15, 0), 0x78);
}

static int meson_s6_usb3_init(struct phy *phy)
{
	struct meson_s6_usb3_phy *priv = phy_get_drvdata(phy);
	int ret;

	ret = clk_bulk_prepare_enable(ARRAY_SIZE(priv->clks), priv->clks);
	if (ret)
		return ret;

	reset_control_deassert(priv->phy_rst);
	reset_control_deassert(priv->apb_rst);

	/*
	 * Reset the APB and the PHY, the PHY reset starts the hardware PLL
	 * initialization sequence.
	 */
	ret = reset_control_reset(priv->apb_rst);
	if (ret)
		goto err_clk;
	ret = reset_control_reset(priv->phy_rst);
	if (ret)
		goto err_clk;

	if (meson_s6_usb3_wait_pll(priv))
		dev_warn(priv->dev, "timeout waiting for HW PLL init\n");

	meson_s6_usb3_pll_cfg(priv);

	ret = meson_s6_usb3_wait_pll(priv);
	if (ret) {
		dev_err(priv->dev, "USB3 PLL not locked (0x%08x)\n",
			readl(priv->ctrl + U3_CTRL_PLL_STATUS));
		goto err_power;
	}

	meson_s6_usb3_trim(priv);
	meson_s6_usb3_txrx_cali(priv);

	return 0;

err_power:
	meson_s6_usb3_power_down(priv);
err_clk:
	clk_bulk_disable_unprepare(ARRAY_SIZE(priv->clks), priv->clks);
	return ret;
}

static int meson_s6_usb3_exit(struct phy *phy)
{
	struct meson_s6_usb3_phy *priv = phy_get_drvdata(phy);

	meson_s6_usb3_power_down(priv);
	clk_bulk_disable_unprepare(ARRAY_SIZE(priv->clks), priv->clks);

	return 0;
}

static const struct phy_ops meson_s6_usb3_ops = {
	.init	= meson_s6_usb3_init,
	.exit	= meson_s6_usb3_exit,
	.owner	= THIS_MODULE,
};

static int meson_s6_usb3_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct meson_s6_usb3_phy *priv;
	struct phy_provider *provider;
	struct phy *phy;
	int ret;

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->dev = dev;
	priv->pll_sw_cfg = of_property_read_bool(dev->of_node,
						 "amlogic,pll-sw-cfg");

	priv->ctrl = devm_platform_ioremap_resource_byname(pdev, "ctrl");
	if (IS_ERR(priv->ctrl))
		return PTR_ERR(priv->ctrl);

	priv->trim = meson_s6_usb_map_trim(pdev, 1);

	priv->clks[0].id = "apb";
	priv->clks[1].id = "pipe";
	ret = devm_clk_bulk_get(dev, ARRAY_SIZE(priv->clks), priv->clks);
	if (ret)
		return dev_err_probe(dev, ret, "failed to get clocks\n");

	priv->phy_rst = devm_reset_control_get_exclusive(dev, "phy");
	if (IS_ERR(priv->phy_rst))
		return dev_err_probe(dev, PTR_ERR(priv->phy_rst),
				     "failed to get phy reset\n");

	priv->apb_rst = devm_reset_control_get_exclusive(dev, "apb");
	if (IS_ERR(priv->apb_rst))
		return dev_err_probe(dev, PTR_ERR(priv->apb_rst),
				     "failed to get apb reset\n");

	/* Bring the PHY to its low power state until it is used */
	ret = clk_bulk_prepare_enable(ARRAY_SIZE(priv->clks), priv->clks);
	if (ret)
		return ret;
	meson_s6_usb3_power_down(priv);
	clk_bulk_disable_unprepare(ARRAY_SIZE(priv->clks), priv->clks);

	phy = devm_phy_create(dev, NULL, &meson_s6_usb3_ops);
	if (IS_ERR(phy))
		return dev_err_probe(dev, PTR_ERR(phy), "failed to create PHY\n");

	phy_set_drvdata(phy, priv);

	provider = devm_of_phy_provider_register(dev, of_phy_simple_xlate);

	return PTR_ERR_OR_ZERO(provider);
}

static const struct of_device_id meson_s6_usb_phy_of_match[] = {
	{ .compatible = "amlogic,s6-usb2-phy", .data = meson_s6_usb2_probe },
	{ .compatible = "amlogic,s6-usb3-phy", .data = meson_s6_usb3_probe },
	{ .compatible = "amlogic,s7-usb2-phy", .data = meson_s7_usb2_probe },
	{ }
};
MODULE_DEVICE_TABLE(of, meson_s6_usb_phy_of_match);

static int meson_s6_usb_phy_probe(struct platform_device *pdev)
{
	int (*probe)(struct platform_device *pdev);

	probe = device_get_match_data(&pdev->dev);
	if (!probe)
		return -EINVAL;

	return probe(pdev);
}

static struct platform_driver meson_s6_usb_phy_driver = {
	.probe	= meson_s6_usb_phy_probe,
	.driver	= {
		.name		= "meson-s6-usb-phy",
		.of_match_table	= meson_s6_usb_phy_of_match,
	},
};
module_platform_driver(meson_s6_usb_phy_driver);

MODULE_DESCRIPTION("Amlogic S6/S7 USB2 and USB3 PHY driver");
MODULE_LICENSE("GPL");

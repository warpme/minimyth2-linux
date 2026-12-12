// SPDX-License-Identifier: GPL-2.0+
/*
 * drivers/net/phy/rockchip.c
 *
 * Driver for ROCKCHIP Ethernet PHYs
 *
 * Copyright (c) 2017, Fuzhou Rockchip Electronics Co., Ltd
 *
 * David Wu <david.wu@rock-chips.com>
 */

#include <linux/ethtool.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mii.h>
#include <linux/netdevice.h>
#include <linux/nvmem-consumer.h>
#include <linux/of.h>
#include <linux/phy.h>
#include <linux/slab.h>

#define INTERNAL_EPHY_ID			0x1234d400
#define RK_FEPHY_ID				0x00441400

#define MII_INTERNAL_CTRL_STATUS		17
#define SMI_ADDR_TSTCNTL			20
#define SMI_ADDR_TSTREAD1			21
#define SMI_ADDR_TSTREAD2			22
#define SMI_ADDR_TSTWRITE			23
#define MII_SPECIAL_CONTROL_STATUS		31

#define MII_AUTO_MDIX_EN			BIT(7)
#define MII_MDIX_EN				BIT(6)

#define MII_SPEED_10				BIT(2)
#define MII_SPEED_100				BIT(3)

#define TSTCNTL_RD				(BIT(15) | BIT(10))
#define TSTCNTL_WR				(BIT(14) | BIT(10))

#define TSTMODE_ENABLE				0x400
#define TSTMODE_DISABLE				0x0

#define WR_ADDR_A7CFG				0x18

static int rockchip_init_tstmode(struct phy_device *phydev)
{
	int ret;

	/* Enable access to Analog and DSP register banks */
	ret = phy_write(phydev, SMI_ADDR_TSTCNTL, TSTMODE_ENABLE);
	if (ret)
		return ret;

	ret = phy_write(phydev, SMI_ADDR_TSTCNTL, TSTMODE_DISABLE);
	if (ret)
		return ret;

	return phy_write(phydev, SMI_ADDR_TSTCNTL, TSTMODE_ENABLE);
}

static int rockchip_close_tstmode(struct phy_device *phydev)
{
	/* Back to basic register bank */
	return phy_write(phydev, SMI_ADDR_TSTCNTL, TSTMODE_DISABLE);
}

static int rockchip_integrated_phy_analog_init(struct phy_device *phydev)
{
	int ret;

	ret = rockchip_init_tstmode(phydev);
	if (ret)
		return ret;

	/*
	 * Adjust tx amplitude to make sginal better,
	 * the default value is 0x8.
	 */
	ret = phy_write(phydev, SMI_ADDR_TSTWRITE, 0xB);
	if (ret)
		return ret;
	ret = phy_write(phydev, SMI_ADDR_TSTCNTL, TSTCNTL_WR | WR_ADDR_A7CFG);
	if (ret)
		return ret;

	return rockchip_close_tstmode(phydev);
}

static int rockchip_integrated_phy_config_init(struct phy_device *phydev)
{
	int val, ret;

	/*
	 * The auto MIDX has linked problem on some board,
	 * workround to disable auto MDIX.
	 */
	val = phy_read(phydev, MII_INTERNAL_CTRL_STATUS);
	if (val < 0)
		return val;
	val &= ~MII_AUTO_MDIX_EN;
	ret = phy_write(phydev, MII_INTERNAL_CTRL_STATUS, val);
	if (ret)
		return ret;

	return rockchip_integrated_phy_analog_init(phydev);
}

static void rockchip_link_change_notify(struct phy_device *phydev)
{
	/*
	 * If mode switch happens from 10BT to 100BT, all DSP/AFE
	 * registers are set to default values. So any AFE/DSP
	 * registers have to be re-initialized in this case.
	 */
	if (phydev->state == PHY_RUNNING && phydev->speed == SPEED_100) {
		int ret = rockchip_integrated_phy_analog_init(phydev);

		if (ret)
			phydev_err(phydev, "rockchip_integrated_phy_analog_init err: %d.\n",
				   ret);
	}
}

static int rockchip_set_polarity(struct phy_device *phydev, int polarity)
{
	int reg, err, val;

	/* get the current settings */
	reg = phy_read(phydev, MII_INTERNAL_CTRL_STATUS);
	if (reg < 0)
		return reg;

	reg &= ~MII_AUTO_MDIX_EN;
	val = reg;
	switch (polarity) {
	case ETH_TP_MDI:
		val &= ~MII_MDIX_EN;
		break;
	case ETH_TP_MDI_X:
		val |= MII_MDIX_EN;
		break;
	case ETH_TP_MDI_AUTO:
	case ETH_TP_MDI_INVALID:
	default:
		return 0;
	}

	if (val != reg) {
		/* Set the new polarity value in the register */
		err = phy_write(phydev, MII_INTERNAL_CTRL_STATUS, val);
		if (err)
			return err;
	}

	return 0;
}

static int rockchip_config_aneg(struct phy_device *phydev)
{
	int err;

	err = rockchip_set_polarity(phydev, phydev->mdix);
	if (err < 0)
		return err;

	return genphy_config_aneg(phydev);
}

static int rockchip_phy_resume(struct phy_device *phydev)
{
	genphy_resume(phydev);

	return rockchip_integrated_phy_config_init(phydev);
}

/*
 * Integrated 10/100 PHY of the RK3528 (and RV1106), reached on MDIO
 * address 2. It reports the same ID as the RK630 and the Allwinner AC200
 * EPHY, so the driver only claims it below a Rockchip GMAC.
 */
#define RK_FEPHY_PAGE_SEL			0x1f
#define RK_FEPHY_PAGE(p)			((p) << 8)

/* Page 0 */
#define RK_FEPHY_MMD_CTRL			0x0d
#define RK_FEPHY_MMD_DATA			0x0e

/* Page 1 */
#define RK_FEPHY_P1_OFFSET_CLK			0x10
#define RK_FEPHY_P1_APS_CTRL			0x12
#define RK_FEPHY_P1_UAPS_CFG			0x13
#define RK_FEPHY_P1_EEE_CFG			0x17

/* Page 2 */
#define RK_FEPHY_P2_AFE_CTRL			0x18

/* Page 6 */
#define RK_FEPHY_P6_ADC_CTRL			0x10
#define RK_FEPHY_P6_GAIN_CTRL			0x12
#define RK_FEPHY_P6_AFE_TX_CTRL			0x14
#define RK_FEPHY_P6_AFE_DRIVER2			0x15
#define RK_FEPHY_P6_CP_CURRENT			0x17
#define RK_FEPHY_P6_ADC_OP_BIAS			0x18
#define RK_FEPHY_P6_RX_DETECTOR			0x19
#define RK_FEPHY_P6_TX_MOS_DRV			0x1b
#define RK_FEPHY_P6_AFE_PDCW			0x1c

/* Page 8 */
#define RK_FEPHY_P8_OFFSET_CAL			0x13
#define RK_FEPHY_P8_AUTO_CAL			0x1d

#define RK_FEPHY_TX_LEVEL_100M			0x2d
#define RK_FEPHY_TX_LEVEL_10M			0x32

struct rk_fephy_priv {
	u8 tx_level_100m;
	u8 tx_level_10m;
	bool tx_level_read;
};

static int rk_fephy_read_page(struct phy_device *phydev)
{
	int ret = __phy_read(phydev, RK_FEPHY_PAGE_SEL);

	return ret < 0 ? ret : ret >> 8;
}

static int rk_fephy_write_page(struct phy_device *phydev, int page)
{
	return __phy_write(phydev, RK_FEPHY_PAGE_SEL, RK_FEPHY_PAGE(page));
}

static int rk_fephy_match_phy_device(struct phy_device *phydev,
				     const struct phy_driver *phydrv)
{
	struct device_node *np = phydev->mdio.dev.of_node;
	struct device_node *mac;
	bool match;

	if (!phy_id_compare(phydev->phy_id, RK_FEPHY_ID, 0xffffffff))
		return 0;

	if (!np || !of_property_read_bool(np, "phy-is-integrated"))
		return 0;

	/* PHY node -> mdio node -> GMAC node */
	mac = of_get_parent(np);
	if (mac) {
		struct device_node *tmp = mac;

		mac = of_get_parent(tmp);
		of_node_put(tmp);
	}
	if (!mac)
		return 0;

	match = of_device_is_compatible(mac, "rockchip,rk3528-gmac");
	of_node_put(mac);

	return match;
}

static void rk_fephy_get_tx_level(struct phy_device *phydev)
{
	struct rk_fephy_priv *priv = phydev->priv;
	struct nvmem_cell *cell;
	size_t len;
	u8 *buf;

	priv->tx_level_100m = RK_FEPHY_TX_LEVEL_100M;
	priv->tx_level_10m = RK_FEPHY_TX_LEVEL_10M;
	priv->tx_level_read = true;

	cell = nvmem_cell_get(&phydev->mdio.dev, "txlevel");
	if (IS_ERR(cell)) {
		if (PTR_ERR(cell) == -EPROBE_DEFER) {
			/* Try again on the next config_init() */
			priv->tx_level_read = false;
			phydev_warn(phydev, "txlevel cell not ready, using defaults\n");
		}
		return;
	}

	buf = nvmem_cell_read(cell, &len);
	nvmem_cell_put(cell);
	if (IS_ERR(buf)) {
		phydev_warn(phydev, "failed to read the txlevel cell: %pe\n", buf);
		return;
	}

	if (len == 2 && buf[0] && buf[1]) {
		priv->tx_level_10m = buf[0];
		priv->tx_level_100m = buf[1];
	}
	kfree(buf);
}

static int rk_fephy_probe(struct phy_device *phydev)
{
	struct rk_fephy_priv *priv;

	priv = devm_kzalloc(&phydev->mdio.dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	phydev->priv = priv;

	/* EEE is not supported reliably, as in the vendor driver */
	phy_disable_eee(phydev);

	return 0;
}

static int rk_fephy_config_init(struct phy_device *phydev)
{
	struct rk_fephy_priv *priv = phydev->priv;
	int oldpage, ret = 0;

	if (!priv->tx_level_read)
		rk_fephy_get_tx_level(phydev);

	oldpage = phy_select_page(phydev, 1);
	if (oldpage < 0)
		goto out;

	/* Enable the offset clock */
	ret = __phy_write(phydev, RK_FEPHY_P1_OFFSET_CLK, 0xfbfe);
	if (ret)
		goto out;
	/* Disable APS, Rx detection time 2 s (default 4 s) */
	ret = __phy_write(phydev, RK_FEPHY_P1_APS_CTRL, 0x4822);
	if (ret)
		goto out;
	/* Disable Ultra Auto Power Saving */
	ret = __phy_modify(phydev, RK_FEPHY_P1_UAPS_CFG, BIT(15), 0);
	if (ret)
		goto out;
	ret = __phy_modify(phydev, RK_FEPHY_P1_EEE_CFG, 0, BIT(3));
	if (ret)
		goto out;

	/* AFE TRX optimization */
	ret = rk_fephy_write_page(phydev, 2);
	if (ret)
		goto out;
	ret = __phy_write(phydev, RK_FEPHY_P2_AFE_CTRL, 0x0000);
	if (ret)
		goto out;

	ret = rk_fephy_write_page(phydev, 6);
	if (ret)
		goto out;
	/* ADC and gain optimization */
	ret = __phy_write(phydev, RK_FEPHY_P6_ADC_CTRL, 0x5540);
	if (ret)
		goto out;
	ret = __phy_write(phydev, RK_FEPHY_P6_GAIN_CTRL, 0x0400);
	if (ret)
		goto out;
	/* Rx detection threshold 160 mV */
	ret = __phy_write(phydev, RK_FEPHY_P6_AFE_TX_CTRL, 0x1088);
	if (ret)
		goto out;
	/* Tx amplitude, factory trimmed */
	ret = __phy_write(phydev, RK_FEPHY_P6_AFE_DRIVER2,
			  (priv->tx_level_100m << 8) | priv->tx_level_10m);
	if (ret)
		goto out;
	/* Charge pump current, ADC bias and Rx signal detector level */
	ret = __phy_write(phydev, RK_FEPHY_P6_CP_CURRENT, 0x0575);
	if (ret)
		goto out;
	ret = __phy_write(phydev, RK_FEPHY_P6_ADC_OP_BIAS, 0x0000);
	if (ret)
		goto out;
	ret = __phy_write(phydev, RK_FEPHY_P6_RX_DETECTOR, 0x0408);
	if (ret)
		goto out;
	ret = __phy_write(phydev, RK_FEPHY_P6_AFE_PDCW, 0x8880);
	if (ret)
		goto out;
	/* Stronger Tx MOS drive, less power noise and jitter */
	ret = __phy_write(phydev, RK_FEPHY_P6_TX_MOS_DRV, 0x888e);
	if (ret)
		goto out;

	ret = rk_fephy_write_page(phydev, 8);
	if (ret)
		goto out;
	/* Disable auto calibration and restart the offset calibration */
	ret = __phy_write(phydev, RK_FEPHY_P8_AUTO_CAL, 0x0844);
	if (ret)
		goto out;
	ret = __phy_write(phydev, RK_FEPHY_P8_OFFSET_CAL, 0xc096);
	if (ret)
		goto out;

	ret = rk_fephy_write_page(phydev, 0);
	if (ret)
		goto out;
	/* Do not advertise EEE */
	ret = __phy_write(phydev, RK_FEPHY_MMD_CTRL, MDIO_MMD_AN);
	if (ret)
		goto out;
	ret = __phy_write(phydev, RK_FEPHY_MMD_DATA, MDIO_AN_EEE_ADV);
	if (ret)
		goto out;
	ret = __phy_write(phydev, RK_FEPHY_MMD_CTRL,
			  MII_MMD_CTRL_NOINCR | MDIO_MMD_AN);
	if (ret)
		goto out;
	ret = __phy_write(phydev, RK_FEPHY_MMD_DATA, 0x0000);

out:
	return phy_restore_page(phydev, oldpage, ret);
}

static int rk_fephy_resume(struct phy_device *phydev)
{
	int ret;

	ret = genphy_resume(phydev);
	if (ret)
		return ret;

	return rk_fephy_config_init(phydev);
}

static struct phy_driver rockchip_phy_driver[] = {
{
	.phy_id			= INTERNAL_EPHY_ID,
	.phy_id_mask		= 0xfffffff0,
	.name			= "Rockchip integrated EPHY",
	/* PHY_BASIC_FEATURES */
	.flags			= 0,
	.link_change_notify	= rockchip_link_change_notify,
	.soft_reset		= genphy_soft_reset,
	.config_init		= rockchip_integrated_phy_config_init,
	.config_aneg		= rockchip_config_aneg,
	.suspend		= genphy_suspend,
	.resume			= rockchip_phy_resume,
},
{
	.name			= "Rockchip integrated FEPHY",
	/* PHY_BASIC_FEATURES */
	.match_phy_device	= rk_fephy_match_phy_device,
	.probe			= rk_fephy_probe,
	.read_page		= rk_fephy_read_page,
	.write_page		= rk_fephy_write_page,
	.soft_reset		= genphy_soft_reset,
	.config_init		= rk_fephy_config_init,
	.suspend		= genphy_suspend,
	.resume			= rk_fephy_resume,
},
};

module_phy_driver(rockchip_phy_driver);

static const struct mdio_device_id __maybe_unused rockchip_phy_tbl[] = {
	{ INTERNAL_EPHY_ID, 0xfffffff0 },
	{ RK_FEPHY_ID, 0xffffffff },
	{ }
};

MODULE_DEVICE_TABLE(mdio, rockchip_phy_tbl);

MODULE_AUTHOR("David Wu <david.wu@rock-chips.com>");
MODULE_DESCRIPTION("Rockchip Ethernet PHY driver");
MODULE_LICENSE("GPL");

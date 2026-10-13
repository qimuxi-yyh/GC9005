/**
 ****************************************************************************************
 *
 * @file fhost_config.h
 *
 * @brief Definition of configuration for Fully Hosted firmware.
 *
 * Copyright (C) RivieraWaves 2017-2019
 *
 ****************************************************************************************
 */
#ifndef _FHOST_CONFIG_H_
#define _FHOST_CONFIG_H_

/**
 ****************************************************************************************
 * @addtogroup FHOST
 * @{
 ****************************************************************************************
 */

#include "rwnx_config.h"

#ifndef	CONFIG_RWNX_TEST
#include "fhost_api.h"
#else
/**
 * IDs for FHOST configuration items
 */
enum fhost_config_id
{
    /**
     * Inidicates last configuration item
     */
    FHOST_CFG_END = 0,
    /**
     * - use: Configure MAC address
     * - len: 6
     * - data: MAC address
     */
    FHOST_CFG_MAC_ADDR,
    /**
     * - use: Configure usage of Power Save mode
     * - len: 4
     * - data: 32bits boolean
     */
    FHOST_CFG_PS,
    /**
     * - use: Configure usage of Short Guard interval for 20Mhz and 40Mhz channels.
     * - len: 4
     * - data: 32bits boolean
     */
    FHOST_CFG_SGI,
    /**
     * - use: Configure usage of Short Guard interval for 80Mhz channels.
     * - len: 4
     * - data: 32bits boolean
     */
    FHOST_CFG_SGI80,
    /**
     * - use: Configure the maximum number of Spatial Stream used.
     * Default value is the max supported by the modem and invalid values are ignored.
     * - len: 4
     * - data: 32bits val
     */
    FHOST_CFG_NSS,
    /**
     * - use: Configure tx lifetime.
     * - len: 4
     * - data: 32bits val, in ms
     */
    FHOST_CFG_TX_LFT,
    /**
     * - use: Configure UAPSD timeout (for station).
     * - len: 4
     * - data: 32bits val, in ms
     */
    FHOST_CFG_UAPSD_TIMEOUT,
    /**
     * - use: Configure Low Power clock accuracy.
     * - len: 4
     * - data: 32bits val, in ppm
     */
    FHOST_CFG_LP_CLK_ACCURACY,
    /**
     * - use: Configure usage of HT.
     * - len: 4
     * - data: 32bits boolean
     */
    FHOST_CFG_HT,
    /**
     * - use: Configure usage of 40Mhz in HT.
     * - len: 4
     * - data: 32bits boolean
     */
    FHOST_CFG_40MHZ,
    /**
     * - use: Configure usage of VHT.
     * - len: 4
     * - data: 32bits boolean
     */
    FHOST_CFG_VHT,
    /**
     * - use: Configure maximum MCS for VHT. (Ignored if SW or HW doesn't support VHT)
     * - len: 4
     * - data: 32bits val. 0=MCS0-7, 1=MCS0-8, 2=MCS0-9
     */
    FHOST_CFG_VHT_MCS,
    /**
     * - use: Configure advertisment of LDPC RX support in HT/VHT.
     * (Ignored if modem doesn't support it)
     * - len: 4
     * - data: 32bits boolean.
     */
    FHOST_CFG_LDPC,
    /**
     * - use: Configure advertisment of STBC RX support in VHT.
     * (Ignored if modem doesn't support it)
     * - len: 4
     * - data: 32bits boolean.
     */
    FHOST_CFG_STBC,
    /**
     * - use: Configure advertisment of BEAMFORMEE support in VHT.
     * (Ignored if modem doesn't support it)
     * - len: 4
     * - data: 32bits boolean.
     */
    FHOST_CFG_BFMEE,
    /**
     * - use: Configure advertisment of BEAMFORMER support in VHT.
     * (Ignored if modem doesn't support it)
     * - len: 4
     * - data: 32bits boolean.
     */
    FHOST_CFG_BFMER,
    /**
     * - use: Configure advertisment of Multi User RX support in VHT.
     * (Ignored if modem doesn't support it)
     * - len: 4
     * - data: 32bits boolean.
     */
    FHOST_CFG_MURX,
    /**
     * - use: Configure advertisment of Multi User TX support in VHT.
     * (Ignored if modem doesn't support it)
     * - len: 4
     * - data: 32bits boolean.
     */
    FHOST_CFG_MUTX,
    /**
     * - use: Configure karst radio. (Ignored if other radio is used)
     * - len: sizeof(struct phy_karst_cfg_tag)
     * - data: struct phy_karst_cfg_tag.
     */
    FHOST_CFG_PHY_KARST,
    /**
     * - use: Configure trident radio. (Ignored if other radio is used)
     * - len: sizeof(struct phy_trd_cfg_tag)
     * - data: struct phy_trd_cfg_tag.
     */
    FHOST_CFG_PHY_TRD,
    /**
     * - use: Configure usage of Antenna Diversity.
     * - len: 4
     * - data: 32bits boolean
     */
    FHOST_CFG_ANT_DIV,
    /**
     * - use: Configure number of seconds since Epoch at boot.
     * - len: 4
     * - data: 32bits unsigned value
     */
    FHOST_CFG_EPOCH_SEC,
    /**
     * - use: Configure number of microseconds since Epoch at boot.
     * - len: 4
     * - data: 32bits unsigned value
     */
    FHOST_CFG_EPOCH_USEC,
    /**
     * - use: Configure usage of HE.
     * - len: 4
     * - data: 32bits boolean
     */
    FHOST_CFG_HE,
    /**
     * - use: Configure maximum MCS for HE. (Ignored if SW or HW doesn't support HE)
     * - len: 4
     * - data: 32bits val. 0=MCS0-7, 1=MCS0-9, 2=MCS0-11
     */
    FHOST_CFG_HE_MCS,
    /**
     * - use: Configure usage of 80Mhz in VHT/HE.
     * - len: 4
     * - data: 32bits boolean
     */
    FHOST_CFG_80MHZ,
    /**
     * - use: Configure usage of Dynamic Power-Save mode.
     * - len: 4
     * - data: 32bits boolean
     */
    FHOST_CFG_DPSM,
    /**
     * - use: Configure UAPSD queues (for station).
     * - len: 4
     * - data: 32bits bitfield (Bit0 = VO, Bit1 = VI, Bit2 = BK, Bit3 = BE)
     */
    FHOST_CFG_UAPSD_QUEUES,
    FHOST_CFG_MAX,
};
#endif
extern struct me_chan_config_req fhost_chan;

/**
 ****************************************************************************************
 * @brief Initialize wifi configuration structure from fhost configuration
 *
 * To be called before initializing the wifi stack.
 * Can also be used to retrieve firmware feature list at run-time. In this case @p init
 * is false.
 *
 * @param[out] me_config     Configuration structure for the UMAC (i.e. ME task)
 * @param[out] start         Configuration structure for the LMAC (i.e. MM task)
 * @param[out] base_mac_addr Base MAC address of the device (from which all VIF MAC
 *                           addresses are computed)
 * @param[in]  init          Whether it is called before firmware initialization or not.
 ****************************************************************************************
 */
void fhost_config_prepare(struct me_config_req *me_config, struct mm_start_req *start,
                          struct mac_addr *base_mac_addr, bool init);

/**
 ****************************************************************************************
 * @brief Return the channel associated to a given frequency
 *
 * @param[in] freq Channel frequency
 *
 * @return Channel definition whose primary frequency is the requested one and NULL if
 * there no such channel.
 ****************************************************************************************
 */
struct mac_chan_def *fhost_chan_get(int freq);

extern void set_mac_address(uint8_t *addr);

extern uint8_t* get_mac_address(void);

const char * fhost_config_name_get(enum fhost_config_id id);
uint32_t fhost_config_value_get(enum fhost_config_id id);
void fhost_config_value_set(enum fhost_config_id id, uint32_t val);
int fhost_set_max_sta_num(int fhost_vif_idx, uint8_t sta_max);

/**
 * @}
 */
#endif /* _FHOST_CONFIG_H_ */

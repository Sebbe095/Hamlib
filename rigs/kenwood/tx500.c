/*
 *  Hamlib Lab599 backend - TX-500 description
 *  Copyright (c) 2021 by Michael Black W9MDB - borrowed from ts2000.c
 *  Copyright (c) 2000-2011 by Stephane Fillod
 *
 *
 *   This library is free software; you can redistribute it and/or
 *   modify it under the terms of the GNU Lesser General Public
 *   License as published by the Free Software Foundation; either
 *   version 2.1 of the License, or (at your option) any later version.
 *
 *   This library is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *   Lesser General Public License for more details.
 *
 *   You should have received a copy of the GNU Lesser General Public
 *   License along with this library; if not, write to the Free Software
 *   Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 */

#include "cache.h"
#include "hamlib/rig.h"
#include "kenwood.h"
#include "lab599.h"
#include "misc.h"

#define TX500_ALL_MODES (RIG_MODE_SSB|RIG_MODE_CW|RIG_MODE_CWR|RIG_MODE_AM|RIG_MODE_FM|RIG_MODE_PKTUSB)
#define TX500_FUNC_ALL (RIG_FUNC_NB|RIG_FUNC_NR|RIG_FUNC_ANF|RIG_FUNC_COMP|RIG_FUNC_VOX|RIG_FUNC_MON|RIG_FUNC_LOCK|RIG_FUNC_RIT|RIG_FUNC_XIT)
#define TX500_LEVEL_ALL (RIG_LEVEL_PREAMP|RIG_LEVEL_ATT|RIG_LEVEL_NB|RIG_LEVEL_NR|RIG_LEVEL_COMP|RIG_LEVEL_VOXDELAY|RIG_LEVEL_VOXGAIN|RIG_LEVEL_SQL|RIG_LEVEL_AF|RIG_LEVEL_RF|RIG_LEVEL_RFPOWER|RIG_LEVEL_RFPOWER_METER|RIG_LEVEL_RFPOWER_METER_WATTS|RIG_LEVEL_MICGAIN|RIG_LEVEL_MONITOR_GAIN|RIG_LEVEL_KEYSPD|RIG_LEVEL_AGC|RIG_LEVEL_METER|RIG_LEVEL_RAWSTR|RIG_LEVEL_STRENGTH|RIG_LEVEL_SWR|RIG_LEVEL_ALC|RIG_LEVEL_VD_METER)
#define TX500_PARM_ALL (RIG_PARM_TIME)

#define TX500_MAINVFO (RIG_VFO_A)
#define TX500_SUBVFO (RIG_VFO_B)

#define TX500_VFO_ALL (TX500_MAINVFO|TX500_SUBVFO|RIG_VFO_MEM)
#define TX500_VFO_OPS (RIG_OP_CPY|RIG_OP_BAND_UP|RIG_OP_BAND_DOWN)
#define TX500_ANTS (RIG_ANT_1)

#define TX500_STR_CAL {2, {\
               {0, -54}, /* S0 */ \
               {30, 60}} /* S9+60 */ \
               }
#define TX500_SWR_CAL { 2, {\
               {0, 1.0f},\
               {30, 10.0f}}\
               }
#define TX500_RFPOWER_METER_CAL {2, {\
               {0, 0.0f},\
               {24, 12.0f}} /* 12 W */ \
               }

/* Function prototypes */
static int tx500_set_split_vfo(RIG *rig, vfo_t vfo, split_t split, vfo_t tx_vfo);
static int tx500_get_split_vfo(RIG *rig, vfo_t vfo, split_t *split, vfo_t *tx_vfo);


/*
 * TX-500 rig capabilities.
 *
 */
struct rig_caps tx500_caps =
{
    RIG_MODEL(RIG_MODEL_LAB599_TX500),
    .model_name = "TX-500",
    .mfg_name =  "Lab599",
    .version =  BACKEND_VER ".4",
    .copyright =  "LGPL",
    .status =  RIG_STATUS_STABLE,
    .rig_type =  RIG_TYPE_TRANSCEIVER,
    .ptt_type =  RIG_PTT_RIG,
    .dcd_type =  RIG_DCD_RIG,
    .port_type =  RIG_PORT_SERIAL,
    .serial_rate_min =  9600,
    .serial_rate_max =  9600,
    .serial_data_bits =  8,
    .serial_stop_bits =  1,
    .serial_parity =  RIG_PARITY_NONE,
    .serial_handshake =  RIG_HANDSHAKE_NONE,
    .write_delay =  0,
    .post_write_delay =  0,
    .timeout =  500,
    .retry =  10,
    .has_get_func =  TX500_FUNC_ALL,
    .has_set_func =  TX500_FUNC_ALL&~(RIG_FUNC_RIT|RIG_FUNC_XIT),
    .has_get_level =  TX500_LEVEL_ALL,
    .has_set_level =  RIG_LEVEL_SET(TX500_LEVEL_ALL),
    .has_get_parm =  TX500_PARM_ALL,
    .has_set_parm =  TX500_PARM_ALL,
    .level_gran =  {
#include "level_gran_lab599.h"
    },
    .parm_gran =  {},
    .vfo_ops = TX500_VFO_OPS,
    .preamp ={LAB599_RIG_LEVEL_PREAMP_ON, RIG_DBLST_END},
    .attenuator ={LAB599_RIG_LEVEL_ATT_ON, RIG_DBLST_END},
    .max_rit =  Hz(9900),
    .max_xit =  Hz(9900),
    .max_ifshift =  kHz(1),
    .targetable_vfo =  RIG_TARGETABLE_FREQ,
    .transceive =  RIG_TRN_RIG,
    .agc_level_count = LAB599_MAX_AGC_LEVELS,
    .agc_levels = {RIG_AGC_SLOW, RIG_AGC_MEDIUM, RIG_AGC_FAST, RIG_AGC_SUPERFAST},
    .bank_qty =   0,
    .chan_desc_sz = 3,

    .chan_list =  {
        {LAB599_MIN_CHANNEL, LAB599_MAX_CHANNEL, RIG_MTYPE_MEM, LAB599_MEM_CAP},
        RIG_CHAN_END,
    },

    .rx_range_list1 =  {
        {MHz(0.5), MHz(56), TX500_ALL_MODES, -1, -1, TX500_VFO_ALL, TX500_ANTS},
        RIG_FRNG_END,
    }, /* rx range */
    .tx_range_list1 =  {
        {MHz(1.8), MHz(2), TX500_ALL_MODES, W(1), W(10), TX500_VFO_ALL, TX500_ANTS},
        {MHz(3.5), MHz(4), TX500_ALL_MODES, W(1), W(10), TX500_VFO_ALL, TX500_ANTS},
        {MHz(5.260), MHz(5.407), TX500_ALL_MODES, W(1), W(10), TX500_VFO_ALL, TX500_ANTS},
        {MHz(7), MHz(7.3), TX500_ALL_MODES, W(1), W(10), TX500_VFO_ALL, TX500_ANTS},
        {MHz(10), MHz(10.15), TX500_ALL_MODES, W(1), W(10), TX500_VFO_ALL, TX500_ANTS},
        {MHz(14), MHz(14.35), TX500_ALL_MODES, W(1), W(10), TX500_VFO_ALL, TX500_ANTS},
        {MHz(18.068), MHz(18.168), TX500_ALL_MODES, W(1), W(10), TX500_VFO_ALL, TX500_ANTS},
        {MHz(21), MHz(21.45), TX500_ALL_MODES, W(1), W(10), TX500_VFO_ALL, TX500_ANTS},
        {MHz(24.89), MHz(24.99), TX500_ALL_MODES, W(1), W(10), TX500_VFO_ALL, TX500_ANTS},
        {MHz(26.065), MHz(29.7), TX500_ALL_MODES, W(1), W(10), TX500_VFO_ALL, TX500_ANTS},
        {MHz(50), MHz(54), TX500_ALL_MODES, W(1), W(7), TX500_VFO_ALL, TX500_ANTS},
        RIG_FRNG_END,
    }, /* tx range */

    .tuning_steps = {
        {RIG_MODE_CW | RIG_MODE_CWR, 1},
        {RIG_MODE_SSB | RIG_MODE_PKTUSB | RIG_MODE_CW | RIG_MODE_CWR, 10},
        {TX500_ALL_MODES, 100},
        {TX500_ALL_MODES, 500},
        {TX500_ALL_MODES, kHz(1)},
        {TX500_ALL_MODES, kHz(2.5)},
        {RIG_MODE_SSB | RIG_MODE_PKTUSB | RIG_MODE_AM | RIG_MODE_FM, kHz(5)},
        {RIG_MODE_AM, kHz(9)},
        {RIG_MODE_SSB | RIG_MODE_PKTUSB | RIG_MODE_FM, kHz(10)},
        {RIG_MODE_AM, kHz(20)},
        {RIG_MODE_FM, kHz(25)},
        RIG_TS_END,
    },

    /* mode/filter list, remember: order matters! */
    .filters = {
        {RIG_MODE_SSB, kHz(2.7)}, /* Normal */
        {RIG_MODE_SSB, kHz(2.4)}, /* Narrow */
        {RIG_MODE_SSB, kHz(2.05)},
        {RIG_MODE_SSB, kHz(3)}, /* Wide */
        {RIG_MODE_CW | RIG_MODE_CWR, Hz(200)}, /* Normal */
        {RIG_MODE_CW | RIG_MODE_CWR, Hz(100)}, /* Narrow */
        {RIG_MODE_CW | RIG_MODE_CWR, Hz(50)},
        {RIG_MODE_CW | RIG_MODE_CWR, Hz(300)}, /* Wide */
        {RIG_MODE_PKTUSB, kHz(3.1)}, /* Normal */
        {RIG_MODE_PKTUSB, kHz(2.05)}, /* Narrow */
        {RIG_MODE_PKTUSB, kHz(1.2)},
        {RIG_MODE_PKTUSB, Hz(500)},
        {RIG_MODE_AM, kHz(8.4)}, /* Normal */
        {RIG_MODE_AM, kHz(7.4)}, /* Narrow */
        {RIG_MODE_AM, kHz(6.8)},
        {RIG_MODE_AM, kHz(10)}, /* Wide */
        {RIG_MODE_FM, kHz(8.6)}, /* Normal */
        {RIG_MODE_FM, kHz(5.2)}, /* Narrow */
        {RIG_MODE_FM, kHz(4)},
        {RIG_MODE_FM, kHz(10)}, /* Wide */
        RIG_FLT_END,
    },

    .str_cal = TX500_STR_CAL,
    .swr_cal = TX500_SWR_CAL,
    .rfpower_meter_cal = TX500_RFPOWER_METER_CAL,

    .priv = (void *)& lab599_priv_caps,

    .rig_init = kenwood_init,
    .rig_open = kenwood_open,
    .rig_close = kenwood_close,
    .rig_cleanup = kenwood_cleanup,
    .set_freq =  kenwood_set_freq,
    .get_freq =  kenwood_get_freq,
    .get_rit =  kenwood_get_rit,
    .get_xit =  kenwood_get_xit,
    .set_mode =  kenwood_set_mode,
    .get_mode =  kenwood_get_mode,
    .set_vfo =  lab599_set_vfo,
    .get_vfo =  lab599_get_vfo,
    .set_split_vfo = tx500_set_split_vfo,
    .get_split_vfo = tx500_get_split_vfo,
    .get_dcd =  kenwood_get_dcd,
    .set_func =  lab599_set_func,
    .get_func =  lab599_get_func,
    .set_level =  lab599_set_level,
    .get_level =  lab599_get_level,
    .set_mem =  lab599_set_mem,
    .get_mem =  kenwood_get_mem,
    .get_info =  lab599_get_info,
    .set_ptt =  lab599_set_ptt,
    .get_ptt =  lab599_get_ptt,
    .set_channel = lab599_set_channel,
    .get_channel = lab599_get_channel,
    .set_clock = lab599_set_clock,
    .get_clock = lab599_get_clock,
    .set_parm = lab599_set_parm,
    .get_parm = lab599_get_parm,
    .vfo_op =  kenwood_vfo_op,
    .set_powerstat = kenwood_set_powerstat,
    .get_powerstat = kenwood_get_powerstat,
    .hamlib_check_rig_caps = HAMLIB_CHECK_RIG_CAPS
};

/*
 * Function definitions below
 */

static int tx500_set_split_vfo(RIG *rig, vfo_t rx_vfo, split_t split,
    vfo_t tx_vfo)
{
    struct kenwood_priv_data *priv = STATE(rig)->priv;
    vfo_t rx = rx_vfo;
    vfo_t tx;
    vfo_t dummy_tx;
    split_t dummy_split;
    char cmd[12];
    int retval;

    ENTERFUNC

    if (rx == RIG_VFO_CURR)
    {
        retval = lab599_read_routing(rig, &rx, &dummy_split, &dummy_tx);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }
    }

    if (split == RIG_SPLIT_OFF)
    {
        tx = rx;
    }
    else if (tx_vfo == RIG_VFO_CURR)
    {
        tx = lab599_other_vfo(rx);
    }
    else
    {
        tx = tx_vfo;
    }

    if ((rx != RIG_VFO_A && rx != RIG_VFO_B) ||
        (tx != RIG_VFO_A && tx != RIG_VFO_B) ||
        (split == RIG_SPLIT_ON && rx == tx))
    {
        rig_debug(RIG_DEBUG_ERR, "%s: unsupported vfo rx: '%u', tx: '%u'\n",
            __func__, rx, tx);
        RETURNFUNC(-RIG_EINVAL)
    }

    SNPRINTF(cmd, sizeof(cmd), "FR%d;FT%d", rx == RIG_VFO_B, tx == RIG_VFO_B)
    retval = kenwood_transaction(rig, cmd, NULL, 0);

    if (retval != RIG_OK)
    {
        RETURNFUNC(retval)
    }

    STATE(rig)->current_vfo = rx;

    priv->split = split;
    priv->tx_vfo = tx;
    CACHE(rig)->split = split;
    CACHE(rig)->split_vfo = tx;
    elapsed_ms(&CACHE(rig)->time_split, HAMLIB_ELAPSED_SET);

    RETURNFUNC(RIG_OK)
}

static int tx500_get_split_vfo(RIG *rig, vfo_t vfo, split_t *split,
    vfo_t *tx_vfo)
{
    (void)vfo;
    vfo_t rx;
    ENTERFUNC
    RETURNFUNC(lab599_read_routing(rig, &rx, split, tx_vfo))
}

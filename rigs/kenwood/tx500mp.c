/*
 *   Hamlib Lab599 backend - TX-500MP description (extracted from tx500.c)
 *   Copyright (c) 2026 by Sebbe Vandenborre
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

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

#include "cal.h"
#include "hamlib/rig.h"
#include "lab599.h"
#include "misc.h"

#define TX500MP_ALL_MODES (RIG_MODE_SSB|RIG_MODE_CW|RIG_MODE_CWR|RIG_MODE_AM|RIG_MODE_FM|RIG_MODE_PKTUSB)
#define TX500MP_FUNC_ALL (RIG_FUNC_NB|RIG_FUNC_NR|RIG_FUNC_ANF|RIG_FUNC_COMP|RIG_FUNC_VOX|RIG_FUNC_TONE|RIG_FUNC_TSQL|RIG_FUNC_MON|RIG_FUNC_LOCK|RIG_FUNC_TUNER)
#define TX500MP_LEVEL_ALL (RIG_LEVEL_PREAMP|RIG_LEVEL_ATT|RIG_LEVEL_NB|RIG_LEVEL_NR|RIG_LEVEL_COMP|RIG_LEVEL_VOXDELAY|RIG_LEVEL_VOXGAIN|RIG_LEVEL_SQL|RIG_LEVEL_AF|RIG_LEVEL_RF|RIG_LEVEL_RFPOWER|RIG_LEVEL_RFPOWER_METER|RIG_LEVEL_RFPOWER_METER_WATTS|RIG_LEVEL_MICGAIN|RIG_LEVEL_MONITOR_GAIN|RIG_LEVEL_KEYSPD|RIG_LEVEL_AGC|RIG_LEVEL_METER|RIG_LEVEL_RAWSTR|RIG_LEVEL_STRENGTH|RIG_LEVEL_SWR|RIG_LEVEL_ALC|RIG_LEVEL_VD_METER)
#define TX500MP_PARM_ALL (RIG_PARM_TIME)

#define TX500MP_MAINVFO (RIG_VFO_A)

#define TX500MP_VFO_ALL (TX500MP_MAINVFO|RIG_VFO_MEM)
#define TX500MP_VFO_OPS (RIG_OP_TUNE)
#define TX500MP_SCAN_OPS (RIG_SCAN_MEM|RIG_SCAN_STOP)
#define TX500MP_ANTS (RIG_ANT_1)

#define TX500MP_STR_CAL {2, {\
               {0, -54}, /* S0 */ \
               {24, 20}} /* S9+20 */ \
               }
#define TX500MP_SWR_CAL { 2, {\
               {0, 1.0f},\
               {24, 10.0f}}\
               }
#define TX500MP_RFPOWER_METER_CAL {2, {\
               {0, 0.0f},\
               {24, 12.0f}} /* 12 W */ \
               }

/* Function prototypes */
static int tx500mp_set_func(RIG *rig, vfo_t vfo, setting_t func, int status);
static int tx500mp_vfo_op(RIG *rig, vfo_t vfo, vfo_op_t op);

/*
 * 42 CTCSS sub-audible tones
 */
static tone_t tx500mp_ctcss_list[] =
{
     670,  693,  719,  744,  770,  797,  825,  854,  885,  915,  948,  974,
    1000, 1035, 1072, 1109, 1148, 1188, 1230, 1273, 1318, 1365, 1413, 1462,
    1514, 1567, 1622, 1679, 1738, 1799, 1862, 1928, 2035, 2065, 2107, 2181,
    2257, 2291, 2336, 2418, 2503, 2541,
    0,
};


/*
 * TX-500MP rig capabilities.
 *
 */
struct rig_caps tx500mp_caps =
{
    RIG_MODEL(RIG_MODEL_LAB599_TX500MP),
    .model_name = "TX-500MP",
    .mfg_name = "Lab599",
    .version = BACKEND_VER ".0",
    .copyright = "LGPL",
    .status = RIG_STATUS_STABLE,
    .rig_type = RIG_TYPE_TRANSCEIVER,
    .ptt_type = RIG_PTT_RIG,
    .dcd_type = RIG_DCD_RIG,
    .port_type = RIG_PORT_SERIAL,
    .serial_rate_min = 9600,
    .serial_rate_max = 9600,
    .serial_data_bits = 8,
    .serial_stop_bits = 1,
    .serial_parity = RIG_PARITY_NONE,
    .serial_handshake = RIG_HANDSHAKE_NONE,
    .write_delay = 0,
    .post_write_delay = 0,
    .timeout = 500,
    .retry = 10,
    .has_get_func = TX500MP_FUNC_ALL,
    .has_set_func = TX500MP_FUNC_ALL,
    .has_get_level = TX500MP_LEVEL_ALL,
    .has_set_level = RIG_LEVEL_SET(TX500MP_LEVEL_ALL),
    .has_get_parm = TX500MP_PARM_ALL,
    .has_set_parm = TX500MP_PARM_ALL,
    .level_gran = {
#include "level_gran_lab599.h"
    },
    .parm_gran = {},
    .vfo_ops = TX500MP_VFO_OPS,
    .scan_ops = TX500MP_SCAN_OPS,
    .ctcss_list = tx500mp_ctcss_list,
    .preamp = {LAB599_RIG_LEVEL_PREAMP_ON, RIG_DBLST_END},
    .attenuator = {LAB599_RIG_LEVEL_ATT_ON, RIG_DBLST_END},
    .max_ifshift = kHz(1),
    .targetable_vfo = RIG_TARGETABLE_FREQ,
    .transceive = RIG_TRN_RIG,
    .agc_level_count = LAB599_MAX_AGC_LEVELS,
    .agc_levels = {RIG_AGC_SLOW, RIG_AGC_MEDIUM, RIG_AGC_FAST, RIG_AGC_SUPERFAST},
    .bank_qty = 0,
    .chan_desc_sz = 3,

    .chan_list = {
        { LAB599_MIN_CHANNEL, LAB599_MAX_CHANNEL, RIG_MTYPE_MEM, LAB599_MEM_CAP},
        RIG_CHAN_END,
    },

    .rx_range_list1 = {
        {MHz(0.5), MHz(56), TX500MP_ALL_MODES, -1, -1, TX500MP_VFO_ALL, TX500MP_ANTS},
        RIG_FRNG_END,
    }, /* rx range */
    .tx_range_list1 = {
        {MHz(1.5), MHz(30), TX500MP_ALL_MODES, W(1), W(10), TX500MP_VFO_ALL, TX500MP_ANTS},
        {MHz(45), MHz(56), TX500MP_ALL_MODES, W(1), W(7), TX500MP_VFO_ALL, TX500MP_ANTS},
        RIG_FRNG_END,
    }, /* tx range */

    .tuning_steps = {
        {RIG_MODE_CW | RIG_MODE_CWR, 1},
        {TX500MP_ALL_MODES, 10},
        {TX500MP_ALL_MODES, 100},
        {TX500MP_ALL_MODES, kHz(1)},
        {TX500MP_ALL_MODES, kHz(10)},
        {TX500MP_ALL_MODES, kHz(100)},
        {TX500MP_ALL_MODES, MHz(1)},
        {RIG_MODE_SSB | RIG_MODE_AM | RIG_MODE_FM | RIG_MODE_PKTUSB, MHz(10)},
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

    .str_cal = TX500MP_STR_CAL,
    .swr_cal = TX500MP_SWR_CAL,
    .rfpower_meter_cal = TX500MP_RFPOWER_METER_CAL,

    .priv = (void *)& lab599_priv_caps,

    .rig_init = kenwood_init,
    .rig_open = kenwood_open,
    .rig_close = kenwood_close,
    .rig_cleanup = kenwood_cleanup,
    .set_freq = kenwood_set_freq,
    .get_freq = kenwood_get_freq,
    .set_mode = kenwood_set_mode,
    .get_mode = kenwood_get_mode,
    .set_vfo = lab599_set_vfo,
    .get_vfo = lab599_get_vfo,
    .set_ctcss_sql = kenwood_set_ctcss_sql,
    .get_ctcss_sql = kenwood_get_ctcss_sql,
    .get_dcd = kenwood_get_dcd,
    .set_func = tx500mp_set_func,
    .get_func = lab599_get_func,
    .set_level = lab599_set_level,
    .get_level = lab599_get_level,
    .set_mem = lab599_set_mem,
    .get_mem = kenwood_get_mem,
    .get_info = lab599_get_info,
    .set_ptt = lab599_set_ptt,
    .get_ptt = lab599_get_ptt,
    .set_channel = lab599_set_channel,
    .get_channel = lab599_get_channel,
    .set_clock = lab599_set_clock,
    .get_clock = lab599_get_clock,
    .set_parm = lab599_set_parm,
    .get_parm = lab599_get_parm,
    .vfo_op = tx500mp_vfo_op,
    .set_powerstat = kenwood_set_powerstat,
    .get_powerstat = kenwood_get_powerstat,
    .hamlib_check_rig_caps = HAMLIB_CHECK_RIG_CAPS
};

/*
 * Function definitions below
 */

static int tx500mp_vfo_op(RIG *rig, vfo_t vfo, vfo_op_t op)
{
    (void)vfo;
    ENTERFUNC;

    if (RIG_OP_TUNE == op)
    {
        RETURNFUNC(kenwood_transaction(rig, "AC011", NULL, 0))
    }

    rig_debug(RIG_DEBUG_ERR, "%s: unsupported vfo operation '%d'\n",
        __func__, op);
    RETURNFUNC(-RIG_EINVAL)
}

static int tx500mp_set_func(RIG *rig, vfo_t vfo, setting_t func, int status)
{
    char cmd[6];

    ENTERFUNC

    if (RIG_FUNC_TUNER == func)
    {
        SNPRINTF(cmd, sizeof(cmd), "AC0%c0", status != 0 ? '1' : '0')
        RETURNFUNC(kenwood_transaction(rig, cmd, NULL, 0))
    }

    RETURNFUNC(lab599_set_func(rig, vfo, func, status))
}

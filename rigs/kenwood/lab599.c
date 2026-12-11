/*
 *   Hamlib Lab599 backend - support extensions to Kenwood commands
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
#include "lab599.h"
#include "misc.h"


#define LAB599_TX500_HAM_ID "500"
#define LAB599_TX500_PRO_ID "501"
#define LAB599_TX500_ALTAY_ID "502"
#define LAB599_TX500MP_ID "505"
#define LAB599_TS2000_ID "019"

static struct
{
    enum agc_level_e agc_level;
    int lab599_agc_level;
} lab599_agc_table[LAB599_MAX_AGC_LEVELS] =
{
    {RIG_AGC_SLOW, 1},
    {RIG_AGC_MEDIUM, 3},
    {RIG_AGC_FAST, 5},
    {RIG_AGC_SUPERFAST, 10}
};

/*
 * Function definitions below
 */

const char* lab599_get_info(RIG *rig)
{
    char buf[6];
    int retval;
    const char* model_id;

    ENTERFUNC

    retval = kenwood_safe_transaction(rig, "ID", buf, sizeof(buf), 5);

    if (retval != RIG_OK)
    {
        return "Unknown rig";
    }

    model_id = buf + 2;

    if (strcmp(LAB599_TX500_HAM_ID, model_id) == 0)
    {
        return "TX-500 HAM";
    }

    if (strcmp(LAB599_TX500_PRO_ID, model_id) == 0)
    {
        return "TX-500 PRO";
    }

    if (strcmp(LAB599_TX500_ALTAY_ID, model_id) == 0)
    {
        return "TX-500 ALTAY";
    }

    if (strcmp(LAB599_TX500MP_ID, model_id) == 0)
    {
        return "TX-500MP";
    }

    if (strcmp(LAB599_TS2000_ID, model_id) == 0)
    {
        return "TS2000 compatibility mode";
    }

    return "Unknown rig";
}

int lab599_set_clock(RIG *rig, int year, int month, int day, int hour,
    int min, int sec, double msec, int utc_offset)
{
    // Not supported
    (void)year;
    (void)month;
    (void)day;
    (void)msec;
    (void)utc_offset;

    char cmd[11];
    ENTERFUNC

    SNPRINTF(cmd, sizeof(cmd), "TM%02d:%02d:%02d", hour, min, sec);

    RETURNFUNC(kenwood_transaction(rig, cmd, NULL, 0))
}

int lab599_get_clock(RIG *rig, int *year, int *month, int *day,
    int *hour, int *min, int *sec, double *msec, int *utc_offset)
{
    char buf[11];
    int retval;
    char *end;
    ENTERFUNC

    retval = kenwood_safe_transaction(rig, "TM", buf, sizeof(buf), 10);

    if (retval != RIG_OK)
    {
        RETURNFUNC(retval);
    }

    *hour = (int) strtol(buf + 2, &end, 10); /* +2 skips 'TM' */
    *min = (int) strtol(end + 1, &end, 10); /* +1 skips ':' */
    *sec = (int) strtol(end + 1, NULL, 10); /* +1 skips ':' */

    // Not supported
    *year = 0;
    *month = 0;
    *day = 0;
    *msec = 0;
    *utc_offset = 0;

    RETURNFUNC(retval);
}

int lab599_set_mem(RIG *rig, vfo_t vfo, int ch)
{
    (void)vfo;
    char cmd[6];
    ENTERFUNC;

    SNPRINTF(cmd, sizeof(cmd), "MC0%02d", ch);

    char buf[6];
    RETURNFUNC(kenwood_transaction(rig, cmd, buf, sizeof(buf)))
}

int lab599_set_ptt(RIG* rig, vfo_t vfo, ptt_t ptt)
{
    (void)vfo;
    int retval;

    ENTERFUNC

    switch (ptt)
    {
    case RIG_PTT_ON:
    case RIG_PTT_ON_MIC:
    case RIG_PTT_ON_DATA:
    {
        retval = kenwood_transaction(rig, "TX", NULL, 0);
        break;
    }
    case RIG_PTT_OFF:
    {
        retval = kenwood_transaction(rig, "RX", NULL, 0);
        break;
    }
    default:
    {
        rig_debug(RIG_DEBUG_ERR, "%s: unsupported PTT status '%d'\n",
            __func__, ptt);
        RETURNFUNC(-RIG_EINVAL)
    }
    }

    RETURNFUNC(retval)
}

int lab599_get_ptt(RIG *rig, vfo_t, ptt_t *ptt)
{
    int retval;
    char buf[4];

    ENTERFUNC

    retval = kenwood_safe_transaction(rig, "PT", buf, sizeof(buf), 3);

    if (retval != RIG_OK)
    {
        RETURNFUNC(retval)
    }

    *ptt = buf[2] == '0' ? RIG_PTT_OFF : RIG_PTT_ON;

    RETURNFUNC(RIG_OK)
}

int lab599_set_channel(RIG *rig, vfo_t vfo, const channel_t *chan)
{
    (void)vfo;
    char mode;
    char cmd[60];

    ENTERFUNC

    if (chan->channel_num < LAB599_MIN_CHANNEL
        || chan->channel_num > LAB599_MAX_CHANNEL)
    {
        rig_debug(RIG_DEBUG_ERR, "%s: unsupported channel number '%d'\n",
            __func__, chan->channel_num);
        RETURNFUNC(-RIG_EINVAL)
    }

    mode = rmode2kenwood(chan->mode, lab599_mode_table);

    if (mode < 0)
    {
        rig_debug(RIG_DEBUG_ERR, "%s: unsupported mode '%s'\n",
                  __func__, rig_strrmode(chan->mode));
        RETURNFUNC(-RIG_EINVAL)
    }

    int preamp_att_setting;
    int preamp_lvl = chan->levels[rig_setting2idx(RIG_LEVEL_PREAMP)].i;
    int att_lvl = chan->levels[rig_setting2idx(RIG_LEVEL_ATT)].i;

    if (preamp_lvl == LAB599_RIG_LEVEL_PREAMP_ON)
    {
        preamp_att_setting = 1; /* PREAMP ON */
    }
    else if (att_lvl == LAB599_RIG_LEVEL_ATT_ON)
    {
        preamp_att_setting = 2; /* ATT ON */
    }
    else
    {
        preamp_att_setting = 0; /* OFF */
    }

    SNPRINTF(cmd, sizeof(cmd),
        "MW00%02d%011"PRIfreq"%d%d"
        "0000000000000000000000" /* 22 zeroes */
        "        ",              /* 8 spaces */
        chan->channel_num,
        chan->freq,
        mode,
        preamp_att_setting);

    RETURNFUNC(kenwood_transaction(rig, cmd, NULL, 0))
}

int lab599_get_channel(RIG *rig, vfo_t vfo, channel_t *chan, int read_only)
{
    (void)vfo;
    int retval;
    char cmd[10];
    char buf[60];

    ENTERFUNC

    if (chan->channel_num < LAB599_MIN_CHANNEL
        || chan->channel_num > LAB599_MAX_CHANNEL)
    {
        rig_debug(RIG_DEBUG_ERR, "%s: unsupported channel number '%d'\n",
            __func__, chan->channel_num);
        RETURNFUNC(-RIG_EINVAL)
    }

    SNPRINTF(cmd, sizeof(cmd), "MR00%02d", chan->channel_num);

    retval = kenwood_safe_transaction(rig, cmd, buf, sizeof(buf), 49);

    if (retval != RIG_OK)
    {
        RETURNFUNC(retval)
    }

    int channel_num;
    freq_t freq;
    int mode;
    int preamp_att_setting;

    int result = sscanf(buf, "MR00%02d%011"SCNfreq"%1d%1d",
        &channel_num,
        &freq,
        &mode,
        &preamp_att_setting);

    if (result != 4)
    {
        rig_debug(RIG_DEBUG_ERR, "%s: unsupported msg '%s'\n",
            __func__, buf);
        RETURNFUNC(-RIG_EPROTO)
    }

    chan->channel_num = channel_num;
    chan->freq = freq;
    chan->mode = kenwood2rmode((char) mode, lab599_mode_table);

    if (preamp_att_setting == 1)
    {
        chan->levels[rig_setting2idx(RIG_LEVEL_PREAMP)].i =
            LAB599_RIG_LEVEL_PREAMP_ON;
        chan->levels[rig_setting2idx(RIG_LEVEL_ATT)].i = 0;
    }
    else if (preamp_att_setting == 2)
    {
        chan->levels[rig_setting2idx(RIG_LEVEL_PREAMP)].i = 0;
        chan->levels[rig_setting2idx(RIG_LEVEL_ATT)].i =
            LAB599_RIG_LEVEL_ATT_ON;
    }
    else
    {
        chan->levels[rig_setting2idx(RIG_LEVEL_PREAMP)].i = 0;
        chan->levels[rig_setting2idx(RIG_LEVEL_ATT)].i = 0;
    }

    if (read_only == 0)
    {
        RETURNFUNC(lab599_set_mem(rig, vfo, channel_num))
    }

    RETURNFUNC(retval)
}

int lab599_set_level(RIG *rig, vfo_t vfo, setting_t level, value_t val)
{
    char cmd[10];
    int new_level;
    gran_t *level_info;

    ENTERFUNC

    /* Check input parameter against level_gran limits */
    int result = check_level_param(rig, level, val, &level_info);

    if (result != RIG_OK)
    {
        RETURNFUNC(result)
    }

    switch (level)
    {
    case RIG_LEVEL_PREAMP:
    {
        if (val.i != 0 && val.i != LAB599_RIG_LEVEL_PREAMP_ON)
        {
            RETURNFUNC(-RIG_EINVAL)
        }

        SNPRINTF(cmd, sizeof(cmd), "PA%c", val.i ? '1' : '0')
        break;
    }
    case RIG_LEVEL_ATT:
    {
        if (val.i != 0 && val.i != LAB599_RIG_LEVEL_ATT_ON)
        {
            RETURNFUNC(-RIG_EINVAL)
        }

        SNPRINTF(cmd, sizeof(cmd), "RA0%c", val.i ? '1' : '0')
        break;
    }
    case RIG_LEVEL_NB:
    {
        new_level = (int) (val.f * 100);
        SNPRINTF(cmd, sizeof(cmd), "NL%03d", new_level)
        break;
    }
    case RIG_LEVEL_NR:
    {
        new_level = (int) (val.f * 100);
        SNPRINTF(cmd, sizeof(cmd), "RL%03d", new_level)
        break;
    }
    case RIG_LEVEL_COMP:
    {
        new_level = (int) (val.f * 100);
        SNPRINTF(cmd, sizeof(cmd), "PL%03d", new_level)
        break;
    }
    case RIG_LEVEL_VOXDELAY:
    {
        new_level = val.i;
        // Raw value is in milliseconds
        SNPRINTF(cmd, sizeof(cmd), "VD%04d", new_level * 100);
        break;
    }
    case RIG_LEVEL_VOXGAIN:
    {
        new_level = (int) (val.f * 100);
        SNPRINTF(cmd, sizeof(cmd), "VG%03d", new_level)
        break;
    }
    case RIG_LEVEL_SQL:
    {
        new_level = (int) (val.f * 100);
        SNPRINTF(cmd, sizeof(cmd), "SQ0%03d", new_level)
        break;
    }
    case RIG_LEVEL_AF:
    {
        new_level = (int) (val.f * 250);
        SNPRINTF(cmd, sizeof(cmd), "AG0%03d", new_level)
        break;
    }
    case RIG_LEVEL_RF:
    {
        new_level = (int) (val.f * 100);
        SNPRINTF(cmd, sizeof(cmd), "RG%03d", new_level)
        break;
    }
    case RIG_LEVEL_RFPOWER:
    {
        new_level = (int) (val.f * 100);
        SNPRINTF(cmd, sizeof(cmd), "PC%03d", new_level)
        break;
    }
    case RIG_LEVEL_MICGAIN:
    {
        new_level = (int) (val.f * 100);
        SNPRINTF(cmd, sizeof(cmd), "MG%03d", new_level)
        break;
    }
    case RIG_LEVEL_MONITOR_GAIN:
    {
        new_level = (int) (val.f * 250);
        SNPRINTF(cmd, sizeof(cmd), "ML%03d", new_level)
        break;
    }
    case RIG_LEVEL_AGC:
    {
        new_level = -1;
        for (size_t i = 0; i < LAB599_MAX_AGC_LEVELS; i++)
        {
            if (lab599_agc_table[i].agc_level == val.i)
            {
                new_level = lab599_agc_table[i].lab599_agc_level;
                break;
            }
        }

        if (new_level == -1)
        {
            rig_debug(RIG_DEBUG_ERR, "%s: unsupported agc '%d'",
                __func__, val.i);
            RETURNFUNC(-RIG_EINVAL)
        }

        SNPRINTF(cmd, sizeof(cmd), "GT%03d", new_level)
        break;
    }
    case RIG_LEVEL_METER:
    {
        switch (val.i)
        {
        case RIG_METER_PO:
            new_level = 0;
            break;
        case RIG_METER_SWR:
            new_level = 1;
            break;
        case RIG_METER_ALC:
            new_level = 3;
            break;
        default:
            rig_debug(RIG_DEBUG_ERR, "%s: unsupported meter '%d'\n",
                __func__, val.i);
            RETURNFUNC(-RIG_EINVAL)
        }
        SNPRINTF(cmd, sizeof(cmd), "RM%d", new_level)
        break;
    }
    case RIG_LEVEL_KEYSPD:
    {
        new_level = val.i * 5; // WPM to CPM
        SNPRINTF(cmd, sizeof(cmd), "KS%03d", new_level)
        break;
    }
    default:
    {
        RETURNFUNC(kenwood_set_level(rig, vfo, level, val))
    }
    }

    RETURNFUNC(kenwood_transaction(rig, cmd, NULL, 0))
}

int lab599_get_level(RIG *rig, vfo_t vfo, setting_t level, value_t *val)
{
    int retval;
    char buf[10];
    int rawval;

    ENTERFUNC

    switch (level)
    {
    case RIG_LEVEL_PREAMP:
    {
        retval = kenwood_safe_transaction(rig, "PA", buf, sizeof(buf), 4);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->i = buf[2] == '1' ? LAB599_RIG_LEVEL_PREAMP_ON : 0;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_ATT:
    {
        retval = kenwood_safe_transaction(rig, "RA", buf, sizeof(buf), 6);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->i = buf[3] == '1' ? LAB599_RIG_LEVEL_ATT_ON : 0;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_NB:
    {
        retval = kenwood_safe_transaction(rig, "NL", buf, sizeof(buf), 5);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = (float) strtol(buf + 2, NULL, 10) / 100.0f;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_NR:
    {
        retval = kenwood_safe_transaction(rig, "RL", buf, sizeof(buf), 5);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = (float) strtol(buf + 2, NULL, 10) / 100.0f;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_COMP:
    {
        retval = kenwood_safe_transaction(rig, "PL", buf, sizeof(buf), 5);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = (float) strtol(buf + 2, NULL, 10) / 100.0f;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_VOXGAIN:
    {
        retval = kenwood_safe_transaction(rig, "VG", buf, sizeof(buf), 5);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = (float) strtol(buf + 2, NULL, 10) / 100.0f;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_SQL:
    {
        retval = kenwood_safe_transaction(rig, "SQ", buf, sizeof(buf), 6);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = (float) strtol(buf + 3, NULL, 10) / 100.0f;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_AF:
    {
        retval = kenwood_safe_transaction(rig, "AG0", buf, sizeof(buf), 6);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = (float) strtol(buf + 3, NULL, 10) / 250.0f;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_RF:
    {
        retval = kenwood_safe_transaction(rig, "RG", buf, sizeof(buf), 5);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = (float) strtol(buf + 2, NULL, 10) / 100.0f;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_RFPOWER:
    {
        retval = kenwood_safe_transaction(rig, "PC", buf, sizeof(buf), 5);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = (float) strtol(buf + 2, NULL, 10) / 100.0f;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_RFPOWER_METER:
    case RIG_LEVEL_RFPOWER_METER_WATTS:
    case RIG_LEVEL_STRENGTH:
    case RIG_LEVEL_RAWSTR:
    {
        retval = kenwood_safe_transaction(rig, "SM", buf, sizeof(buf), 7);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        rawval = (int) strtol(buf + 3, NULL, 10);
        if (level == RIG_LEVEL_RFPOWER_METER)
        {
            val->f = rig_raw2val_float(rawval, &rig->caps->rfpower_meter_cal) / 10;
        }
        else if (level == RIG_LEVEL_RFPOWER_METER_WATTS)
        {
            val->f = rig_raw2val_float(rawval, &rig->caps->rfpower_meter_cal);
        }
        else if (level == RIG_LEVEL_STRENGTH)
        {
            val->i = (int) rig_raw2val(rawval, &rig->caps->str_cal);
        }
        else if (level == RIG_LEVEL_RAWSTR)
        {
            val->i = rawval;
        }
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_MICGAIN:
    {
        retval = kenwood_safe_transaction(rig, "MG", buf, sizeof(buf), 5);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = (float) strtol(buf + 2, NULL, 10) / 100.0f;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_MONITOR_GAIN:
    {
        retval = kenwood_safe_transaction(rig, "ML", buf, sizeof(buf), 5);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = (float) strtol(buf + 2, NULL, 10) / 250.0f;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_AGC:
    {
        retval = kenwood_safe_transaction(rig, "GT", buf, sizeof(buf), 5);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        int agc_level = (int) strtol(buf + 2, NULL, 10);
        int best_i = 0;
        for (int i = 0; i < LAB599_MAX_AGC_LEVELS; i++)
        {
            int best_level = lab599_agc_table[best_i].lab599_agc_level;
            int lab599_agc_level = lab599_agc_table[i].lab599_agc_level;
            if (abs(lab599_agc_level - agc_level) <= abs(best_level - agc_level))
            {
                best_i = i;
            }
        }
        val->i = lab599_agc_table[best_i].agc_level;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_METER:
    {
        retval = kenwood_safe_transaction(rig, "RM", buf, sizeof(buf), 7);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        int meter_nr = buf[2] - '0';
        switch (meter_nr)
        {
        case 0:
            val->i = RIG_METER_PO;
            break;
        case 1:
            val->i = RIG_METER_SWR;
            break;
        case 3:
            val->i = RIG_METER_ALC;
            break;
        default:
            rig_debug(RIG_DEBUG_ERR, "%s: unsupported meter '%d'\n",
                      __func__, meter_nr);
            RETURNFUNC(-RIG_EPROTO)
        }
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_SWR:
    {
        // Set meter
        retval = kenwood_transaction(rig, "RM1", NULL, 0);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        // Read meter
        retval = kenwood_safe_transaction(rig, "RM", buf, sizeof(buf), 7);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        rawval = (int) strtol(buf + 3, NULL, 10);
        val->f = rig_raw2val_float(rawval, &rig->caps->swr_cal);
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_ALC:
    {
        // Set meter
        retval = kenwood_transaction(rig, "RM3", NULL, 0);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        // Read meter
        retval = kenwood_safe_transaction(rig, "RM", buf, sizeof(buf), 7);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = (float) strtol(buf + 3, NULL, 10) / 30.0f;
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_VD_METER:
    {
        retval = kenwood_safe_transaction(rig, "VL", buf, sizeof(buf), 7);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->f = strtof(buf + 2, NULL);
        RETURNFUNC(retval)
    }
    case RIG_LEVEL_KEYSPD:
    {
        retval = kenwood_safe_transaction(rig, "KS", buf, sizeof(buf), 5);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->i = (int) (strtol(buf + 2, NULL, 10) / 5);
        RETURNFUNC(retval)
    }
    default:
    {
        RETURNFUNC(kenwood_get_level(rig, vfo, level, val))
    }
    }
}

int lab599_set_func(RIG *rig, vfo_t vfo, setting_t func, int status)
{
    char cmd[6];

    ENTERFUNC

    switch (func)
    {
    case RIG_FUNC_MON:
    {
        // '0' == enable
        SNPRINTF(cmd, sizeof(cmd), "MO%c", status != 0 ? '0' : '1')
        break;
    }
    case RIG_FUNC_LOCK:
    {
        SNPRINTF(cmd, sizeof(cmd), "LK%c0", status != 0 ? '1' : '0')
        break;
    }
    default:
    {
        RETURNFUNC(kenwood_set_func(rig, vfo, func, status))
    }
    }

    RETURNFUNC(kenwood_transaction(rig, cmd, NULL, 0))
}

int lab599_get_func(RIG *rig, vfo_t vfo, setting_t func, int *status)
{
    char buf[20];
    int retval;

    ENTERFUNC

    switch (func)
    {
    case RIG_FUNC_MON:
    {
        int mute = 0;
        retval = get_kenwood_func(rig, "MO", &mute);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        *status = !mute;
        RETURNFUNC(retval)
    }
    case RIG_FUNC_LOCK:
    {
        retval = kenwood_safe_transaction(rig, "LK", buf, sizeof(buf), 4);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        *status = buf[2] - '0';
        RETURNFUNC(retval)
    }
    default:
    {
        RETURNFUNC(kenwood_get_func(rig, vfo, func, status))
    }
    }
}

int lab599_set_parm(RIG *rig, setting_t parm, value_t val)
{
    ENTERFUNC

    if (RIG_PARM_TIME == parm)
    {
        int t = val.i;

        if (t < 0 || t >= 86400)
        {
            rig_debug(RIG_DEBUG_ERR, "%s: unsupported time '%d'\n",
                __func__, t);
            RETURNFUNC(-RIG_EINVAL)
        }

        int hours = t / 3600;
        int minutes = t % 3600 / 60;
        int seconds = t % 60;

        RETURNFUNC(lab599_set_clock(rig, 0, 0, 0, hours, minutes, seconds,
            0, 0))
    }

    rig_debug(RIG_DEBUG_ERR, "%s: unsupported parameter '%"PRIll"'\n",
          __func__, (int64_t) parm);
    RETURNFUNC(-RIG_EINVAL)
}

int lab599_get_parm(RIG *rig, setting_t parm, value_t *val)
{
    int retval;

    ENTERFUNC

    if (RIG_PARM_TIME == parm)
    {
        int hours;
        int minutes;
        int seconds;

        // Not supported
        int year;
        int month;
        int day;
        double msec;
        int utc_offset;

        retval = lab599_get_clock(rig, &year, &month, &day, &hours, &minutes,
            &seconds, &msec, &utc_offset);

        if (retval != RIG_OK)
        {
            RETURNFUNC(retval)
        }

        val->i = hours * 3600 + minutes * 60 + seconds;

        RETURNFUNC(retval);
    }

    rig_debug(RIG_DEBUG_ERR, "%s: unsupported parameter '%"PRIll"'\n",
          __func__, (int64_t) parm);
    RETURNFUNC(-RIG_EINVAL)
}

int lab599_set_vfo(RIG *rig, vfo_t vfo)
{
    vfo_t rx;
    vfo_t tx;
    split_t split;
    char cmd[12];
    int retval;

    ENTERFUNC

    if (vfo == RIG_VFO_CURR)
    {
        rig_set_current_vfo_state(rig, RIG_VFO_CURR);
        RETURNFUNC(RIG_OK)
    }

    if (vfo != RIG_VFO_A && vfo != RIG_VFO_B && vfo != RIG_VFO_MEM)
    {
        rig_debug(RIG_DEBUG_ERR, "%s: unsupported vfo '%u'\n",
            __func__, vfo);
        RETURNFUNC(-RIG_EINVAL)
    }

    if (rig->caps->rig_model == RIG_MODEL_LAB599_TX500MP && vfo == RIG_VFO_B)
    {
        rig_debug(RIG_DEBUG_ERR, "%s: unsupported vfo '%u' for rig '%u'\n",
            __func__, vfo, rig->caps->rig_model);
        RETURNFUNC(-RIG_EINVAL)
    }

    retval = lab599_read_routing(rig, &rx, &split, &tx);

    if (retval != RIG_OK)
    {
        RETURNFUNC(retval)
    }

    // split: swap TX VFO and RX VFO
    // simplex: TX VFO == RX VFO
    vfo_t new_tx = split == RIG_SPLIT_ON && vfo != RIG_VFO_MEM
                    ? lab599_other_vfo(vfo)
                    : vfo;

    SNPRINTF(cmd, sizeof(cmd), "FR%d;FT%d",
        vfo == RIG_VFO_A ? 0 : vfo == RIG_VFO_B ? 1 : 2,
        new_tx == RIG_VFO_A ? 0 : new_tx == RIG_VFO_B ? 1 : 2)
    retval = kenwood_transaction(rig, cmd, NULL, 0);

    if (retval != RIG_OK)
    {
        RETURNFUNC(retval)
    }

    rig_set_current_vfo_state(rig, vfo);

    RETURNFUNC(RIG_OK)
}

int lab599_get_vfo(RIG *rig, vfo_t *vfo)
{
    split_t split;
    vfo_t tx;
    ENTERFUNC
    RETURNFUNC(lab599_read_routing(rig, vfo, &split, &tx))
}

int lab599_read_routing(RIG *rig, vfo_t *rx, split_t *split, vfo_t *tx)
{
    struct kenwood_priv_data *priv = STATE(rig)->priv;
    bool transmitting;
    vfo_t vfo_status;

    // Populate priv->info with transceiver status
    int retval = kenwood_get_if(rig);

    if (retval != RIG_OK)
    {
        return retval;
    }

    // VFO A / VFO B / memory
    switch (priv->info[30])
    {
    case '0':
        {
            vfo_status = RIG_VFO_A;
            break;
        }
    case '1':
        {
            vfo_status = RIG_VFO_B;
            break;
        }
    case '2':
        {
            vfo_status = RIG_VFO_MEM;
            break;
        }
    default:
        {
            return -RIG_EPROTO;
        }
    }

    // 0 -- simplex; 1 -- split
    *split = priv->info[32] == '1' ? RIG_SPLIT_ON : RIG_SPLIT_OFF;

    // 0 -- RX; 1 -- TX
    transmitting = priv->info[28] == '1';

    if (vfo_status == RIG_VFO_MEM || *split == RIG_SPLIT_OFF)
    {
        *rx = *tx = vfo_status;
    }
    else if (transmitting)
    {
        *tx = vfo_status;
        *rx = lab599_other_vfo(vfo_status);
    }
    else
    {
        *rx = vfo_status;
        *tx = lab599_other_vfo(vfo_status);
    }

    priv->split = *split;
    priv->tx_vfo = *tx;
    rig_set_split_routing_state(rig, *split, *rx, *tx);

    return RIG_OK;
}

vfo_t lab599_other_vfo(vfo_t v)
{
    return v == RIG_VFO_A ? RIG_VFO_B : RIG_VFO_A;
}
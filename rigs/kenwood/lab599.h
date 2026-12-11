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

#ifndef _LAB599_H
#define _LAB599_H 1

#include "hamlib/rig.h"
#include "kenwood.h"

#define LAB599_MAX_AGC_LEVELS 4

// dB
#define LAB599_RIG_LEVEL_PREAMP_ON 18
#define LAB599_RIG_LEVEL_ATT_ON 20

#define LAB599_MIN_CHANNEL 0
#define LAB599_MAX_CHANNEL 99

// memory capabilities
#define LAB599_MEM_CAP {    \
.bank_num = 1,           \
.freq = 1,               \
.mode = 1,               \
.levels=RIG_LEVEL_PREAMP|RIG_LEVEL_ATT \
}

static rmode_t lab599_mode_table[KENWOOD_MODE_TABLE_MAX] =
{
    [0] = RIG_MODE_NONE,
    [1] = RIG_MODE_LSB,
    [2] = RIG_MODE_USB,
    [3] = RIG_MODE_CW,
    [4] = RIG_MODE_FM,
    [5] = RIG_MODE_AM,
    [6] = RIG_MODE_PKTUSB, /* DIG mode */
    [7] = RIG_MODE_CWR,
};

static struct kenwood_priv_caps lab599_priv_caps =
{
    .cmdtrm = EOM_KEN,
    .mode_table = lab599_mode_table,
};

/* Function prototypes */
const char* lab599_get_info(RIG *rig);
int lab599_set_ptt(RIG *rig, vfo_t vfo, ptt_t ptt);
int lab599_get_ptt(RIG *rig, vfo_t vfo, ptt_t *ptt);
int lab599_set_channel(RIG *rig, vfo_t vfo, const channel_t *chan);
int lab599_get_channel(RIG *rig, vfo_t vfo, channel_t *chan,
    int read_only);
int lab599_set_level(RIG *rig, vfo_t vfo, setting_t level, value_t val);
int lab599_get_level(RIG *rig, vfo_t vfo, setting_t level, value_t *val);
int lab599_set_clock(RIG *rig, int year, int month, int day, int hour,
    int min, int sec, double msec, int utc_offset);
int lab599_get_clock(RIG *rig, int *year, int *month, int *day,
    int *hour, int *min, int *sec, double *msec, int *utc_offset);
int lab599_set_func(RIG *rig, vfo_t vfo, setting_t func, int status);
int lab599_get_func(RIG *rig, vfo_t vfo, setting_t func, int *status);
int lab599_set_parm(RIG *rig, setting_t parm, value_t val);
int lab599_get_parm(RIG *rig, setting_t parm, value_t *val);
int lab599_set_mem(RIG *rig, vfo_t vfo, int ch);
int lab599_set_vfo(RIG *rig, vfo_t vfo);
int lab599_get_vfo(RIG *rig, vfo_t *vfo);
int lab599_read_routing(RIG *rig, vfo_t *rx, split_t *split, vfo_t *tx);
vfo_t lab599_other_vfo(vfo_t v);

#endif //_LAB599_H

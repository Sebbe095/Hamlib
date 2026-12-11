        // Once included these values can be overridden in the back-end
        /* raw data */
        [LVL_RAWSTR]        = { .min = { .i = 0 },     .max = { .i = 24 },   .step = { .i = 1 } },
        /* levels with dB units */
        [LVL_PREAMP]        = { .min = { .i = 0 },     .max = { .i = 18 },   .step = { .i = 18 } },
        [LVL_ATT]           = { .min = { .i = 0 },     .max = { .i = 20 },   .step = { .i = 20 } },
        [LVL_STRENGTH]      = { .min = { .i = -54 },   .max = { .i = 60 },   .step = { .i = 1 } },
        /* levels with WPM units */
        [LVL_KEYSPD]        = { .min = { .i = 2 },     .max = { .i = 60 },   .step = { .i = 1 } },
        /* levels with time units */
        [LVL_VOXDELAY]      = { .min = { .i = 1 },     .max = { .i = 99 },  .step = { .i = 1 } },
        [LVL_BKIN_DLYMS]    = { .min = { .i = 1 },     .max = { .i = 99 },  .step = { .i = 1 } },
        /* level with misc units */
        [LVL_SWR]           = { .min = { .f = 1 },     .max = { .f = 10.0 },  .step = { .f = 1.0f/10.0f } },
        [LVL_VD_METER]      = { .min = { .f = 0 },    .max = { .f = 20.0 },    .step = { .f = 1.0f/100.0f } },
        [LVL_RFPOWER_METER_WATTS] = { .min = { .f = 1 },    .max = { .f = 12.0 },    .step = { .f = 1.0f/2.0f } },
        /* levels with 0-1 values -- increment based on rig's range */
        [LVL_NR]            = { .min = { .f = .01 },     .max = { .f = 1 },    .step = { .f = 1.0f/100.0f } },
        [LVL_NB]            = { .min = { .f = .3 },     .max = { .f = 1 },    .step = { .f = 1.0f/100.0f } },
        [LVL_AF]            = { .min = { .f = 0 },     .max = { .f = 1 },    .step = { .f = 1.0f/250.0f } },
        [LVL_RF]            = { .min = { .f = 0 },     .max = { .f = 1 },    .step = { .f = 1.0f/100.0f } },
        [LVL_RFPOWER]       = { .min = { .f = .1 },   .max = { .f = 1 },    .step = { .f = 1.0f/100.0f } },
        [LVL_RFPOWER_METER] = { .min = { .f = .1 },    .max = { .f = 1 },    .step = { .f = 1.0f/24.0f } },
        [LVL_SQL]           = { .min = { .f = 0 },    .max = { .f = 1 },    .step = { .f = 1.0f/100.0f } },
        [LVL_MICGAIN]       = { .min = { .f = .01 },    .max = { .f = 1 },    .step = { .f = 1.0f/100.0f } },
        [LVL_MONITOR_GAIN]  = { .min = { .f = 0 },    .max = { .f = 1 },    .step = { .f = 1.0f/250.0f } },
        [LVL_COMP]          = { .min = { .f = .01 },    .max = { .f = 1 },    .step = { .f = 1.0f/100.0f } },
        [LVL_VOXGAIN]       = { .min = { .f = .01 },    .max = { .f = 1 },    .step = { .f = 1.0f/100.0f } },
        [LVL_ALC]           = { .min = { .f = 0 },    .max = { .f = 1 },    .step = { .f = 1.0f/30.0f } },


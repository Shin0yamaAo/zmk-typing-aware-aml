// SPDX-License-Identifier: MIT
#pragma once
#include <zephyr/kernel.h>
#include "model.h"

#define SENSOR_NODE DT_COMPAT_GET_ANY_STATUS_OKAY(typing_aware_aml)
#define OPT(field) DT_PROP(SENSOR_NODE, field)
BUILD_ASSERT(DT_NUM_INST_STATUS_OKAY(typing_aware_aml) == 1, "Use a single detector");
#define HOST_SIDE (!IS_ENABLED(CONFIG_ZMK_SPLIT) || IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL))
void taa_consume(struct sample input);

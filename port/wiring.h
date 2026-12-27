// SPDX-License-Identifier: MIT
#pragma once
#include <zephyr/kernel.h>
#include "model.h"

#define TAA_SENSOR_NODE DT_COMPAT_GET_ANY_STATUS_OKAY(typing_aware_aml)
#define TAA_OPT(field) DT_PROP(TAA_SENSOR_NODE, field)
BUILD_ASSERT(DT_NUM_INST_STATUS_OKAY(typing_aware_aml) == 1, "Typing-Aware AML: enable only one independent detector");
#define TAA_HOST_SIDE (!IS_ENABLED(CONFIG_ZMK_SPLIT) || IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL))
void taa_handle_sample(struct taa_sample input);
#ifdef TAA_EXIT_MODE_POSITION
void taa_begin_position_dispatch(void);
void taa_end_position_dispatch(void);
#endif

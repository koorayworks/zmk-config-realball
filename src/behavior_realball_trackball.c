// SPDX-License-Identifier: MIT
#define DT_DRV_COMPAT zmk_behavior_realball_trackball
#include <drivers/behavior.h>
#include <dt-bindings/realball/trackball.h>
#include "trackball.h"
#include <zephyr/device.h>
#include <zmk/behavior.h>

static int pressed(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    ARG_UNUSED(event);
    return realball_trackball_command(binding->param1, true);
}
static int released(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    ARG_UNUSED(event);
    return realball_trackball_command(binding->param1, false);
}
#if CONFIG_ZMK_BEHAVIOR_METADATA
#define VALUE(cmd, label)                                                                          \
    {.display_name = label, .type = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value = cmd}
static const struct behavior_parameter_value_metadata values[] = {
    VALUE(RB_CPI_UP, "CPI +200"),
    VALUE(RB_CPI_DOWN, "CPI -200"),
    VALUE(RB_INVERT_X, "Invert X"),
    VALUE(RB_INVERT_Y, "Invert Y"),
    VALUE(RB_ROTATE, "Rotate 90"),
    VALUE(RB_SCROLL_HOLD, "Scroll hold"),
    VALUE(RB_SCROLL_TOGGLE, "Scroll toggle"),
    VALUE(RB_SCROLL_FASTER, "Scroll faster"),
    VALUE(RB_SCROLL_SLOWER, "Scroll slower"),
    VALUE(RB_SCROLL_INVERT_X, "Invert scroll X"),
    VALUE(RB_SCROLL_INVERT_Y, "Invert scroll Y"),
    VALUE(RB_SAVE, "Save settings"),
    VALUE(RB_RESET, "Reset to defaults")};
static const struct behavior_parameter_metadata_set sets[] = {
    {.param1_values = values, .param1_values_len = ARRAY_SIZE(values)}};
static const struct behavior_parameter_metadata metadata = {.sets = sets,
                                                            .sets_len = ARRAY_SIZE(sets)};
#endif
static const struct behavior_driver_api api = {
    .locality = BEHAVIOR_LOCALITY_CENTRAL,
    .binding_pressed = pressed,
    .binding_released = released,
#if CONFIG_ZMK_BEHAVIOR_METADATA
    .parameter_metadata = &metadata,
#endif
};
BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &api);

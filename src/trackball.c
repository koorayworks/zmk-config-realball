// SPDX-License-Identifier: MIT
#define DT_DRV_COMPAT zmk_input_processor_realball_trackball

#include "trackball.h"
#include <drivers/input_processor.h>
#include <dt-bindings/realball/trackball.h>
#include <errno.h>
#include <paw3395/paw3395.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#if CONFIG_SETTINGS
#include <string.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>
LOG_MODULE_REGISTER(realball_trackball, LOG_LEVEL_INF);
#endif

#define FLAG_X BIT(0)
#define FLAG_Y BIT(1)
#define FLAG_SCROLL_X BIT(2)
#define FLAG_SCROLL_Y BIT(3)
#define SCROLL_DIVISOR_MIN 1
#define SCROLL_DIVISOR_MAX 64

BUILD_ASSERT(CONFIG_REALBALL_TRACKBALL_ROTATION % 90 == 0);
#define DEFAULTS                                                                                   \
    {.cpi = CONFIG_PAW3395_CPI,                                                                    \
     .rotation = CONFIG_REALBALL_TRACKBALL_ROTATION / 90,                                          \
     .flags = (IS_ENABLED(CONFIG_REALBALL_TRACKBALL_INVERT_X) * FLAG_X |                            \
               IS_ENABLED(CONFIG_REALBALL_TRACKBALL_INVERT_Y) * FLAG_Y |                            \
               IS_ENABLED(CONFIG_REALBALL_TRACKBALL_SCROLL_INVERT_X) * FLAG_SCROLL_X |              \
               IS_ENABLED(CONFIG_REALBALL_TRACKBALL_SCROLL_INVERT_Y) * FLAG_SCROLL_Y),              \
     .divisor = CONFIG_REALBALL_TRACKBALL_SCROLL_DIVISOR}

struct trackball_settings {
    uint16_t cpi;
    uint8_t rotation, flags, divisor;
};

static K_MUTEX_DEFINE(lock);
static struct trackball_settings settings = DEFAULTS;
static bool scroll_toggle;
static uint8_t scroll_holds;
static bool clear_remainders;
static int32_t remainder_x, remainder_y;

static struct trackball_settings frame_settings;
static bool frame_active, frame_scroll;

static int handle_event(const struct device *dev, struct input_event *event, uint32_t param1,
                        uint32_t param2, struct zmk_input_processor_state *state) {
    ARG_UNUSED(dev);
    ARG_UNUSED(param1);
    ARG_UNUSED(param2);
    ARG_UNUSED(state);

    if (event->type != INPUT_EV_REL || (event->code != INPUT_REL_X && event->code != INPUT_REL_Y))
        return ZMK_INPUT_PROC_CONTINUE;

    bool x = event->code == INPUT_REL_X;
    int32_t value = event->value;

    k_mutex_lock(&lock, K_FOREVER);
    // XとYのイベントの間にキーで設定が変わっても、両軸に同じモードと向きを使う。
    if (x || !frame_active) {
        frame_settings = settings;
        frame_scroll = scroll_toggle || scroll_holds;
        if (clear_remainders) {
            remainder_x = remainder_y = 0;
            clear_remainders = false;
        }
    }
    frame_active = !event->sync;

    uint8_t rotation = frame_settings.rotation;
    bool negate = rotation == 2 || rotation == (x ? 1 : 3);
    if (rotation & 1)
        x = !x;
    negate ^= (frame_settings.flags & (x ? FLAG_X : FLAG_Y)) != 0;

    if (frame_scroll) {
        negate ^= (frame_settings.flags & (x ? FLAG_SCROLL_X : FLAG_SCROLL_Y)) != 0;
        int32_t *remainder = x ? &remainder_x : &remainder_y;
        *remainder += negate ? -value : value;
        value = *remainder / frame_settings.divisor;
        *remainder %= frame_settings.divisor;
        event->code = x ? INPUT_REL_HWHEEL : INPUT_REL_WHEEL;
    } else {
        value = negate ? -value : value;
        event->code = x ? INPUT_REL_X : INPUT_REL_Y;
    }
    event->value = CLAMP(value, INT16_MIN, INT16_MAX);
    k_mutex_unlock(&lock);
    return ZMK_INPUT_PROC_CONTINUE;
}

static const struct zmk_input_processor_driver_api api = {.handle_event = handle_event};
DEVICE_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                      &api);

#if CONFIG_SETTINGS
#define SETTINGS_ROOT "realball"
#define SETTINGS_NAME "trackball"
#define SETTINGS_VERSION 1
#define SETTINGS_MAGIC 0x52
static uint8_t saved[8];

static uint8_t checksum(const uint8_t bytes[8]) {
    uint8_t value = 0xa5;
    for (unsigned i = 0; i < 7; i++)
        value ^= bytes[i];
    return value;
}

static int settings_set(const char *name, size_t len, settings_read_cb read_cb, void *arg) {
    if (strcmp(name, SETTINGS_NAME))
        return -ENOENT;
    uint8_t bytes[sizeof(saved)];
    if (len != sizeof(bytes) || read_cb(arg, bytes, sizeof(bytes)) != sizeof(bytes))
        return -EINVAL;

    struct trackball_settings decoded = {
        .cpi = bytes[1] | ((uint16_t)bytes[2] << 8),
        .rotation = bytes[3],
        .flags = bytes[4],
        .divisor = bytes[5],
    };
    if (bytes[0] != SETTINGS_VERSION || bytes[6] != SETTINGS_MAGIC || bytes[7] != checksum(bytes) ||
        !paw3395_cpi_valid(decoded.cpi) || decoded.rotation >= 4 || decoded.flags >= 16 ||
        decoded.divisor < SCROLL_DIVISOR_MIN || decoded.divisor > SCROLL_DIVISOR_MAX)
        return -EINVAL;

    k_mutex_lock(&lock, K_FOREVER);
    settings = decoded;
    paw3395_set_cpi(settings.cpi);
    clear_remainders = true;
    k_mutex_unlock(&lock);
    return 0;
}
SETTINGS_STATIC_HANDLER_DEFINE(realball_trackball, SETTINGS_ROOT, NULL, settings_set, NULL, NULL);

static void save_work_cb(struct k_work *work) {
    ARG_UNUSED(work);
    uint8_t bytes[sizeof(saved)];
    k_mutex_lock(&lock, K_FOREVER);
    memcpy(bytes, saved, sizeof(bytes));
    k_mutex_unlock(&lock);

    int ret = settings_save_one(SETTINGS_ROOT "/" SETTINGS_NAME, bytes, sizeof(bytes));
    if (ret)
        LOG_ERR("Trackball save failed: %d", ret);
}
static K_WORK_DEFINE(save_work, save_work_cb);

static void queue_save(void) {
    saved[0] = SETTINGS_VERSION;
    saved[1] = settings.cpi;
    saved[2] = settings.cpi >> 8;
    saved[3] = settings.rotation;
    saved[4] = settings.flags;
    saved[5] = settings.divisor;
    saved[6] = SETTINGS_MAGIC;
    saved[7] = checksum(saved);
    k_work_submit(&save_work);
}
#endif

int realball_trackball_command(uint32_t command, bool pressed) {
    if (command > RB_RESET)
        return -EINVAL;
    if (command == RB_SAVE && !IS_ENABLED(CONFIG_SETTINGS))
        return -ENOTSUP;

    k_mutex_lock(&lock, K_FOREVER);
    if (command == RB_SCROLL_HOLD) {
        if (pressed && scroll_holds < UINT8_MAX)
            scroll_holds++;
        else if (!pressed && scroll_holds)
            scroll_holds--;
    } else if (pressed) {
        switch (command) {
        case RB_CPI_UP:
            settings.cpi = MIN(settings.cpi + 200, PAW3395_CPI_MAX);
            paw3395_set_cpi(settings.cpi);
            break;
        case RB_CPI_DOWN:
            settings.cpi = MAX(settings.cpi - 200, PAW3395_CPI_MIN);
            paw3395_set_cpi(settings.cpi);
            break;
        case RB_INVERT_X:
            settings.flags ^= FLAG_X;
            break;
        case RB_INVERT_Y:
            settings.flags ^= FLAG_Y;
            break;
        case RB_ROTATE:
            settings.rotation = (settings.rotation + 1) % 4;
            break;
        case RB_SCROLL_TOGGLE:
            scroll_toggle = !scroll_toggle;
            break;
        case RB_SCROLL_FASTER:
            settings.divisor = MAX(settings.divisor - 1, SCROLL_DIVISOR_MIN);
            break;
        case RB_SCROLL_SLOWER:
            settings.divisor = MIN(settings.divisor + 1, SCROLL_DIVISOR_MAX);
            break;
        case RB_SCROLL_INVERT_X:
            settings.flags ^= FLAG_SCROLL_X;
            break;
        case RB_SCROLL_INVERT_Y:
            settings.flags ^= FLAG_SCROLL_Y;
            break;
#if CONFIG_SETTINGS
        case RB_SAVE:
            queue_save();
            break;
#endif
        case RB_RESET:
            settings = (struct trackball_settings)DEFAULTS;
            paw3395_set_cpi(settings.cpi);
            scroll_toggle = false;
            break;
        }
    }
    if (command != RB_SAVE)
        clear_remainders = true;
    k_mutex_unlock(&lock);
    return 0;
}

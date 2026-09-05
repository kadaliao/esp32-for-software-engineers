#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int candidate;
    int stable;
    int64_t changed_at;
} button_debounce_t;

/* 返回 true 才表示稳定状态发生变化；时间单位为单调微秒。 */
static inline bool button_debounce_sample(button_debounce_t *state, int raw,
                                         bool saw_edge, int64_t now)
{
    if (saw_edge || raw != state->candidate) {
        state->candidate = raw;
        state->changed_at = now;
    } else if (state->candidate != state->stable && now - state->changed_at >= 30000) {
        state->stable = state->candidate;
        return true;
    }
    return false;
}

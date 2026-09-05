#include <assert.h>
#include <stdio.h>
#include "main/debounce.h"

static bool sample(button_debounce_t *state, int raw, bool edge, int64_t ms)
{
    return button_debounce_sample(state, raw, edge, ms * 1000);
}

int main(void)
{
    button_debounce_t state = {1, 1, 0};
    /* 机械抖动：最后边沿在 18 ms；47 ms 尚未稳定，48 ms 接受按下。 */
    assert(!sample(&state, 0, true, 0));
    assert(!sample(&state, 1, true, 2));
    assert(!sample(&state, 0, true, 8));
    assert(!sample(&state, 1, true, 13));
    assert(!sample(&state, 0, true, 18));
    assert(!sample(&state, 0, false, 47));
    assert(sample(&state, 0, false, 48) && state.stable == 0);
    /* 按下确认后很快释放：释放边沿不能因距上一事件 <30 ms 而被丢掉。 */
    assert(!sample(&state, 1, true, 49));
    assert(!sample(&state, 1, false, 78));
    assert(sample(&state, 1, false, 79) && state.stable == 1);
    assert(!sample(&state, 1, false, 100));

    /* 不足 30 ms 的毛刺不成为点击。 */
    state = (button_debounce_t){1, 1, 0};
    assert(!sample(&state, 0, true, 10));
    assert(!sample(&state, 1, true, 20));
    assert(!sample(&state, 1, false, 60) && state.stable == 1);

    /* 通知合并后电平相同也重新计时，不能把中间的边沿忽略。 */
    state = (button_debounce_t){1, 1, 0};
    assert(!sample(&state, 0, true, 10));
    assert(!sample(&state, 0, true, 35));
    assert(!sample(&state, 0, false, 64));
    assert(sample(&state, 0, false, 65) && state.stable == 0);

    /* 轮询仍可发现未收到通知的电平变化；按住开机不伪造按下事件。 */
    state = (button_debounce_t){0, 0, 0};
    assert(!sample(&state, 0, false, 50));
    assert(!sample(&state, 1, false, 60));
    assert(sample(&state, 1, false, 90) && state.stable == 1);
    puts("debounce: 5 scenarios passed");
    return 0;
}

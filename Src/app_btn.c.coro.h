#ifndef APP_BTN_CORO_H_
#define APP_BTN_CORO_H_

// Auto-generated private data structures for async coroutines

struct _coval_btn_debounce {
    // 参数
    // (无)

    // 需要持久化的局部变量
    // (无)

    // 返回值
    int _coretval_;
};

struct coro_stu* _co_btn_debounce(struct coro_stu *father, struct coro_stu *co);

struct _coval_btn_process {
    // 参数
    // (无)

    // 需要持久化的局部变量
    uint8_t btn_last_val;
    uint8_t btn_new_val;
    uint8_t flag_pressing;

    // 返回值
    int _coretval_;
};

struct coro_stu* _co_btn_process(struct coro_stu *father, struct coro_stu *co);

#endif // APP_BTN_CORO_H_

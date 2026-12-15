#ifndef APP_DISPLAY_CORO_H_
#define APP_DISPLAY_CORO_H_

// Auto-generated private data structures for async coroutines

struct _coval_wdg_cfg_timeout {
    // 参数
    // (无)

    // 需要持久化的局部变量
    // (无)

    // 返回值
    int _coretval_;
};

struct coro_stu* _co_wdg_cfg_timeout(struct coro_stu *father, struct coro_stu *co);

struct _coval_btna_scan {
    // 参数
    // (无)

    // 需要持久化的局部变量
    uint8_t btn_last_value;
    uint8_t btn_new_value;
    uint8_t flag_is_long_press;

    // 返回值
    int _coretval_;
};

struct coro_stu* _co_btna_scan(struct coro_stu *father, struct coro_stu *co);

struct _coval_task_display {
    // 参数
    // (无)

    // 需要持久化的局部变量
    uint8_t dance_offset;

    // 返回值
    int _coretval_;
};

struct coro_stu* _co_task_display(struct coro_stu *father, struct coro_stu *co);

#endif // APP_DISPLAY_CORO_H_

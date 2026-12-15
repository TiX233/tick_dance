#ifndef APP_DISPLAY_INIT_CORO_H_
#define APP_DISPLAY_INIT_CORO_H_

// Auto-generated private data structures for async coroutines

struct _coval_disp_clear {
    // 参数
    // (无)

    // 需要持久化的局部变量
    uint8_t clear_trans_count;

    // 返回值
    int _coretval_;
};

struct coro_stu* _co_disp_clear(struct coro_stu *father, struct coro_stu *co);

struct _coval_disp_logo {
    // 参数
    // (无)

    // 需要持久化的局部变量
    // (无)

    // 返回值
    int _coretval_;
};

struct coro_stu* _co_disp_logo(struct coro_stu *father, struct coro_stu *co);

struct _coval_disp_init {
    // 参数
    // (无)

    // 需要持久化的局部变量
    uint32_t i;

    // 返回值
    int _coretval_;
};

struct coro_stu* _co_disp_init(struct coro_stu *father, struct coro_stu *co);

#endif // APP_DISPLAY_INIT_CORO_H_

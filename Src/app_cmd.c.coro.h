#ifndef APP_CMD_CORO_H_
#define APP_CMD_CORO_H_

// Auto-generated private data structures for async coroutines

struct _coval_process_commands {
    // 参数
    // (无)

    // 需要持久化的局部变量
    int len;
    uint8_t i;

    // 返回值
    int _coretval_;
};

struct coro_stu* _co_process_commands(struct coro_stu *father, struct coro_stu *co);

#endif // APP_CMD_CORO_H_

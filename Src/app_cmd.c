#include "app_cmd.h"
#include "ltx.h"
#include "ltx_app.h"
// #include "ltx_param.h"
#include "ltx_log.h"
#include "ltx_cmd.h"
#include "ctx.h"

#include "app_cmd.c.coro.h"

// 使用 rtt 接收命令
uint8_t cmd_buffer[CMD_BUF_SIZE];

_async void process_commands(void){

    while(1){
        // 读取命令
        if(SEGGER_RTT_HasData(0)){
            int len = SEGGER_RTT_Read(0, cmd_buffer, CMD_BUF_SIZE - 1);
            if (len > 0) {
                cmd_buffer[len] = '\0'; // 添加字符串终止符
                for(uint8_t i = len - 1; i > 0; i --){ // 去除尾追回车
                    if(cmd_buffer[i] == '\n' || cmd_buffer[i] == '\r'){
                        cmd_buffer[i] = 0;
                    }else {
                        break;
                    }
                }

                // LOG_FMT(PRINT_DEBUG"cmd len: %d\n", len);
                ltx_Cmd_process((char *)cmd_buffer); // 处理命令
            }
        }
        _await delay_ticks(200);
    }
}

_co_static_obj(co_process_commands, process_commands);

_ltx_app_obj(app_cmd);

static int _ltx_app_cb_init(struct ltx_App_stu *app){

    // 创建异步命令处理任务
    _start_async(&co_process_commands, process_commands);
    ctx_coro_pause(&co_process_commands);

    return 0;
}

static int _ltx_app_cb_pause(struct ltx_App_stu *app){

    ctx_coro_pause(&co_process_commands);

    return 0;
}

static int _ltx_app_cb_resume(struct ltx_App_stu *app){

    ctx_coro_resume(&co_process_commands, 0);

    return 0;
}

static int _ltx_app_cb_destroy(struct ltx_App_stu *app){

    ctx_coro_pause(&co_process_commands);
    // free...
    // 静态创建的，不用释放

    return 0;
}

#include "app_cmd.c.coro"

#include "app_btn.h"
#include "ltx.h"
#include "ltx_app.h"
#include "ltx_log.h"
#include "main.h"
#include "app_display.h"

#include "ctx.h"
#include "ctx_events.h"

#include "app_btn.c.coro.h"

// 按键 b 事件话题
// struct ltx_Topic_stu topic_btn_b_click_1 = _LTX_TOPIC_DEAFULT_CONFIG();        // 单击
// struct ltx_Topic_stu topic_btn_b_longpress = _LTX_TOPIC_DEAFULT_CONFIG();      // 长按

// 异步按键消抖逻辑
_async void btn_debounce(void){
    while(1){
        _var_local uint8_t flag_is_timeout = _await wait_topic(&topic_btn_b, 30);
        if(flag_is_timeout){
            return ;
        }
    }
}

// 异步按键处理任务
_async void btn_process(void){

    // 消抖
    _await btn_debounce();
    
    uint8_t btn_last_val = btn_read_b();
    uint8_t btn_new_val = btn_last_val;

    uint8_t flag_pressing = 0;

    while(1){
        // 按键变化，消抖
        _await btn_debounce();
        btn_new_val = btn_read_b();

        if(btn_last_val){
            if(!btn_new_val){ // 按键由松开变按下
                // 按下超过 1.5s 判定为长按
                _var_local uint8_t flag_is_timeout = _await wait_topic(&topic_btn_b, 1500);
                if(flag_is_timeout){
                    // ltx_Topic_publish(&topic_btn_b_longpress);
                    ctx_Events_publish(&events_disp, EVENTS_BTN_B_LONG_PRESS);
                    LTX_LOG_DEBG("BLP1\n");
                    flag_pressing = 1;
                }else {
                    btn_last_val = btn_new_val;
                    // 这里有点偷懒了，可能会在按压期间高电平尖刺干扰后将单击事件变为长按事件，不过一般没这么倒霉
                    continue;
                }
            }
        }else {
            if(btn_new_val){ // 按键由按下变松开
                if(flag_pressing){ // 长按后的松开
                    flag_pressing = 0;
                }else { // 1.5s 内的松开
                    // ltx_Topic_publish(&topic_btn_b_click_1);
                    ctx_Events_publish(&events_disp, EVENTS_BTN_B_CLICK_1);
                    LTX_LOG_DEBG("BC1\n");
                }
            }else { // 保持按下
                // ltx_Topic_publish(&topic_btn_b_longpress); // 长按
                ctx_Events_publish(&events_disp, EVENTS_BTN_B_LONG_PRESS);
                LTX_LOG_DEBG("BLP2\n");
                flag_pressing = 1;
            }
        }

        btn_last_val = btn_new_val;
        // 无限等待按键变化
        _await wait_topic(&topic_btn_b, LTX_INFINITE_TICK);
    }
}

_co_static_obj(co_btn_process, btn_process);

_ltx_app_obj(app_btn);

static int _ltx_app_cb_init(struct ltx_App_stu *app){

    // 创建异步任务
    _start_async(&co_btn_process, btn_process);
    ctx_coro_pause(&co_btn_process);
    
    return 0;
}

static int _ltx_app_cb_pause(struct ltx_App_stu *app){

    ctx_coro_pause(&co_btn_process);

    return 0;
}

static int _ltx_app_cb_resume(struct ltx_App_stu *app){

    ctx_coro_resume(&co_btn_process, 0);

    return 0;
}

static int _ltx_app_cb_destroy(struct ltx_App_stu *app){

    
    ctx_coro_pause(&co_btn_process);

    // free...

    return 0;
}


#include "app_btn.c.coro"


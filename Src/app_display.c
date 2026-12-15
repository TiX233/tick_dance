#include "app_display.h"
#include "ltx.h"
#include "ltx_app.h"
#include "ltx_log.h"
#include "ST7305.h"
#include "app_cmd.h"
#include "app_btn.h"
#include "num_trans.h"
#include "colon_trans.h"
#include "app_display_init.h"

#include "ctx.h"
#include "ctx_events.h"

#include "app_display.c.coro.h"

struct ctx_events_stu events_disp;

// 开启这个宏则表示用显示屏 TE 信号来跳动，避免撕裂，不开则用软件定时器来跳动
#define DANCE_BY_TE

static RTC_TimeTypeDef rtc_time = {
    .Hours = 0,
    .Minutes = 0,
    .Seconds = 0,
};

uint8_t time_setting_place = 0;
void rtc_time_increase(void){
    switch(time_setting_place){
        case 0: // 设置小时
            rtc_time.Hours = (rtc_time.Hours + 1)%24;
            break;

        case 1: // 设置分钟十位
            if(rtc_time.Minutes/10 == 5){
                rtc_time.Minutes -= 50;
            }else {
                rtc_time.Minutes += 10;
            }

            break;

        case 2: // 设置分钟个位
            // rtc_time.Minutes = (rtc_time.Minutes + 1)%60;

            if(rtc_time.Minutes % 10 == 9){
                rtc_time.Minutes -= 9;
            }else {
                rtc_time.Minutes = rtc_time.Minutes + 1;
            }

            break;

        case 3: // 设置秒十位
            if(rtc_time.Seconds/10 == 5){
                rtc_time.Seconds -= 50;
            }else {
                rtc_time.Seconds += 10;
            }

            break;

        case 4: // 设置秒个位
            // rtc_time.Seconds = (rtc_time.Seconds + 1)%60;

            if(rtc_time.Seconds % 10 == 9){
                rtc_time.Seconds -= 9;
            }else {
                rtc_time.Seconds = rtc_time.Seconds + 1;
            }

            break;

        default:
            time_setting_place = 0;

            break;
    }
}

// struct coro_stu *co_cfg_wdg = NULL;

// 无操作超过一段时间则退出设置时间模式
_async void wdg_cfg_timeout(void){
    
    _yield();

    while(1){
        uint32_t e = _await ctx_wait_events(&events_disp, 10000, EVENTS_BTN_B_CLICK_1 | EVENTS_BTN_B_LONG_PRESS | EVENTS_BTN_A_CLICK_1 | EVENTS_BTN_A_LONG_PRESS, CTX_EVENTS_TYPE_OR);
        ctx_Events_clear(&events_disp, EVENTS_BTN_A_CLICK_1 | EVENTS_BTN_A_LONG_PRESS);
        if(ctx_Events_is_timeout(e)){
            // 超时则发布一个长按事件让时间设置模式退出
            // ctx_Events_publish(&events_disp, EVENTS_BTN_B_LONG_PRESS);
            ctx_Events_publish(&events_disp, EVENTS_EXIT_SET_TIME);
            // co_cfg_wdg = NULL;
            return ;
        }
    }
}
_co_static_obj(co_cfg_wdg, wdg_cfg_timeout);

_async void btna_scan(void){
    
    uint8_t btn_last_value = btn_read_a();
    uint8_t btn_new_value = btn_last_value;
    uint8_t flag_is_long_press = 0;

    while(1){
        _await delay_ticks(30);
        btn_new_value = btn_read_a();
        
        if(btn_last_value){
            if(!btn_new_value){ // 按键由松开到按下
                ctx_Events_publish(&events_disp, EVENTS_BTN_A_CLICK_1);
                rtc_time_increase();
            }
        }else {
            if(btn_new_value){ // 按键由按下到松开
                flag_is_long_press = 0;
            }else {
                // 40*30 = 1200
                if(flag_is_long_press > 40){
                    while(!btn_read_a()){
                        ctx_Events_publish(&events_disp, EVENTS_BTN_A_LONG_PRESS);
                        rtc_time_increase();
                        _await delay_ticks(100);
                    }
                    btn_new_value = 1;
                    flag_is_long_press = 0;
                }else {
                    flag_is_long_press ++;
                }
            }
        }
        btn_last_value = btn_new_value;
    }
}
_co_static_obj(co_btna_scan, btna_scan);

TickType_t last_tick = 0;

_async void task_display(void){

    uint8_t dance_offset = 0;

    HAL_RTC_SetTime(&hrtc_handler, &rtc_time, RTC_FORMAT_BIN); // 设置时间

    while(1){
        last_tick = ltx_Sys_get_tick();
        _var_local uint32_t e = _await ctx_wait_events(&events_disp, 1000, EVENTS_BTN_B_LONG_PRESS | EVENTS_TE, CTX_EVENTS_TYPE_OR);
        // if(ctx_Events_is_timeout(e)){
        //     continue;
        // }
        if(e & EVENTS_BTN_B_LONG_PRESS){ // 进入设置时间
            LTX_LOG_DEBG("ST: %x, %d, %d\n", e, last_tick, ltx_Sys_get_tick());
            ctx_Events_clear(&events_disp, EVENTS_BTN_B_LONG_PRESS);
            // co_cfg_wdg = _start_async(NULL, wdg_cfg_timeout);
            _start_async(&co_cfg_wdg, wdg_cfg_timeout);
            ctx_coro_resume(&co_btna_scan, 0);
            while(1){
                _var_local uint32_t e_cfg = _await ctx_wait_events(&events_disp, 1000, EVENTS_BTN_B_CLICK_1 | EVENTS_BTN_B_LONG_PRESS | EVENTS_TE | EVENTS_EXIT_SET_TIME, CTX_EVENTS_TYPE_OR);
                // if(ctx_Events_is_timeout(e_cfg)){
                //     continue;
                // }
                if((e_cfg & EVENTS_BTN_B_LONG_PRESS) || (e_cfg & EVENTS_EXIT_SET_TIME)){ // 退出
                    ctx_Events_clear(&events_disp, EVENTS_BTN_B_LONG_PRESS | EVENTS_EXIT_SET_TIME);
                    ctx_coro_pause(&co_cfg_wdg);
                    ctx_coro_pause(&co_btna_scan);
                    HAL_RTC_SetTime(&hrtc_handler, &rtc_time, RTC_FORMAT_BIN); // 设置时间
                    break;
                }
                if(e_cfg & EVENTS_BTN_B_CLICK_1){ // 切换位
                    ctx_Events_clear(&events_disp, EVENTS_BTN_B_CLICK_1);
                    time_setting_place = (time_setting_place+1)%5;
                }
                if(e_cfg & EVENTS_TE){ // 跳动
                    ctx_Events_clear(&events_disp, EVENTS_TE);
                    dance_offset = (dance_offset+1)%3;
                    switch(time_setting_place){
                        case 0: // 设置小时
                            // 显示小时十位
                            st7305_set_unit_window(&myLCD, 2, 4, 9, 20);
                            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Hours/10][dance_offset], 408);
                            _await wait_topic(&topic_spi_tx_over, 20);
                            // 显示小时个位
                            st7305_set_unit_window(&myLCD, 2, 21, 9, 37);
                            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Hours%10][(dance_offset+1)%3], 408);
                            _await wait_topic(&topic_spi_tx_over, 20);

                            break;

                        case 1: // 设置分钟十位
                            st7305_set_unit_window(&myLCD, 2, 46, 9, 62);
                            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Minutes/10][(dance_offset+2)%3], 408);
                            _await wait_topic(&topic_spi_tx_over, 20);

                            break;

                        case 2: // 设置分钟个位
                            st7305_set_unit_window(&myLCD, 2, 63, 9, 79);
                            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Minutes%10][dance_offset], 408);
                            _await wait_topic(&topic_spi_tx_over, 20);

                            break;
                            
                        case 3: // 设置秒十位
                            st7305_set_unit_window(&myLCD, 2, 88, 9, 104);
                            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Seconds/10][(dance_offset+1)%3], 408);
                            _await wait_topic(&topic_spi_tx_over, 20);

                            break;
                            
                        case 4: // 设置秒个位
                            st7305_set_unit_window(&myLCD, 2, 105, 9, 121);
                            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Seconds%10][(dance_offset+2)%3], 408);
                            _await wait_topic(&topic_spi_tx_over, 20);

                            break;

                        default:
                            time_setting_place = 0;
                            break;
                    }
                }
            }
        }else if(e & EVENTS_TE){ // 跳动事件
            ctx_Events_clear(&events_disp, EVENTS_TE);
            // HAL_SPI_DMAStop(&hspi1_handler);
            dance_offset = (dance_offset+1)%3;
            HAL_RTC_GetTime(&hrtc_handler, &rtc_time, RTC_FORMAT_BIN);

            // 显示小时十位
            st7305_set_unit_window(&myLCD, 2, 4, 9, 20);
            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Hours/10][dance_offset], 408);
            _await wait_topic(&topic_spi_tx_over, 50);

            // 显示小时个位
            st7305_set_unit_window(&myLCD, 2, 21, 9, 37);
            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Hours%10][(dance_offset+1)%3], 408);
            _await wait_topic(&topic_spi_tx_over, 50);

            // 显示左冒号
            st7305_set_unit_window(&myLCD, 3, 38, 8, 45);
            st7305_write_data_dma(&myLCD, colon_trans[dance_offset], 144);
            _await wait_topic(&topic_spi_tx_over, 50);

            // 显示分钟十位
            st7305_set_unit_window(&myLCD, 2, 46, 9, 62);
            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Minutes/10][(dance_offset+2)%3], 408);
            _await wait_topic(&topic_spi_tx_over, 50);

            // 显示分钟个位
            st7305_set_unit_window(&myLCD, 2, 63, 9, 79);
            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Minutes%10][dance_offset], 408);
            _await wait_topic(&topic_spi_tx_over, 50);

            // 显示右冒号
            st7305_set_unit_window(&myLCD, 3, 80, 8, 87);
            st7305_write_data_dma(&myLCD, colon_trans[(dance_offset+1)%3], 144);
            _await wait_topic(&topic_spi_tx_over, 50);

            // 显示秒十位
            st7305_set_unit_window(&myLCD, 2, 88, 9, 104);
            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Seconds/10][(dance_offset+1)%3], 408);
            _await wait_topic(&topic_spi_tx_over, 50);

            // 显示秒个位
            st7305_set_unit_window(&myLCD, 2, 105, 9, 121);
            st7305_write_data_dma(&myLCD, nums_trans[rtc_time.Seconds%10][(dance_offset+2)%3], 408);
            // 等待刷新完成，刷新完成则进入等待下次定时器触发
            _await wait_topic(&topic_spi_tx_over, 50);
        }
    }
}

_co_static_obj(co_task_display, task_display);

// APP 相关
_ltx_app_obj(app_display);

static int _ltx_app_cb_init(struct ltx_App_stu *app){
    
    // 创建异步任务
    _start_async(&co_task_display, task_display);
    ctx_coro_pause(&co_task_display);

    _start_async(&co_btna_scan, btna_scan);
    ctx_coro_pause(&co_btna_scan);
    
    return 0;
}

static int _ltx_app_cb_pause(struct ltx_App_stu *app){

    ctx_coro_pause(&co_task_display);

    return 0;
}

static int _ltx_app_cb_resume(struct ltx_App_stu *app){

    ctx_coro_resume(&co_task_display, 0);

    return 0;
}

static int _ltx_app_cb_destroy(struct ltx_App_stu *app){

    ctx_coro_pause(&co_task_display);

    // free...

    return 0;
}

#include "app_display.c.coro"

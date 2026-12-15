#include "app_display_init.h"
#include "ltx.h"
#include "ltx_app.h"
#include "ltx_log.h"
#include "ST7305.h"
#include "app_display.h"

#include "ctx.h"

#include "app_display_init.c.coro.h"

uint8_t lcd_buffer0[512];
uint8_t lcd_buffer1[512];

// dma 发送完成话题
struct ltx_Topic_stu topic_spi_tx_over = _LTX_TOPIC_DEAFULT_CONFIG();

_async void disp_clear(void){
    
    // 将 dma buffer 全填为 0
    for(uint16_t i = 0; i < sizeof(lcd_buffer0); i ++){
        lcd_buffer1[i] = 0;
    }
    // __yield();

    st7305_set_unit_window(&myLCD, 0, 0, LCD_UNIT_WIDTH-1, LCD_UNIT_HEIGHT-1);
    // 其实这里完全可以设置 dma 内存地址不自增，懒得搞了
    for(uint8_t clear_trans_count = 0; clear_trans_count < 8; clear_trans_count ++){
        st7305_write_data_dma(&myLCD, lcd_buffer1, 512);
        _await wait_topic(&topic_spi_tx_over, 50);
    }
    st7305_write_data_dma(&myLCD, lcd_buffer1, 29);
    _await wait_topic(&topic_spi_tx_over, 50);
}

const unsigned char x_char_buffer[];

uint8_t T_heng_x = 8; // (0~10)
uint8_t T_heng_y = 20; // (0~124)
uint8_t T_heng_w = 1; // (1~11)
uint8_t T_heng_h = 47-20; // (1~125)

uint8_t T_shu_x = 2; // (0~10)
uint8_t T_shu_y = 30; // (0~124)
uint8_t T_shu_w = 6; // (1~11)
uint8_t T_shu_h = 6; // (1~125)

uint8_t i_dian_x = 8; // (0~10)
uint8_t i_dian_y = 59; // (0~124)
uint8_t i_dian_w = 1; // (1~11)
uint8_t i_dian_h = 6; // (1~125)

uint8_t i_shu_x = 2; // (0~10)
uint8_t i_shu_y = 59; // (0~124)
uint8_t i_shu_w = 5; // (1~11)
uint8_t i_shu_h = 6; // (1~125)

uint8_t x_x = 2; // (0~10)
uint8_t x_y = 80; // (0~124)
uint8_t x_w = 7; // (1~11)
uint8_t x_h = 24; // (1~125)
_async void disp_logo(void){
    // 将 dma buffer 全填为 1
    for(uint16_t i = 0; i < sizeof(lcd_buffer0); i ++){
        lcd_buffer0[i] = 0xFF;
    }

    // T 横
    // st7305_fill_unit(&myLCD, T_heng_x, T_heng_y, T_heng_w, T_heng_h, 1);

    st7305_set_unit_window(&myLCD, T_heng_x, T_heng_y, T_heng_x + T_heng_w - 1, T_heng_y + T_heng_h - 1);
    st7305_write_data_dma(&myLCD, lcd_buffer0, T_heng_w * T_heng_h * 3); // 1 个 unit 3 个字节
    
    _await wait_topic(&topic_spi_tx_over, 50);

    // T 竖
    st7305_set_unit_window(&myLCD, T_shu_x, T_shu_y, T_shu_x + T_shu_w - 1, T_shu_y + T_shu_h - 1);
    st7305_write_data_dma(&myLCD, lcd_buffer0, T_shu_w * T_shu_h * 3); // 1 个 unit 3 个字节

    _await wait_topic(&topic_spi_tx_over, 50);

    // i 点
    st7305_set_unit_window(&myLCD, i_dian_x, i_dian_y, i_dian_x + i_dian_w - 1, i_dian_y + i_dian_h - 1);
    st7305_write_data_dma(&myLCD, lcd_buffer0, i_dian_w * i_dian_h * 3); // 1 个 unit 3 个字节

    _await wait_topic(&topic_spi_tx_over, 50);

    // i 竖
    st7305_set_unit_window(&myLCD, i_shu_x, i_shu_y, i_shu_x + i_shu_w - 1, i_shu_y + i_shu_h - 1);
    st7305_write_data_dma(&myLCD, lcd_buffer0, i_shu_w * i_shu_h * 3); // 1 个 unit 3 个字节

    _await wait_topic(&topic_spi_tx_over, 50);

    // x
    st7305_set_unit_window(&myLCD, x_x, x_y, x_x + x_w - 1, x_y + x_h - 1);
    st7305_write_data_dma(&myLCD, x_char_buffer, 504); // 1 个 unit 3 个字节

    _await wait_topic(&topic_spi_tx_over, 50);

    // logo 停留一段时间
    _await delay_ticks(1000);
}

struct coro_stu *co_disp_init;

_async void disp_init(void){
    // 准备复位
    LTX_LOG_INFO("Start init LCD...\n");
    myLCD.is_initialized = 0;
    myLCD.write_cs(1);
    myLCD.write_rst(1);

    // 10ms 后复位
    _await delay_ticks(10);
    myLCD.write_rst(0);

    // 10ms 后释放
    _await delay_ticks(10);
    myLCD.write_rst(1);

    // 10ms 后初始化
    _await delay_ticks(10);

    // 拉低片选
    myLCD.write_cs(0);

    // 初始化显示屏
    
    for(uint32_t i = 0; ;i ++){
        switch(st7305_init_table[i].ctrl){
            case LCD_CTRL_WRITE_CMD:
                st7305_write_cmd(&myLCD, st7305_init_table[i].data_buf[0]);
                // __yield();
                break;
                
            case LCD_CTRL_WRITE_DATA:
                st7305_write_data(&myLCD, st7305_init_table[i].data_buf, st7305_init_table[i].data_len);
                // __yield();
                break;
                
            case LCD_CTRL_DELAY:
                _await delay_ticks(st7305_init_table[i].delay_ms);
                break;
                
            case LCD_CTRL_OVER:
                // 初始化完成
                myLCD.is_initialized = 1;
                LTX_LOG_INFO("LCD init Okay at step: %d, at %dms\n", i, ltx_Sys_get_tick());
                
                // 清屏
                _await disp_clear();
                // 显示 logo
                _await disp_logo();
                // 清屏
                _await disp_clear();

                
                LTX_LOG_INFO("Start display app...\n");
                // 启动业务
                ltx_App_init(&app_display);
                ltx_App_resume(&app_display);

                return ;

                break;

            default: // 未知步骤类型
                LTX_LOG_ERRO("LCD init Error at step: %d, case: %d\n", i, st7305_init_table[i].ctrl);

                break;
        }
    }
}

// app 相关
_ltx_app_obj(app_disp_init);

static int _ltx_app_cb_init(struct ltx_App_stu *app){
    // 创建显示屏初始化任务
    co_disp_init = _start_async(NULL, disp_init);
    if(co_disp_init == NULL){
        return -1;
    }
    ctx_coro_pause(co_disp_init);

    return 0;
}

static int _ltx_app_cb_pause(struct ltx_App_stu *app){

    if(co_disp_init == NULL){
        return -1;
    }
    ctx_coro_pause(co_disp_init);

    return 0;
}

static int _ltx_app_cb_resume(struct ltx_App_stu *app){

    if(co_disp_init == NULL){
        return -1;
    }
    ctx_coro_resume(co_disp_init, 0);

    return 0;
}

static int _ltx_app_cb_destroy(struct ltx_App_stu *app){

    if(co_disp_init == NULL){
        return -1;
    }
    ctx_coro_pause(co_disp_init);

    return 0;
}


// 显示屏回调
void myLCD_write_cs(uint8_t pin_level){
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, pin_level);
}

void myLCD_write_dc(uint8_t pin_level){
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, pin_level);
}

void myLCD_write_rst(uint8_t pin_level){
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, pin_level);
}

void myLCD_transmit_data(const uint8_t *buf, uint16_t len){
    HAL_StatusTypeDef spi_tx_status = HAL_SPI_Transmit(&hspi1_handler, buf, len, 1000);
    if(spi_tx_status != HAL_OK){
        LTX_LOG_ERRO("Spi tx Error: %d, %d\n", spi_tx_status, hspi1_handler.ErrorCode);
        // ltx_Script_pause(&script_lcd_init);
    }
}

void myLCD_transmit_data_dma(const uint8_t *buf, uint16_t len){
    HAL_StatusTypeDef spi_tx_status = HAL_SPI_Transmit_DMA(&hspi1_handler, buf, len);
    if(spi_tx_status != HAL_OK){
        LTX_LOG_ERRO("Spi dma tx Error: %d, %d\n", spi_tx_status, hspi1_handler.ErrorCode);
        LTX_LOG_ERRO("Dma: %d\n", hdmaCh1_handler.State);
    }
}

// 显示屏对象结构体
struct st7305_stu myLCD = {
    .is_initialized = 0,

    .write_cs = myLCD_write_cs,
    .write_dc = myLCD_write_dc,
    .write_rst = myLCD_write_rst,

    .transmit_data = myLCD_transmit_data,
    .transmit_data_dma = myLCD_transmit_data_dma,
};


// spi dma 发送完成回调
void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi){
    ltx_Topic_publish(&topic_spi_tx_over);
}

const unsigned char x_char_buffer[504] = {
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
};


#include "app_display_init.c.coro"

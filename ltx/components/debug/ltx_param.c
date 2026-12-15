#include "ltx_param.h"
#include "ltx_app.h"
#include "app_cmd.h"
#include "ltx_log.h"
#include <stdio.h>

// 英语就是勾石，不发音的字母为什么要写，还不对齐难受的要死

#define PARAM_PRINT(_str_type, _data) LTX_LOG_FMT(#_data": "#_str_type"\n", _data)
#define PARAM_READ(_name, _str_type, _data) void param_read_##_name(struct param_stu *param){PARAM_PRINT(_str_type, _data);}
#define PARAM_RITE(_name, _type, _str_type, _range_u, _range_d, _code) void param_write_##_name(struct param_stu *param, const char *new_val){_type new_VAL; \
                                                                sscanf(new_val, #_str_type, &new_VAL);\
                                                                if(new_VAL > _range_u || new_VAL < _range_d){\
                                                                    LTX_LOG_WARN("new val out of range: "#_str_type"\n", new_VAL);\
                                                                    return ;\
                                                                }\
                                                                LTX_LOG_INFO("Set %s to %f\n", #_name, new_VAL);\
                                                                _code}

// 心拍间隔
// extern TickType_t heart_beat_tick;
// PARAM_READ(heart_beat_tick, %d, heart_beat_tick);
// PARAM_RITE(heart_beat_tick, TickType_t, %d, LTX_INFINITE_TICK, 1, {
//     heart_beat_tick = new_VAL;
// });


#define PARAM_ITEM(_name)   {.param_name = #_name,.param_read = param_read_##_name,.param_write = param_write_##_name,}
struct param_stu param_list[] = {
    // PARAM_ITEM(heart_beat_tick),

    // 末尾项
    {
        .param_name = " ",
    },
};

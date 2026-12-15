#ifndef __APP_DISPLAY_H__
#define __APP_DISPLAY_H__

#include "ltx_app.h"

extern struct ltx_App_stu app_display;

extern struct ctx_events_stu events_disp;

#define EVENTS_TE                   0x01
#define EVENTS_BTN_B_CLICK_1        0x02
#define EVENTS_BTN_B_LONG_PRESS     0x04
#define EVENTS_BTN_A_CLICK_1        0x08
#define EVENTS_BTN_A_LONG_PRESS     0x10

#define EVENTS_EXIT_SET_TIME        0x20

#endif // __APP_DISPLAY_H__

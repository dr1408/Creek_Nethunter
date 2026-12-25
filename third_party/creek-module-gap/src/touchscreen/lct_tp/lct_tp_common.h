#ifndef __LCT_TP_COMMON_H__
#define __LCT_TP_COMMON_H__

#define LCT_TP_INFO    1    /* tp_info: 1 enabled, 0 disabled */
#define LCT_TP_LOCKDOWN    1    /* tp_lockdown_info: 1 enabled, 0 disabled */
#define LCT_TP_WORK_EN    1   /* tp_work: 1 enabled, 0 disabled */
#define LCT_TP_SELFTEST    1    /* tp_selftest: 1 enabled, 0 disabled */
#define LCT_GESTURE_EN    1    /* tp_gesture: 1 enabled, 0 disabled */
#define LCT_GRIP_AREA_EN    1    /* tp_grip_area: 1 enabled, 0 disabled */
#define LCT_TP_PROXIMITY    1    /* tp_proximity: 1 enabled, 0 disabled */
#define LCT_TP_EARPHONE_MODE    0    /* tp_earphone: 1 enabled, 0 disabled */

extern int lcm_compatibility_check(const char *expected_lcm);

#ifdef LCT_GESTURE_EN
typedef int (*tp_gesture_cb_t)(bool enable_tp);
extern int init_lct_tp_gesture(tp_gesture_cb_t callback);
extern void uninit_lct_tp_gesture(void);
extern void set_lct_tp_gesture_status(bool en);
extern bool get_lct_tp_gesture_status(void);
#endif

#ifdef LCT_GRIP_AREA_EN
typedef int (*get_screen_angle_callback)(void);
typedef int (*set_screen_angle_callback)(int angle);
extern int init_lct_tp_grip_area(set_screen_angle_callback set_fun, get_screen_angle_callback get_fun);
extern void uninit_lct_tp_grip_area(void);
extern int set_tp_grip_area_angle(int screen_angle);
extern int get_tp_grip_area_angle(void);
#endif

#ifdef LCT_TP_INFO
extern int init_lct_tp_info(char *tp_info_buf);
extern void uninit_lct_tp_info(void);
extern void update_lct_tp_info(char *tp_info_buf);
#endif

#ifdef LCT_TP_LOCKDOWN
extern void update_lct_tp_lockdown_info(char *tp_lockdown_info_buf);
extern int init_lct_tp_lockdown_info(void);
extern void uninit_lct_tp_lockdown_info(void);
#endif

#ifdef LCT_TP_PROXIMITY
#ifndef MTK_PLATFORM   /* only QCOM platform use */
extern int init_lct_tp_proximity_data(void);
extern void uninit_lct_tp_proximity_data(void);
extern void set_lct_tp_proximity_data(int value);
extern bool get_lct_tp_proximity_data_data(void);
#endif
#endif

#ifdef LCT_TP_PROXIMITY
typedef int (*tp_proximity_switch_cb_t)(bool enable_tp);
extern int init_lct_tp_proximity_switch(tp_proximity_switch_cb_t callback);
extern void uninit_lct_tp_proximity_switch(void);
extern void set_lct_tp_proximity_switch_status(bool en);
#endif

#ifdef LCT_TP_SELFTEST
typedef int (*tp_selftest_callback_t)(unsigned char cmd);
enum lct_tp_selftest_cmd {
    TP_SELFTEST_CMD_LONGCHEER_MMI = 0x00,
    TP_SELFTEST_CMD_XIAOMI_I2C = 0x01,
    TP_SELFTEST_CMD_XIAOMI_OPEN = 0x02,
    TP_SELFTEST_CMD_XIAOMI_SHORT = 0x03,
};
// set touchpad self-test callback funcation
extern int init_lct_tp_selftest(tp_selftest_callback_t callback);
extern void uninit_lct_tp_selftest(void);
#endif

#if LCT_TP_WORK_EN
typedef int (*tp_work_cb_t)(bool enable_tp);
extern int init_lct_tp_work(tp_work_cb_t callback);
extern void uninit_lct_tp_work(void);
extern void set_lct_tp_work_status(bool en);
extern bool get_lct_tp_work_status(void);
#endif

#if LCT_TP_EARPHONE_MODE
typedef int (*tp_earphone_cb_t)(bool enable_earphone);
extern int init_lct_tp_earphone(tp_earphone_cb_t callback);
extern void uninit_lct_tp_earphone(void);
extern void set_lct_tp_earphone_status(bool en);
extern bool get_lct_tp_earphone_status(void);
#endif

#endif // __LCT_TP_COMMON_H__

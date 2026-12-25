#ifndef __LCT_TP_CORE_H__
#define __LCT_TP_CORE_H__

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/device.h>
#include <linux/miscdevice.h>
#include <linux/proc_fs.h>
#include <linux/fs.h>
#include <asm/uaccess.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#include <linux/of.h>
#include <linux/seq_file.h>

#include "lct_tp_common.h"
/*
 * DEFINE CONFIGURATION
 ****************************************************************************************
 */
#define LCT_STRING_SIZE    64

#ifndef MTK_PLATFORM
#define LCT_ENABLE_QCOM    1    //Qcom platform
#else
#define LCT_ENABLE_MTK    1    //MTK platform
#endif

/* Unified Log System */
#define TP_LOG_TAG         "LCT_TP"
#define TP_LOG_DEBUG    1

#if TP_LOG_DEBUG
#define TP_LOG_INFO(fmt, ...) pr_err("[%s] %s (line %d): " fmt, TP_LOG_TAG, __func__, __LINE__, ##__VA_ARGS__)
#else
#define TP_LOG_INFO(fmt, ...) pr_info("[%s] %s (line %d): " fmt, TP_LOG_TAG, __func__, __LINE__, ##__VA_ARGS__)
#endif
#define TP_LOG_ERR(fmt, ...) pr_err("[%s] %s ERROR (line %d): " fmt, TP_LOG_TAG, __func__, __LINE__, ##__VA_ARGS__)
#define TP_LOGW(fmt, ...) printk(KERN_WARNING "[%s] %s (line %d): " fmt, TP_LOG_TAG, __func__, __LINE__, ##__VA_ARGS__)

struct tag_videolfb {
#ifdef LCT_ENABLE_QCOM
    char lcmname[1024];
#elif LCT_ENABLE_MTK
    u64 fb_base;
    u32 islcmfound;
    u32 fps;
    u32 vram;
    char lcmname[1];
#endif
};

typedef struct lct_tp
{
    struct tag_videolfb *videolfb_tag;

#ifdef LCT_GESTURE_EN
    bool enable_tp_gesture_flag;
    struct proc_dir_entry *proc_entry_gesture;
    tp_gesture_cb_t gesture_pfun;
#endif

#ifdef LCT_GRIP_AREA_EN
    int screen_angle;
    struct proc_dir_entry *proc_entry_grip_area;
    set_screen_angle_callback lct_grip_area_set_screen_angle_callback;
    get_screen_angle_callback lct_grip_area_get_screen_angle_callback;
#endif

#ifdef LCT_TP_INFO
    char tp_info_buf[LCT_STRING_SIZE];
    struct proc_dir_entry *proc_entry_info;
#endif

#ifdef LCT_TP_LOCKDOWN
    char tp_lockdown_info_buf[LCT_STRING_SIZE];
    struct proc_dir_entry *proc_entry_lockdown_info;
#endif

    // tp_proximity_data
#ifdef LCT_TP_PROXIMITY
#ifdef LCT_ENABLE_QCOM
    int tp_proximity_data;
    struct proc_dir_entry *proc_entry_proximity_data;
#endif
#endif

    // tp_proximity_switch
#ifdef LCT_TP_PROXIMITY
    bool tp_proximity_switch_flag;
    struct proc_dir_entry *proc_entry_proximity_switch;
    tp_proximity_switch_cb_t proximity_switch_pfun;
#endif

#ifdef LCT_TP_SELFTEST
    tp_selftest_callback_t tp_selftest_callback_func;
    struct proc_dir_entry *tp_selftest_proc ;
    char ft_tp_selftest_status[15];
    bool is_in_self_test;
    int lct_tp_selftest_cmd;
#endif

#if LCT_TP_WORK_EN
    bool tp_work_flag;
    struct proc_dir_entry *proc_entry_work;
    tp_work_cb_t work_pfun;
#endif

#if LCT_TP_EARPHONE_MODE
    bool tp_earphone_flag;
    struct proc_dir_entry *proc_entry_earphone;
    tp_earphone_cb_t earphone_pfun;
#endif

} lct_tp_data;

extern lct_tp_data *g_tp;
bool is_tp_data_valid(void);

#endif // __LCT_TP_CORE_H__

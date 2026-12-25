/****************************************************************************************
 *
 * @File Name   : lct_tp_gesture.c
 * @Author      : wanghan
 * @E-mail      : <wanghan@longcheer.com>
 * @Create Time : 2018-09-30 17:34:43
 * @Description : Touchpad gesture control module
 *
 ****************************************************************************************/

#include "lct_tp_core.h"

#ifdef LCT_GESTURE_EN

#define TP_GESTURE_NAME      "tp_gesture"
#define GESTURE_ENABLE       1
#define GESTURE_DISABLE      0

void set_lct_tp_gesture_status(bool en)
{
    if (!is_tp_data_valid() || !(g_tp->gesture_pfun))
        return;

    if (en == g_tp->enable_tp_gesture_flag) {
        TP_LOG_INFO("Gesture status unchanged\n");
        return;
    }

    if (g_tp->gesture_pfun(en)) {
        TP_LOG_ERR("gesture_pfun set failed\n");
        return;
    }

    g_tp->enable_tp_gesture_flag = en;
    TP_LOG_INFO("Gesture status set to %d\n", en);
}
EXPORT_SYMBOL(set_lct_tp_gesture_status);

bool get_lct_tp_gesture_status(void)
{
    if (!is_tp_data_valid() || !(g_tp->gesture_pfun))
        return false;

    return g_tp->enable_tp_gesture_flag;
}
EXPORT_SYMBOL(get_lct_tp_gesture_status);

static ssize_t lct_proc_tp_gesture_read(struct file *file, char __user *buf,
                                       size_t size, loff_t *ppos)
{
    ssize_t cnt = 0;
    char page[16];

    if (*ppos)
        return 0;

    cnt = sprintf(page, "%s", (g_tp->enable_tp_gesture_flag ? "1\n" : "0\n"));

    cnt = simple_read_from_buffer(buf, size, ppos, page, cnt);
    if (*ppos != cnt)
        *ppos = cnt;
    TP_LOG_INFO("Touchpad status : %s", page);

    return cnt;
}

static ssize_t lct_proc_tp_gesture_write(struct file *file, const char __user *buf,
                                        size_t size, loff_t *ppos)
{
    int ret;
    ssize_t cnt = 0;
    char *page = NULL;
    unsigned int input = 0;

    page = kzalloc(26, GFP_KERNEL);
    if (IS_ERR_OR_NULL(page))
        return -EFAULT;
    cnt = simple_write_to_buffer(page, 16, ppos, buf, size);
    if (cnt <= 0) {
        ret = -EINVAL;
        goto exit;
    }

    if (sscanf(page, "%u", &input) != 1) {
        ret = -EINVAL;
        goto exit;
    }

    if (input != GESTURE_ENABLE && input != GESTURE_DISABLE) {
        TP_LOG_ERR("Invalid input value: %u (allowed: 0/1)\n", input);
        ret = -EINVAL;
        goto exit;
    }

    /* 状态无变化直接返回 */
    if (input == (g_tp->enable_tp_gesture_flag ? 1 : 0)) {
        TP_LOG_INFO("Gesture status unchanged\n");
        ret = cnt;
        goto exit;
    }

    TP_LOG_INFO("%s touchpad gesture...\n",
               input ? "Ensabling" : "Dissabling");

    ret = g_tp->gesture_pfun(!!input);
    if (ret) {
        TP_LOG_ERR("Operation failed: %d\n", ret);
        goto exit;
    }

    g_tp->enable_tp_gesture_flag = !!input;
    TP_LOG_INFO("Gesture %s successfully\n",
               input ? "enabled" : "dissabled");

    ret = cnt;

exit:
    kfree(page);
    return ret;
}

static const struct proc_ops lct_proc_tp_gesture_fops = {
    .proc_read   = lct_proc_tp_gesture_read,
    .proc_write  = lct_proc_tp_gesture_write,
};

int init_lct_tp_gesture(tp_gesture_cb_t callback)
{
    if (!is_tp_data_valid())
        return -ENODEV;

    if (!callback) {
        TP_LOG_ERR("Invalid null callback\n");
        return -EINVAL;
    }

    g_tp->gesture_pfun = callback;
    g_tp->enable_tp_gesture_flag = false;

    /* 创建proc节点 */
    g_tp->proc_entry_gesture = proc_create(TP_GESTURE_NAME, 0644, NULL,
                                          &lct_proc_tp_gesture_fops);
    if (!g_tp->proc_entry_gesture) {
        TP_LOG_ERR("Failed to create /proc/%s\n", TP_GESTURE_NAME);
        return -ENOMEM;
    }

    TP_LOG_INFO("Initialized /proc/%s\n", TP_GESTURE_NAME);
    return 0;
}
EXPORT_SYMBOL(init_lct_tp_gesture);

void uninit_lct_tp_gesture(void)
{
    if (!is_tp_data_valid())
        return;

    if (g_tp->proc_entry_gesture) {
        remove_proc_entry(TP_GESTURE_NAME, NULL);
        g_tp->proc_entry_gesture = NULL;
        TP_LOG_INFO("Removed /proc/%s\n", TP_GESTURE_NAME);
    }

    g_tp->gesture_pfun = NULL;
    g_tp->enable_tp_gesture_flag = false;

}
EXPORT_SYMBOL(uninit_lct_tp_gesture);

#endif    /* LCT_GESTURE_EN  */

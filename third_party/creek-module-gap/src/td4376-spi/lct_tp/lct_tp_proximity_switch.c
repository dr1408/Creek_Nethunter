/****************************************************************************************
 *
 * @File Name   : lct_tp_proximity_switch.c
 * @Author      : hongmo
 * @E-mail      : <hongmo@longcheer.com>
 * @Create Time : 2023-07-25 17:34:43
 * @Description : Touchpad proximity switch control module
 *
 ****************************************************************************************/

#include "lct_tp_core.h"

#ifdef LCT_TP_PROXIMITY

#define TP_PROXIMITY_SWITCH_NAME    "tp_proximity_switch"
#define PROXIMITY_ENABLE            1
#define PROXIMITY_DISABLE           0

void set_lct_tp_proximity_switch_status(bool en)
{
    if (!is_tp_data_valid() || !(g_tp->proximity_switch_pfun)) {
        TP_LOG_ERR("Proximity module not ready\n");
        return;
    }

    if (en ==  g_tp->tp_proximity_switch_flag) {
        TP_LOG_INFO("Proximity status unchanged\n");
        return;
    }

    if ( g_tp->proximity_switch_pfun(en)) {
        TP_LOG_ERR("proximity_switch_pfun set failed\n");
        return;
    }

    g_tp->tp_proximity_switch_flag = en;
    TP_LOG_INFO("Proximity switch set to %d\n", en);
}
EXPORT_SYMBOL(set_lct_tp_proximity_switch_status);

bool get_lct_tp_proximity_switch_status(void)
{
    if (!is_tp_data_valid() || !(g_tp->proximity_switch_pfun)) {
        TP_LOG_ERR("Proximity module not ready\n");
        return false;
    }
    return g_tp->tp_proximity_switch_flag;
}
EXPORT_SYMBOL(get_lct_tp_proximity_switch_status);

/* Proc文件系统操作 */
static ssize_t lct_proc_tp_proximity_switch_read(struct file *file, char __user *buf,
                                                size_t size, loff_t *ppos)
{
    ssize_t cnt = 0;
    char page[16];

    if (*ppos)
        return 0;

    cnt = sprintf(page, "%s", (g_tp->tp_proximity_switch_flag ? "1\n" : "0\n"));

    cnt = simple_read_from_buffer(buf, size, ppos, page, cnt);
    if (*ppos != cnt)
        *ppos = cnt;
    TP_LOG_INFO("Touchpad Proimity status : %s", page);

    return cnt;
}

static ssize_t lct_proc_tp_proximity_switch_write(struct file *file, const char __user *buf,
                                                 size_t size, loff_t *ppos)
{
    int ret = 0;
    ssize_t cnt = 0;
    char *page = NULL;
    unsigned int input = 0;
    bool en = false;
    bool cur = false;

    page = kzalloc(16, GFP_KERNEL);
    if (IS_ERR_OR_NULL(page))
        return -ENOMEM;
    cnt = simple_write_to_buffer(page, 16, ppos, buf, size);
    if (cnt <= 0) {
        ret = -EFAULT;
        goto exit;
    }

    if (sscanf(page, "%u", &input) != 1) {
        ret = -EINVAL;
        goto exit;
    }
    TP_LOG_INFO("input = %d\n", input);
    /* 输入验证 */
    if (input != PROXIMITY_ENABLE && input != PROXIMITY_DISABLE) {
        TP_LOG_ERR("Invalid input value: %u (0/1)\n", input);
        ret = -EINVAL;
        goto exit;
    }

    en = !!input;
    cur = get_lct_tp_proximity_switch_status();

    /* 状态无变化直接返回 */
    if (en == cur) {
        TP_LOG_INFO("Proximity status unchanged\n");
        ret = cnt;
        goto exit;
    }

    TP_LOG_INFO("%s proximity switch...\n",
               en ? "Enabling" : "Disabling");

    ret = g_tp->proximity_switch_pfun(en);
    if (ret) {
        TP_LOG_ERR("Operation failed: %d\n", ret);
        goto exit;
    }

    g_tp->tp_proximity_switch_flag = en;
    TP_LOG_INFO("Proximity %s successfully\n",
               en ? "enabled" : "disabled");
    ret = cnt;

exit:
    TP_LOG_INFO("go exit\n");
    kfree(page);
    return ret;
}

static const struct proc_ops lct_proc_tp_proximity_switch_fops = {
    .proc_read  = lct_proc_tp_proximity_switch_read,
    .proc_write = lct_proc_tp_proximity_switch_write,
};

int init_lct_tp_proximity_switch(tp_proximity_switch_cb_t callback)
{
    int ret = 0;

    TP_LOG_INFO("Initializing proximity switch module\n");

    if (!callback) {
        TP_LOG_ERR("Invalid null callback\n");
        return -EINVAL;
    }

    if (!is_tp_data_valid()) {
        TP_LOG_ERR("Touchpad core not initialized\n");
        return -ENODEV;
    }

    /* 创建proc节点 */
    g_tp->proc_entry_proximity_switch = proc_create(TP_PROXIMITY_SWITCH_NAME, 0666, NULL,
                                                   &lct_proc_tp_proximity_switch_fops);
    if (!g_tp->proc_entry_proximity_switch) {
        TP_LOG_ERR("Failed to create /proc/%s\n", TP_PROXIMITY_SWITCH_NAME);
        ret = -ENOMEM;
        goto init_fail;
    }

    /* 初始化配置 */
    g_tp->proximity_switch_pfun = callback;
    g_tp->tp_proximity_switch_flag = false;

    TP_LOG_INFO("%s initialized\n", TP_PROXIMITY_SWITCH_NAME);
    return 0;

init_fail:
    return ret;
}
EXPORT_SYMBOL(init_lct_tp_proximity_switch);

void uninit_lct_tp_proximity_switch(void)
{
    TP_LOG_INFO("Uninitializing proximity switch module\n");

    if (!is_tp_data_valid())
        return;

    /* 清理proc节点 */
    if (g_tp->proc_entry_proximity_switch) {
        remove_proc_entry(TP_PROXIMITY_SWITCH_NAME, NULL);
        g_tp->proc_entry_proximity_switch = NULL;
        TP_LOG_INFO("Removed /proc/%s\n", TP_PROXIMITY_SWITCH_NAME);
    }

    g_tp->tp_proximity_switch_flag = false;
    g_tp->proximity_switch_pfun = NULL;
}
EXPORT_SYMBOL(uninit_lct_tp_proximity_switch);

#endif    /* LCT_TP_PROXIMITY  */

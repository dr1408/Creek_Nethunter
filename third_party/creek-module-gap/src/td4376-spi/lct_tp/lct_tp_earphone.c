/****************************************************************************************
 *
 * @File Name   : lct_tp_earphone.c
 * @Author      : wugang
 * @E-mail      : <wugang@longcheer.com>
 * @Create Time : 2025-09-25 17:34:43
 * @Description : Touchpad earphone mode
 *
 ****************************************************************************************/

#include "lct_tp_core.h"

#ifdef LCT_TP_EARPHONE_MODE

#define TP_EARMODE_NAME          "tp_earphone"
#define EARPHONE_ENABLE           1
#define EARPHONE_DISABLE          0

void set_lct_tp_earphone_status(bool en)
{
    if (!is_tp_data_valid() || !(g_tp->earphone_pfun)) {
        return;
    }

    if (en == g_tp->tp_earphone_flag) {
        TP_LOG_INFO("earphone status unchanged\n");
        return;
    }

    if (g_tp->earphone_pfun(en)) {
        TP_LOG_ERR("earphone_pfun set failed\n");
        return;
    }

    g_tp->tp_earphone_flag = en;
    TP_LOG_INFO("earphone status set to %d\n", en);
}
EXPORT_SYMBOL(set_lct_tp_earphone_status);

bool get_lct_tp_earphone_status(void)
{
    if (!is_tp_data_valid() || !(g_tp->earphone_pfun)) {
        return false;
    }
    return g_tp->tp_earphone_flag;
}
EXPORT_SYMBOL(get_lct_tp_earphone_status);

/* Proc文件系统操作 */
static ssize_t lct_proc_tp_earphone_read(struct file *file, char __user *buf,
                                    size_t size, loff_t *ppos)
{
    ssize_t cnt = 0;
    char page [16];

    if (*ppos)
        return 0;

    cnt = sprintf(page, "%s", (g_tp->tp_earphone_flag ? "1\n" : "0\n"));

    cnt = simple_read_from_buffer(buf, size, ppos, page, cnt);
    if (*ppos != cnt)
        *ppos = cnt;
    TP_LOG_INFO("earphone status : %s", page);

    return cnt;
}

static ssize_t lct_proc_tp_earphone_write(struct file *file, const char __user *buf,
                                     size_t size, loff_t *ppos)
{
    int ret;
    ssize_t cnt = 0;
    char *page = NULL;
    unsigned int input = 0;
    bool en;
    bool cur;

    page = kzalloc(16, GFP_KERNEL);
    if (IS_ERR_OR_NULL(page))
        return -ENOMEM;
    cnt = simple_write_to_buffer(page, 16, ppos, buf, size);
    if (cnt <= 0) {
        ret =  -EFAULT;
        goto exit;
    }

    if (sscanf(page, "%u", &input) != 1) {
        ret = -EINVAL;
        goto exit;
    }

    /* 输入验证 */
    if (input != EARPHONE_ENABLE && input != EARPHONE_DISABLE) {
        TP_LOG_ERR("Invalid input value: %u (0/1)\n", input);
       ret = -EINVAL;
        goto exit;
    }

    en = !!input;
    cur = get_lct_tp_earphone_status();

    /* 状态无变化直接返回 */
    if (en == cur) {
        TP_LOG_INFO("earphone status unchanged\n");
        ret = cnt;
        goto exit;
    }

    TP_LOG_INFO("%s earphone mode ...\n",
               en ? "Enabling" : "Disabling");

    ret = g_tp->earphone_pfun(en);
    if (ret) {
        TP_LOG_ERR("Operation failed: %d\n", ret);
        goto exit;
    }

    g_tp->tp_earphone_flag = en;
    TP_LOG_INFO("earphone mode %s successfully\n",
               en ? "enabled" : "disabled");
    ret = cnt;

exit:
    kfree(page);
    return ret;
}

static const struct proc_ops lct_proc_tp_earphone_fops = {
    .proc_read  = lct_proc_tp_earphone_read,
    .proc_write = lct_proc_tp_earphone_write,
};

int init_lct_tp_earphone(tp_earphone_cb_t callback)
{
    int ret = 0;

    TP_LOG_INFO("Initializing tp earphone mode\n");

    if (!callback) {
        TP_LOG_ERR("Invalid null callback\n");
        return -EINVAL;
    }

    if (!is_tp_data_valid()) {
        TP_LOG_ERR("Touchpad core not initialized\n");
        return -ENODEV;
    }

    /* 创建proc节点 */
    g_tp->proc_entry_earphone = proc_create(TP_EARMODE_NAME, 0666, NULL,
                                       &lct_proc_tp_earphone_fops);
    if (!g_tp->proc_entry_earphone) {
        TP_LOG_ERR("Failed to create /proc/%s\n", TP_EARMODE_NAME);
        ret = -ENOMEM;
        goto init_fail;
    }

    /* 初始化配置 */
    g_tp->earphone_pfun = callback;
    g_tp->tp_earphone_flag = false;

    TP_LOG_INFO("%s initialized\n", TP_EARMODE_NAME);
    return 0;

init_fail:
    uninit_lct_tp_earphone();
    return ret;
}
EXPORT_SYMBOL(init_lct_tp_earphone);

void uninit_lct_tp_earphone(void)
{
    TP_LOG_INFO("Uninitializing tp earphone mode\n");

    if (!is_tp_data_valid())
        return;

    /* 清理proc节点 */
    if (g_tp->proc_entry_earphone) {
        remove_proc_entry(TP_EARMODE_NAME, NULL);
        g_tp->proc_entry_earphone = NULL;
        TP_LOG_INFO("Removed /proc/%s\n", TP_EARMODE_NAME);
    }

    g_tp->tp_earphone_flag = false;
    g_tp->earphone_pfun = NULL;
}
EXPORT_SYMBOL(uninit_lct_tp_earphone);

#endif    /* LCT_TP_EARPHONE_MODE */

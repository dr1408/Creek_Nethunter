/****************************************************************************************
 *
 * @File Name   : lct_tp_work.c
 * @Author      : wanghan
 * @E-mail      : <wanghan@longcheer.com>
 * @Create Time : 2018-09-30 17:34:43
 * @Description : Touchpad operation control module
 *
 ****************************************************************************************/

#include "lct_tp_core.h"

#ifdef LCT_TP_WORK_EN

#define TP_WORK_NAME          "tp_work"
#define WORK_ENABLE           1
#define WORK_DISABLE          0

void set_lct_tp_work_status(bool en)
{
    if (!is_tp_data_valid() || !(g_tp->work_pfun)) {
        return;
    }

    if (en == g_tp->tp_work_flag) {
        TP_LOG_INFO("Work status unchanged\n");
        return;
    }

    if (g_tp->work_pfun(en)) {
        TP_LOG_ERR("work_pfun set failed\n");
        return;
    }

    g_tp->tp_work_flag = en;
    TP_LOG_INFO("Work status set to %d\n", en);
}
EXPORT_SYMBOL(set_lct_tp_work_status);

bool get_lct_tp_work_status(void)
{
    if (!is_tp_data_valid() || !(g_tp->work_pfun)) {
        return false;
    }
    return g_tp->tp_work_flag;
}
EXPORT_SYMBOL(get_lct_tp_work_status);

/* Proc文件系统操作 */
static ssize_t lct_proc_tp_work_read(struct file *file, char __user *buf,
                                    size_t size, loff_t *ppos)
{
    ssize_t cnt = 0;
    char page [16];

    if (*ppos)
        return 0;

    cnt = sprintf(page, "%s", (g_tp->tp_work_flag ? "1\n" : "0\n"));

    cnt = simple_read_from_buffer(buf, size, ppos, page, cnt);
    if (*ppos != cnt)
        *ppos = cnt;
    TP_LOG_INFO("Touchpad status : %s", page);

    return cnt;
}

static ssize_t lct_proc_tp_work_write(struct file *file, const char __user *buf,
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
        ret =  -EFAULT;
        goto exit;
    }

    if (sscanf(page, "%u", &input) != 1) {
        ret = -EINVAL;
        goto exit;
    }

    /* 输入验证 */
    if (input != WORK_ENABLE && input != WORK_DISABLE) {
        TP_LOG_ERR("Invalid input value: %u (0/1)\n", input);
       ret = -EINVAL;
        goto exit;
    }

    en = !!input;
    cur= get_lct_tp_work_status();

    /* 状态无变化直接返回 */
    if (en == cur) {
        TP_LOG_INFO("Work status unchanged\n");
        ret = cnt;
        goto exit;
    }

    TP_LOG_INFO("%s touchpad...\n",
               en ? "Enabling" : "Disabling");

    ret = g_tp->work_pfun(en);
    if (ret) {
        TP_LOG_ERR("Operation failed: %d\n", ret);
        goto exit;
    }

    g_tp->tp_work_flag = en;
    TP_LOG_INFO("Touchpad %s successfully\n",
               en ? "enabled" : "disabled");
    ret = cnt;

exit:
    kfree(page);
    return ret;
}

static const struct proc_ops lct_proc_tp_work_fops = {
    .proc_read  = lct_proc_tp_work_read,
    .proc_write = lct_proc_tp_work_write,
};

int init_lct_tp_work(tp_work_cb_t callback)
{
    int ret = 0;

    TP_LOG_INFO("Initializing touchpad work module\n");

    if (!callback) {
        TP_LOG_ERR("Invalid null callback\n");
        return -EINVAL;
    }

    if (!is_tp_data_valid()) {
        TP_LOG_ERR("Touchpad core not initialized\n");
        return -ENODEV;
    }

    /* 创建proc节点 */
    g_tp->proc_entry_work = proc_create(TP_WORK_NAME, 0644, NULL,
                                       &lct_proc_tp_work_fops);
    if (!g_tp->proc_entry_work) {
        TP_LOG_ERR("Failed to create /proc/%s\n", TP_WORK_NAME);
        ret = -ENOMEM;
        goto init_fail;
    }

    /* 初始化配置 */
    g_tp->work_pfun = callback;
    g_tp->tp_work_flag = true;

    TP_LOG_INFO("%s initialized\n", TP_WORK_NAME);
    return 0;

init_fail:
    uninit_lct_tp_work();
    return ret;
}
EXPORT_SYMBOL(init_lct_tp_work);

void uninit_lct_tp_work(void)
{
    TP_LOG_INFO("Uninitializing touchpad work module\n");

    if (!is_tp_data_valid())
        return;

    /* 清理proc节点 */
    if (g_tp->proc_entry_work) {
        remove_proc_entry(TP_WORK_NAME, NULL);
        g_tp->proc_entry_work = NULL;
        TP_LOG_INFO("Removed /proc/%s\n", TP_WORK_NAME);
    }

    g_tp->tp_work_flag = true;
    g_tp->work_pfun = NULL;
}
EXPORT_SYMBOL(uninit_lct_tp_work);

#endif    /* LCT_TP_WORK_EN */

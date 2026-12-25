/****************************************************************************************
 *
 * @File Name   : lct_tp_proximity_data.c
 * @Author      : hongmo
 * @E-mail      : <hongmo@longcheer.com>
 * @Create Time : 2023-07-25 17:34:43
 * @Description : Touchpad proximity data control module
 *
 ****************************************************************************************/

#include "lct_tp_core.h"

#ifdef LCT_TP_PROXIMITY
#ifdef LCT_ENABLE_QCOM    /* tp_proximity_data only use QCOM platform */

#define TP_PROXIMITY_DATA_NAME    "tp_proximity_data"
#define PROXIMITY_DATA_MIN        0
#define PROXIMITY_DATA_MAX        3

static bool tp_proximity_data_probe = false;

void update_lct_tp_proximity_data(int value)
{
    if (!is_tp_data_valid() || !tp_proximity_data_probe ) {
        TP_LOG_ERR("Proximity module not ready\n");
        return;
    }

    if (value < PROXIMITY_DATA_MIN || value > PROXIMITY_DATA_MAX) {
        TP_LOG_ERR("Invalid proximity value: %d (range: %d-%d)\n",
                  value, PROXIMITY_DATA_MIN, PROXIMITY_DATA_MAX);
        return;
    }

    g_tp->tp_proximity_data = value;
    TP_LOG_INFO("Proximity data set to %d\n", value);
}
EXPORT_SYMBOL(update_lct_tp_proximity_data);

/* Proc文件系统操作 */
static ssize_t lct_proc_tp_proximity_data_read(struct file *file, char __user *buf,
                                              size_t size, loff_t *ppos)
{
    ssize_t cnt = 0;
    char page[16];

    if (*ppos)
        return 0;

    cnt = sprintf(page, "%d\n", g_tp->tp_proximity_data);

    cnt = simple_read_from_buffer(buf, size, ppos, page, cnt);
    if (*ppos != cnt)
        *ppos = cnt;

    return cnt;
}

static ssize_t lct_proc_tp_proximity_data_write(struct file *file, const char __user *buf,
                                               size_t size, loff_t *ppos)
{
    ssize_t cnt = 0;
    int ret = 0;
    char *page = NULL;
    unsigned int input = 0;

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

    if (input > PROXIMITY_DATA_MAX || input < PROXIMITY_DATA_MIN) {
        TP_LOG_ERR("Value %u out of range (%d-%d)\n",
                  input, PROXIMITY_DATA_MIN, PROXIMITY_DATA_MAX);
        ret =  -EINVAL;
        goto exit;
    }
    g_tp->tp_proximity_data = input;
    TP_LOG_INFO("Set Touchpad proximity successfully!\n");

    ret = cnt;
exit:
    kfree(page);
    return ret;
}

static loff_t lct_proc_tp_proximity_data_lseek(struct file *file, loff_t offset, int whence)
{
    loff_t new_pos;
    switch (whence) {
        case SEEK_SET:
            new_pos = offset;
            break;
        case SEEK_CUR:
            new_pos = file->f_pos + offset;
            break;
        default:
            return -EINVAL;
    }

    if (new_pos < 0)
        return -EINVAL;

    file->f_pos = new_pos;
    return new_pos;
}

static const struct proc_ops lct_proc_tp_proximity_data_fops = {
    .proc_read  = lct_proc_tp_proximity_data_read,
    .proc_write = lct_proc_tp_proximity_data_write,
    .proc_lseek = lct_proc_tp_proximity_data_lseek,
};

int init_lct_tp_proximity_data(void)
{
    int ret = 0;

    TP_LOG_INFO("Initializing proximity data module\n");

    if (!is_tp_data_valid()) {
        TP_LOG_ERR("Touchpad core not initialized\n");
        return -ENODEV;
    }

    /* 创建proc节点 */
    g_tp->proc_entry_proximity_data = proc_create(TP_PROXIMITY_DATA_NAME, 0666, NULL,
                                                 &lct_proc_tp_proximity_data_fops);
    if (!g_tp->proc_entry_proximity_data) {
        TP_LOG_ERR("Failed to create /proc/%s\n", TP_PROXIMITY_DATA_NAME);
        ret = -ENOMEM;
        goto init_fail;
    }

    g_tp->tp_proximity_data = 0;
    tp_proximity_data_probe  = true;

    TP_LOG_INFO("%s initialized\n", TP_PROXIMITY_DATA_NAME);
    return 0;

init_fail:
    return ret;
}
EXPORT_SYMBOL(init_lct_tp_proximity_data);

void uninit_lct_tp_proximity_data(void)
{
    TP_LOG_INFO("Uninitializing proximity data module\n");

    if (!is_tp_data_valid())
        return;

    if (g_tp->proc_entry_proximity_data) {
        remove_proc_entry(TP_PROXIMITY_DATA_NAME, NULL);
        g_tp->proc_entry_proximity_data = NULL;
        TP_LOG_INFO("Removed /proc/%s\n", TP_PROXIMITY_DATA_NAME);
    }

    g_tp->tp_proximity_data = 0;
    tp_proximity_data_probe  = false;
}
EXPORT_SYMBOL(uninit_lct_tp_proximity_data);

#endif    /* LCT_ENABLE_QCOM */
#endif   /* LCT_TP_PROXIMITY */

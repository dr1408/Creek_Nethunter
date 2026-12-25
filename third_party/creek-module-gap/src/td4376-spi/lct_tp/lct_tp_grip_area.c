/****************************************************************************************
 *
 * @File Name   : lct_tp_grip_area.c
 * @Author      : wanghan
 * @E-mail      : <wanghan@longcheer.com>
 * @Create Time : 2018-08-17 17:34:43
 * @Description : Touchpad grip area configuration module
 *
 ****************************************************************************************/

#include "lct_tp_core.h"

#ifdef LCT_GRIP_AREA_EN

#define TP_GRIP_AREA_NAME       "tp_grip_area"
#define MAX_SCREEN_ANGLE        360
#define MIN_SCREEN_ANGLE        0

int set_tp_grip_area_angle(int screen_angle)
{
    if (!is_tp_data_valid() || !(g_tp->lct_grip_area_set_screen_angle_callback))
        return -ENODEV;

    if (g_tp->lct_grip_area_set_screen_angle_callback(screen_angle)) {
        TP_LOG_ERR("proximity_switch_pfun set failed\n");
        return -EINVAL;
    }
    g_tp->screen_angle = screen_angle;
    TP_LOG_INFO("Screen angle set to %d\n", screen_angle);
    return 0;
}
EXPORT_SYMBOL(set_tp_grip_area_angle);

int get_tp_grip_area_angle(void)
{
    if (!is_tp_data_valid() || !(g_tp->lct_grip_area_get_screen_angle_callback))
        return -ENODEV;

    return g_tp->screen_angle;
}
EXPORT_SYMBOL(get_tp_grip_area_angle);

/* Proc文件系统操作 */
static int lct_proc_tp_grip_area_open(struct inode *node, struct file *file)
{
    return 0;
}

static ssize_t lct_proc_tp_grip_area_read(struct file *file, char __user *buf,
                                         size_t size, loff_t *ppos)
{
    int angle;
    ssize_t cnt = 0;
    char page[16];

    if (*ppos)
        return 0;

    if (g_tp->lct_grip_area_get_screen_angle_callback)
    {
        angle = g_tp->lct_grip_area_get_screen_angle_callback();
        if (angle < 0)
        {
            TP_LOG_ERR("get screen angle failed!\n");
            return angle;
        }
        g_tp->screen_angle = angle;
    }
    cnt = sprintf(page, "%d\n", g_tp->screen_angle);
    cnt = simple_read_from_buffer(buf, size, ppos, page, cnt);
    if (*ppos != cnt)
        *ppos = cnt;
    TP_LOG_INFO("screen_angle = %s", page);

    return cnt;
}

static ssize_t lct_proc_tp_grip_area_write(struct file *file, const char __user *buf,
                                          size_t size, loff_t *ppos)
{
    int ret = -EIO;
    ssize_t cnt = 0;
    char *cmd = NULL;
    int angle = 0;

    cmd = kzalloc(size + 1, GFP_KERNEL);
    if (IS_ERR_OR_NULL(cmd))
        return -ENOMEM;

    cnt = simple_write_to_buffer(cmd, size + 1, ppos, buf, size);
    if (cnt <= 0)
        goto exit;

    cmd[size] = '\0';
    if (sscanf(cmd, "%d", &angle) < 0)
        goto exit;

    if (angle < MIN_SCREEN_ANGLE || angle > MAX_SCREEN_ANGLE)
    {
        TP_LOG_ERR("screen_angle range: 0 ~ 360 !\n");
        goto exit;
    }
    TP_LOG_INFO("Set screen angle = %u\n", angle);

    if (NULL == g_tp->lct_grip_area_set_screen_angle_callback)
    {
        TP_LOG_ERR("none callback!\n");
        goto exit;
    }
    ret = g_tp->lct_grip_area_set_screen_angle_callback(angle);
    if (ret < 0)
    {
        TP_LOG_ERR("Set screen angle failed! ret = %d\n", ret);
        goto exit;
    }
    g_tp->screen_angle = angle;
    ret = cnt;

exit:
    kfree(cmd);
    return ret;
}

static const struct proc_ops lct_proc_tp_grip_area_fops = {
    .proc_open    = lct_proc_tp_grip_area_open,
    .proc_read    = lct_proc_tp_grip_area_read,
    .proc_write   = lct_proc_tp_grip_area_write,
};

int init_lct_tp_grip_area(set_screen_angle_callback set_fun,
                         get_screen_angle_callback get_fun)
{
    if (!is_tp_data_valid())
        return -ENODEV;

    if (!set_fun) {
        TP_LOG_ERR("Mandatory set callback missing\n");
        return -EINVAL;
    }

    g_tp->lct_grip_area_set_screen_angle_callback = set_fun;
    g_tp->lct_grip_area_get_screen_angle_callback = get_fun;

    /* 创建proc节点 */
    g_tp->proc_entry_grip_area = proc_create(TP_GRIP_AREA_NAME, 0666, NULL,
                                           &lct_proc_tp_grip_area_fops);
    if (!g_tp->proc_entry_grip_area) {
        TP_LOG_ERR("Failed to create /proc/%s\n", TP_GRIP_AREA_NAME);
        return -ENOMEM;
    }

    TP_LOG_INFO("Initialized /proc/%s\n", TP_GRIP_AREA_NAME);
    return 0;
}
EXPORT_SYMBOL(init_lct_tp_grip_area);

void uninit_lct_tp_grip_area(void)
{
    if (!is_tp_data_valid())
        return;

    if (g_tp->proc_entry_grip_area) {
        remove_proc_entry(TP_GRIP_AREA_NAME, NULL);
        g_tp->proc_entry_grip_area = NULL;
        TP_LOG_INFO("Removed /proc/%s\n", TP_GRIP_AREA_NAME);
    }

    /* 重置回调函数 */
    g_tp->lct_grip_area_set_screen_angle_callback = NULL;
    g_tp->lct_grip_area_get_screen_angle_callback = NULL;
}
EXPORT_SYMBOL(uninit_lct_tp_grip_area);

#endif  /* LCT_GRIP_AREA_EN */
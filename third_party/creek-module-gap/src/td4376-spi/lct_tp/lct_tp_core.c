/****************************************************************************************
 *
 * @File Name   : lct_tp_core.c
 * @Author      : wugang
 * @E-mail      : <wugang@longcheer.com>
 * @Create Time : 2025-03-05 17:34:43
 * @Description : lct tp driver.
 *
 ****************************************************************************************/

#include "lct_tp_core.h"

lct_tp_data *g_tp = NULL;

bool is_tp_data_valid(void)
{
    if (!g_tp) {
        TP_LOG_ERR("Touchpad data not initialized\n");
        return false;
    }
    return true;
}

/* compare LCM ID  start */
int lcm_compatibility_check(const char *expected_lcm)
{
    struct tag_videolfb *videolfb_tag = g_tp->videolfb_tag;
    int ret = -ENODEV;

    if (!g_tp || !videolfb_tag)
    {
        TP_LOG_ERR("videolfb_tag is NULL");
        return ret;
    }

    if (strstr(videolfb_tag->lcmname, expected_lcm)) {
        ret = 0;
    } else {
        TP_LOG_ERR("Unsupported LCM configuration");
    }
    return ret;
}
EXPORT_SYMBOL(lcm_compatibility_check);

static void get_lcm_name(void)
{
    struct device_node *chosen_node;
    struct tag_videolfb *videolfb_tag = NULL;
    unsigned long size = 0;

    chosen_node = of_find_node_by_path("/chosen");
    if (!chosen_node) {
        TP_LOG_ERR("Cannot find /chosen node");
        return;
    }
#ifdef LCT_ENABLE_QCOM
    videolfb_tag = (struct tag_videolfb *)of_get_property(chosen_node, "bootargs", (int *)&size);
#elif LCT_ENABLE_MTK
    videolfb_tag = (struct tag_videolfb *)of_get_property(chosen_node, "atag,videolfb", (int *)&size);
#endif

    if (!videolfb_tag) {
        TP_LOG_ERR("Missing videolfb tag");
        goto exit;
    }
    g_tp->videolfb_tag = videolfb_tag;
    TP_LOG_INFO("Detected LCM name: %s", videolfb_tag->lcmname);

exit:
    of_node_put(chosen_node);
    return;
}
/* compare LCM ID  end */

static int __init lct_tp_core_init(void)
{
    TP_LOG_INFO("Initializing LCT Touchpad Driver...\n");

    g_tp = kzalloc(sizeof(lct_tp_data), GFP_KERNEL);
    if (!g_tp) {
        TP_LOG_ERR("Failed to allocate memory for touchpad data\n");
        return -ENOMEM;
    }

    get_lcm_name();  /* get lcd_name */

    return 0;

//exit:
    //kfree(g_tp);
    //g_tp = NULL;
   // return -1;
}

static void __exit lct_tp_core_exit(void)
{
    TP_LOG_INFO("Exiting LCT Touchpad Driver...\n");

    kfree(g_tp);
    g_tp = NULL;
    return;
}

module_init(lct_tp_core_init);
module_exit(lct_tp_core_exit);

MODULE_DESCRIPTION("Longcheer Touchpad Driver Core");
MODULE_LICENSE("GPL");

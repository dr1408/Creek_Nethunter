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

static int __init lct_tp_core_init(void)
{
	TP_LOGW("init");
	return 0;
}

static void __exit lct_tp_core_exit(void)
{
	TP_LOGW("exit");
	return;
}

module_init(lct_tp_core_init);
module_exit(lct_tp_core_exit);

/* [GATE] the stock lct_tp.ko is a LIBRARY module: 7 MODULE_* entries (one per
 * functional file) and a single module_init/exit in the core. Reproduced here
 * so the modinfo surface matches the stock binary 1:1. */
MODULE_DESCRIPTION("Touchpad Work Contoller Driver");
MODULE_DESCRIPTION("Touchpad Grip Area Driver");
MODULE_DESCRIPTION("Touchpad Information Driver");
MODULE_DESCRIPTION("Touchpad Work Contoller Driver");
MODULE_DESCRIPTION("Touchpad Work Contoller Driver");
MODULE_DESCRIPTION("TP selftest driver");
MODULE_DESCRIPTION("Touchpad Work Contoller Driver");
MODULE_LICENSE("GPL");
MODULE_LICENSE("GPL");
MODULE_LICENSE("GPL");
MODULE_LICENSE("GPL");
MODULE_LICENSE("GPL");
MODULE_LICENSE("GPL");
MODULE_LICENSE("GPL");

/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (C) 2020 Unisoc Inc.
 */
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/of.h>
#include <linux/of_fdt.h>
#include <linux/string.h>
#include <linux/notifier.h>
#include <linux/device.h>
#include <linux/err.h>

#ifndef _SPRD_TOUCHSCREEN_H_
#define _SPRD_TOUCHSCREEN_H_

enum tp_node_name {
	TP_NODE_DBG_LOG,
	TP_NODE_TS_SUSPEND,
	TP_NODE_TS_IRQ_EB,
	TP_NODE_INPUT_NAME,
	TP_NODE_FIRMWARE_VERSION,
	TP_NODE_NUM,
};
typedef ssize_t (*sprd_tp_node_store_callback)(struct device *, int);
typedef ssize_t (*sprd_tp_node_show_callback)(struct device *, char *);
struct tp_node_rw_callback_st {
	sprd_tp_node_store_callback store;
	sprd_tp_node_show_callback show;
};
extern struct blocking_notifier_head panel_power_notifier_list;
char *sprd_tp_get_current_mode(void);
char *sprd_tp_get_lcd_name(void);
int sprd_tp_creat_node(struct kobject *kobj, struct tp_node_rw_callback_st *tp_node_callback);
void sprd_tp_remove_node(struct kobject *kobj);

#endif /*_SPRD_TOUCHSCREEN_H_*/

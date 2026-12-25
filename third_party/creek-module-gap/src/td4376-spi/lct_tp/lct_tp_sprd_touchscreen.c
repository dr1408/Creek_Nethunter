// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2020 Unisoc Inc.
 */
#include "../lct_tp/lct_tp_sprd_touchscreen.h"

static char tp_lcd_name[64] = {0};
static char tp_current_mode[64] = {0};
static struct tp_node_rw_callback_st *tp_node_func;

static ssize_t attr_tp_node_show(struct device *dev, char *buf, enum tp_node_name type)
{
	ssize_t count = -EINVAL;

	if (tp_node_func && tp_node_func[type].show)
		count = tp_node_func[type].show(dev, buf);
	return count;
}

static ssize_t attr_tp_node_store(struct device *dev, const char *buf,
		size_t count, enum tp_node_name type)
{
	ssize_t ret = (ssize_t)count;
	unsigned int input;

	if (kstrtouint(buf, 10, &input)) {
		dev_err(dev, "invalid args\n");
		ret = -EINVAL;
		goto OUT;
	}
	if ((1 == input || 0 == input) && tp_node_func && tp_node_func[type].store)
		tp_node_func[type].store(dev, input);
	else {
		dev_err(dev, "invalid num %d\n", input);
		ret = -EINVAL;
	}
OUT:
	return ret;
}

static int sprd_tp_get_bootargs(char *buf, char *boot_param, size_t size)
{
	struct device_node *np;
	const char *cmd_line;
	char *s = NULL;
	int ret = 0;

	memset(buf, 0, size);
	np = of_find_node_by_path("/chosen");

	if (!np) {
		pr_err("Can't get the /chosen\n");
		return -EIO;
	}

	ret = of_property_read_string(np, "bootargs", &cmd_line);
	if (ret < 0) {
		pr_err("Can't get the bootargs\n");
		return ret;
	}

	s = strstr(cmd_line, boot_param);

	if (s) {
		s += (sizeof(boot_param) + 1);
		while (*s != ' ')
			*buf++ = *s++;
		*buf = '\0';
	} else {
		pr_err("F:%s Read bootargs %s fail\n", __func__, boot_param);
		return 1;
	}
	return 0;
}

char *sprd_tp_get_current_mode(void)
{
	int retval;
	char *buf = NULL;

	retval = sprd_tp_get_bootargs(tp_current_mode, "androidboot.mode",
			sizeof(tp_current_mode));
	if (retval)
		retval = sprd_tp_get_bootargs(tp_current_mode, "sprdboot.mode",
			sizeof(tp_current_mode));
	if (retval) {
		buf = NULL;
		pr_err("get current mode err.\n");
	} else
		buf = (char *)tp_current_mode;
	return buf;
}
EXPORT_SYMBOL_GPL(sprd_tp_get_current_mode);


char *sprd_tp_get_lcd_name(void)
{
	int retval;
	char *buf = NULL;

	retval = sprd_tp_get_bootargs(tp_lcd_name, "lcd_name", sizeof(tp_lcd_name));
	if (retval) {
		buf = NULL;
		pr_err("get lcd name err.\n");
	} else
		buf = (char *)tp_lcd_name;
	return buf;
}
EXPORT_SYMBOL_GPL(sprd_tp_get_lcd_name);


static ssize_t dbg_log_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	return attr_tp_node_show(dev, buf, TP_NODE_DBG_LOG);
}

static ssize_t dbg_log_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	return attr_tp_node_store(dev, buf, count, TP_NODE_DBG_LOG);
}

static ssize_t input_name_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	return attr_tp_node_show(dev, buf, TP_NODE_INPUT_NAME);
}

static ssize_t firmware_version_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	return attr_tp_node_show(dev, buf, TP_NODE_FIRMWARE_VERSION);
}

static ssize_t ts_irq_eb_show(struct device *dev, struct device_attribute *attr,
		char *buf)
{
	return attr_tp_node_show(dev, buf, TP_NODE_TS_IRQ_EB);
}

static ssize_t ts_irq_eb_store(struct device *dev, struct device_attribute *attr,
		 const char *buf, size_t count)
{
	return attr_tp_node_store(dev, buf, count, TP_NODE_TS_IRQ_EB);
}


static ssize_t ts_suspend_show(struct device *dev, struct device_attribute *attr,
		char *buf)
{
	return attr_tp_node_show(dev, buf, TP_NODE_TS_SUSPEND);
}

static ssize_t ts_suspend_store(struct device *dev, struct device_attribute *attr,
		const char *buf, size_t count)
{
	return attr_tp_node_store(dev, buf, count, TP_NODE_TS_SUSPEND);
}

/**
 * SYSFS interfaces:
 * /sys/touchscreen/input_name			[ro]	[debug]
 * /sys/touchscreen/firmware_version	[ro]	[debug]
 * * /sys/touchscreen/dbg_log			[rw]	[debug]
 * /sys/touchscreen/ts_irq_eb			[rw]	[userspace]
 * /sys/touchscreen/ts_suspend			[rw]	[userspace]
 */

DEVICE_ATTR_RW(dbg_log);
EXPORT_SYMBOL_GPL(dev_attr_dbg_log);

DEVICE_ATTR_RW(ts_suspend);//0664
EXPORT_SYMBOL_GPL(dev_attr_ts_suspend);

DEVICE_ATTR_RO(input_name);
EXPORT_SYMBOL_GPL(dev_attr_input_name);

DEVICE_ATTR_RO(firmware_version);
EXPORT_SYMBOL_GPL(dev_attr_firmware_version);

DEVICE_ATTR_RW(ts_irq_eb);//0664
EXPORT_SYMBOL_GPL(dev_attr_ts_irq_eb);

static struct attribute *tp_attrs[] = {

	&dev_attr_ts_suspend.attr,
	&dev_attr_input_name.attr,
	&dev_attr_firmware_version.attr,
	&dev_attr_ts_irq_eb.attr,
	&dev_attr_dbg_log.attr,
	NULL
};

static const struct attribute_group tp_attr_group = {
	.attrs = tp_attrs,
};

int sprd_tp_creat_node(struct kobject *kobj, struct tp_node_rw_callback_st *tp_node_callback)
{
	int iret = 0;

	tp_node_func = tp_node_callback;
	iret = sysfs_create_group(kobj, &tp_attr_group);
	if (iret < 0) {
		pr_err("%s: Failed to crate sysfs attributes.\n", __func__);
		goto ERR;
	}

	iret = sysfs_create_link(NULL, kobj, "touchscreen");
	if (iret < 0)
		pr_err("%s: Failed to crate sysfs link!\n", __func__);
	goto OUT;
ERR:
	sysfs_remove_link(NULL, "touchscreen");
OUT:
	return iret;
}
EXPORT_SYMBOL_GPL(sprd_tp_creat_node);

void sprd_tp_remove_node(struct kobject *kobj)
{
	sysfs_remove_link(NULL, "touchscreen");
	sysfs_remove_group(kobj, &tp_attr_group);
}
EXPORT_SYMBOL_GPL(sprd_tp_remove_node);

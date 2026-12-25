/****************************************************************************************
 *
 * @File Name   : lct_tp_proximity_data.c
 * @Author      : hongmo
 * @E-mail      : <hongmo@longcheer.com>
 * @Create Time : 2023-07-25 17:34:43
 * @Description : Touchpad proximity data control module
 *
 ****************************************************************************************/

#include <linux/module.h>
#include <linux/device.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <asm/uaccess.h>
#include <linux/proc_fs.h>
#include <linux/miscdevice.h>
#include <asm/uaccess.h>






#define TP_PROXIMITY_DATA_NAME    "tp_proximity_data"
#define PROXIMITY_DATA_LOG_ENABLE
#define PROXIMITY_DATA_TAG        "LCT_TP_PROXIMITY_DATA"

#ifdef PROXIMITY_DATA_LOG_ENABLE
#define TP_LOGW(log, ...) printk(KERN_WARNING "[%s] %s (line %d): " log, PROXIMITY_DATA_TAG, __func__, __LINE__, ##__VA_ARGS__)
#define TP_LOGE(log, ...) printk(KERN_ERR "[%s] %s ERROR (line %d): " log, PROXIMITY_DATA_TAG, __func__, __LINE__, ##__VA_ARGS__)
#else
#define TP_LOGW(log, ...) {}
#define TP_LOGE(log, ...) {}
#endif

/*
 * DATA STRUCTURES
 ****************************************************************************************
 */
typedef struct lct_tp{
	int tp_proximity_data;
	struct proc_dir_entry *proc_entry_proximity_data;
}lct_tp_t;

/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */
static lct_tp_t *lct_tp_p = NULL;
bool tp_proximity_data_probe = false;

/*
 * FUNCTION DEFINITIONS
 ****************************************************************************************
 */
// --- proc ---
static int lct_creat_proc_tp_entry(void);
static ssize_t lct_proc_tp_proximity_data_read(struct file *file, char __user *buf, size_t size, loff_t *ppos);
static ssize_t lct_proc_tp_proximity_data_write(struct file *file, const char __user *buf, size_t size, loff_t *ppos);
static loff_t lct_proc_tp_proximity_data_lseek(struct file *file, loff_t offset, int whence);
static const struct proc_ops lct_proc_tp_proximity_data_fops = {
	.proc_read	= lct_proc_tp_proximity_data_read,
	.proc_write	= lct_proc_tp_proximity_data_write,
	.proc_lseek	= lct_proc_tp_proximity_data_lseek,
};















int init_lct_tp_proximity_data(void)
{
	TP_LOGW("Initialization tp_proximity_data node!\n");
	lct_tp_p = kzalloc(sizeof(lct_tp_t), GFP_KERNEL);
	if (IS_ERR_OR_NULL(lct_tp_p)){
		TP_LOGE("kzalloc() request memory failed!\n");
		return -ENOMEM;
	}
	lct_tp_p->tp_proximity_data = 0;

	if (lct_creat_proc_tp_entry() < 0) {
		kfree(lct_tp_p);
		return -1;
	}

	tp_proximity_data_probe = true;
	return 0;
}
EXPORT_SYMBOL(init_lct_tp_proximity_data);
void uninit_lct_tp_proximity_data(void)
{
	TP_LOGW("uninit /proc/%s ...\n", TP_PROXIMITY_DATA_NAME);
	if (IS_ERR_OR_NULL(lct_tp_p))
		return;
	if (lct_tp_p->proc_entry_proximity_data != NULL) {
		remove_proc_entry(TP_PROXIMITY_DATA_NAME, NULL);
		lct_tp_p->proc_entry_proximity_data = NULL;
		TP_LOGW("remove /proc/%s\n", TP_PROXIMITY_DATA_NAME);
	}
	kfree(lct_tp_p);
	tp_proximity_data_probe = false;
	return;
}
EXPORT_SYMBOL(uninit_lct_tp_proximity_data);

void set_lct_tp_proximity_data(int value)
{
	if (!tp_proximity_data_probe) {
		TP_LOGW("tp probe load failed!!!");
		return;
	}
	lct_tp_p->tp_proximity_data = value;

	TP_LOGW("set_lct_tp_proximity_data value=%d\n", value);
}
EXPORT_SYMBOL(set_lct_tp_proximity_data);

bool get_lct_tp_proximity_data_data(void)
{
	return (lct_tp_p->tp_proximity_data != 0);
}
EXPORT_SYMBOL(get_lct_tp_proximity_data_data);


static int lct_creat_proc_tp_entry(void)
{
	lct_tp_p->proc_entry_proximity_data = proc_create_data(TP_PROXIMITY_DATA_NAME, 0666, NULL, &lct_proc_tp_proximity_data_fops, NULL);
	if (IS_ERR_OR_NULL(lct_tp_p->proc_entry_proximity_data)) {
		TP_LOGE("add /proc/tp_proximity_data error \n");
		return -1;
	}
	TP_LOGW("/proc/tp_proximity_data is okay!\n");

	return 0;
}

static ssize_t lct_proc_tp_proximity_data_read(struct file *file, char __user *buf, size_t size, loff_t *ppos)
{
	ssize_t cnt=0;
	char *page = NULL;

	if (*ppos)
		return 0;

	page = kzalloc(128, GFP_KERNEL);
	if (IS_ERR_OR_NULL(page))
		return -ENOMEM;

	cnt = sprintf(page, "%d\n", lct_tp_p->tp_proximity_data);

	cnt = simple_read_from_buffer(buf, size, ppos, page, cnt);
	if (*ppos != cnt)
		*ppos = cnt;

	kfree(page);
	return cnt;
}

static ssize_t lct_proc_tp_proximity_data_write(struct file *file, const char __user *buf, size_t size, loff_t *ppos)
{
	int ret;
	ssize_t cnt = 0;
	char *page = NULL;
	unsigned int input = 0;

	page = kzalloc(128, GFP_KERNEL);
	if (IS_ERR_OR_NULL(page))
		return -ENOMEM;
	cnt = simple_write_to_buffer(page, 128, ppos, buf, size);
	if (cnt <= 0)
		return -EINVAL;
	if (sscanf(page, "%u", &input) != 1)
		return -EINVAL;
























	set_lct_tp_proximity_data(0);	/* as stock: a write always resets the state */
	TP_LOGW("Set Touchpad proximity successfully!\n");

exit:
	kfree(page);
	return cnt;
}

static loff_t lct_proc_tp_proximity_data_lseek(struct file *file, loff_t offset, int whence)
{
	loff_t new_pos = 0;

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


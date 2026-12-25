// SPDX-License-Identifier: GPL-2.0
/*
 * wdc_cld.c - defragmentation hooks for WDC devices, written from the stock module
 */
#include "mi_cld.h"
#include "../mi_ufshcd.h"

#define QUERY_FLAG_IDN_WDC_ENABLE	0xFF
#define QUERY_ATTR_IDN_WDC_LEVEL	0xFF
#define QUERY_ATTR_IDN_WDC_STATUS	0xFE

int wdc_get_frag_level(struct ufscld_dev *cld, int *frag_level)
{
	struct ufs_hba *hba = cld->hba;
	int ret = 0, attr = -1;

	ret = ufshcd_query_attr_retry(hba, UPIU_QUERY_OPCODE_READ_ATTR, (enum attr_idn)QUERY_ATTR_IDN_WDC_LEVEL, 0, 0, &attr);
	if (ret)
		return ret;
	if (attr & 0x80)
		*frag_level = CLD_LEV_CRITICAL;
	else
		*frag_level = CLD_LEV_CLEAN;
	return 0;
}

int wdc_cld_set_trigger(struct ufscld_dev *cld, u32 trigger)
{
	struct ufs_hba *hba = cld->hba;

	if (trigger)
		return ufshcd_query_flag_retry(hba, UPIU_QUERY_OPCODE_SET_FLAG, (enum flag_idn)QUERY_FLAG_IDN_WDC_ENABLE, 0, NULL);
	else
		return ufshcd_query_flag_retry(hba, UPIU_QUERY_OPCODE_CLEAR_FLAG, (enum flag_idn)QUERY_FLAG_IDN_WDC_ENABLE, 0, NULL);
}

int wdc_cld_get_trigger(struct ufscld_dev *cld, u32 *trigger)
{
	struct ufs_hba *hba = cld->hba;

	return ufshcd_query_flag_retry(hba, UPIU_QUERY_OPCODE_READ_FLAG, (enum flag_idn)QUERY_FLAG_IDN_WDC_ENABLE, 0, (bool *)trigger);
}

int wdc_cld_operation_status(struct ufscld_dev *cld, int *op_status)
{
	struct ufs_hba *hba = cld->hba;
	int attr = 0;

	ufshcd_query_attr_retry(hba, UPIU_QUERY_OPCODE_READ_ATTR, (enum attr_idn)QUERY_ATTR_IDN_WDC_STATUS, 0, 0, &attr);
	if (attr == 3 || attr == 4)
		*op_status = CLD_STATUS_IDEL;
	else if (attr == 2)
		*op_status = CLD_STATUS_PROGRESSING;
	else
		*op_status = CLD_STATUS_NA;
	return 0;
}

struct ufscld_ops wdc_cld_ops = {
	.cld_get_frag_level = wdc_get_frag_level,
	.cld_set_trigger = wdc_cld_set_trigger,
	.cld_get_trigger = wdc_cld_get_trigger,
	.cld_operation_status = wdc_cld_operation_status
};

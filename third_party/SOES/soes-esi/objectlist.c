/**
 * @file objectlist.c
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-16
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "esc_coe.h"
#include "utypes.h"
#include <stddef.h>



/* 0x1000 Device Type */
static const _objd SDO1000[] =
{
    {0x00, DTYPE_UNSIGNED32, 32, ATYPE_RO, "Device Type", 0x00000000, NULL},
};

/* 0x1018 Identity Object */
static const _objd SDO1018[] =
{
    {0x00, DTYPE_UNSIGNED8,  8,  ATYPE_RO, "Max SubIndex",    4, NULL},
    {0x01, DTYPE_UNSIGNED32, 32, ATYPE_RO, "Vendor ID",       0x00000000u, NULL},
    {0x02, DTYPE_UNSIGNED32, 32, ATYPE_RO, "Product Code",    0x0000A001u, NULL},
    {0x03, DTYPE_UNSIGNED32, 32, ATYPE_RO, "Revision Number", 0x00000001u, NULL},
    {0x04, DTYPE_UNSIGNED32, 32, ATYPE_RO, "Serial Number",   0, &Obj.serial},
};

/* 0x1600 RxPDO mapping: 0x70000120 = 0x7000:01, 32 bits */
static const _objd SDO1600[] =
{
    {0x00, DTYPE_UNSIGNED8,  8,  ATYPE_RO, "Max SubIndex", 1,          NULL},
    {0x01, DTYPE_UNSIGNED32, 32, ATYPE_RO, "RxPDO entry",  0x70000120, NULL},
};

/* 0x1A00 TxPDO mapping: 0x60000120 = 0x6000:01, 32 bits */
static const _objd SDO1A00[] =
{
    {0x00, DTYPE_UNSIGNED8,  8,  ATYPE_RO, "Max SubIndex", 1,          NULL},
    {0x01, DTYPE_UNSIGNED32, 32, ATYPE_RO, "TxPDO entry",  0x60000120, NULL},
};

/* 0x1C00 Sync Manager Communication Type */
static const _objd SDO1C00[] =
{
    {0x00, DTYPE_UNSIGNED8, 8, ATYPE_RO, "Max SubIndex", 4, NULL},
    {0x01, DTYPE_UNSIGNED8, 8, ATYPE_RO, "SM0 Type",     1, NULL},
    {0x02, DTYPE_UNSIGNED8, 8, ATYPE_RO, "SM1 Type",     2, NULL},
    {0x03, DTYPE_UNSIGNED8, 8, ATYPE_RO, "SM2 Type",     3, NULL},
    {0x04, DTYPE_UNSIGNED8, 8, ATYPE_RO, "SM3 Type",     4, NULL},
};

/* 0x1C12 Sync Manager 2 PDO Assignment */
static const _objd SDO1C12[] =
{
    {0x00, DTYPE_UNSIGNED8,  8,  ATYPE_RO, "Max SubIndex", 1,      NULL},
    {0x01, DTYPE_UNSIGNED16, 16, ATYPE_RO, "RxPDO Mapping", 0x1600, NULL},
};

/* 0x1C13 Sync Manager 3 PDO Assignment */
static const _objd SDO1C13[] =
{
    {0x00, DTYPE_UNSIGNED8,  8,  ATYPE_RO, "Max SubIndex", 1,      NULL},
    {0x01, DTYPE_UNSIGNED16, 16, ATYPE_RO, "TxPDO Mapping", 0x1A00, NULL},
};

/* 0x6000 TxPDO data */
static const _objd SDO6000[] =
{
    {0x00, DTYPE_UNSIGNED8,  8,  ATYPE_RO,                 "Max SubIndex", 1,
NULL},
    {0x01, DTYPE_UNSIGNED32, 32, ATYPE_RO | ATYPE_TXPDO, "TxCounter",    0,
&Obj.txcounter},
};

/* 0x7000 RxPDO data */
static const _objd SDO7000[] =
{
    {0x00, DTYPE_UNSIGNED8,  8,  ATYPE_RO,                 "Max SubIndex", 1,
NULL},
    {0x01, DTYPE_UNSIGNED32, 32, ATYPE_RO | ATYPE_RXPDO, "RxCounter",    0,
&Obj.rxcounter},
};

const _objectlist SDOobjects[] =
{
    {0x1000, OTYPE_VAR,    0, 0, "Device Type",                          SDO1000},
    {0x1018, OTYPE_RECORD, 4, 0, "Identity Object",                      SDO1018},
    {0x1600, OTYPE_RECORD, 1, 0, "RxPDO mapping",                        SDO1600},
    {0x1A00, OTYPE_RECORD, 1, 0, "TxPDO mapping",                        SDO1A00},
    {0x1C00, OTYPE_ARRAY,  4, 0, "Sync Manager Communication Type",      SDO1C00},
    {0x1C12, OTYPE_ARRAY,  1, 0, "Sync Manager 2 PDO Assignment",        SDO1C12},
    {0x1C13, OTYPE_ARRAY,  1, 0, "Sync Manager 3 PDO Assignment",        SDO1C13},
    {0x6000, OTYPE_RECORD, 1, 0, "TxPDO data",                           SDO6000},
    {0x7000, OTYPE_RECORD, 1, 0, "RxPDO data",                           SDO7000},
    {0xffff, 0xff, 0xff, 0xff, NULL, NULL}
};
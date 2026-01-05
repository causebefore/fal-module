/**
 ******************************************************************************
 * @file    FAL.h
 * @brief   Flash抽象层头文件
 ******************************************************************************
 */

#ifndef __FAL_H
#define __FAL_H

#include "FAL_cfg.h"
#include "common.h"
#include "stm32f10x.h"

#include <stdbool.h>
#include <stdint.h>

/* ========== 类型定义 ========== */

/* Flash硬件操作接口 */
typedef struct
{
    int (*init)(void);
    int (*read)(uint32_t addr, uint8_t* buf, size_t size);
    int (*write)(uint32_t addr, const uint8_t* buf, size_t size);
    int (*erase)(uint32_t addr, size_t size);
} flash_ops_t;

/* Flash设备结构体 */
typedef struct
{
    char               name[FLASH_NAME_MAX];
    uint32_t           addr;
    size_t             len;
    size_t             blk_size;
    size_t             write_gran; /* 写入粒度(字节) */
    const flash_ops_t* ops;
} flash_dev_t;
/* Flash分区结构体 */
typedef struct
{
    char               name[FLASH_NAME_MAX];
    const flash_dev_t* dev;
    uint32_t           offset;
    size_t             len;
    bool               write_protect;      /* 写保护 */
    bool               erase_before_write; /* 写前擦除 */
    bool               verify_write;       /* 写后校验 */
} flash_part_t;

/* Flash操作状态 */
typedef enum
{
    FLASH_OK = 0,
    FLASH_ERR,
    FLASH_ERR_PARAM,
    FLASH_ERR_ERASE,
    FLASH_ERR_WRITE,
    FLASH_ERR_READ,
    FLASH_ERR_VERIFY,
    FLASH_ERR_PART
} flash_err_t;

/* ========== 外部配置(定义在FAL_cfg.c) ========== */

extern const flash_part_t g_flash_part_table[];
extern const uint32_t     g_flash_part_count;
extern int                flash_dev_init(void);

/* ========== API接口 ========== */

/**
 * @brief  初始化Flash管理器
 */
flash_err_t flash_init(void);

/**
 * @brief  反初始化Flash管理器
 */
void flash_deinit(void);

/**
 * @brief  根据名称查找分区
 */
const flash_part_t* flash_find_part(const char* name);

/**
 * @brief  读取Flash数据
 */
flash_err_t flash_read(const char* name, uint32_t offset, uint8_t* data, uint32_t size);

/**
 * @brief  写入Flash数据
 */
flash_err_t flash_write(const char* name, uint32_t offset, const uint8_t* data, uint32_t size);

/**
 * @brief  擦除Flash扇区
 */
flash_err_t flash_erase(const char* name, uint32_t offset, uint32_t size);

/**
 * @brief  擦除整个分区
 */
flash_err_t flash_erase_part(const char* name);

/**
 * @brief  校验Flash数据
 */
flash_err_t flash_verify(const char* name, uint32_t offset, const uint8_t* data, uint32_t size);

/**
 * @brief  安全写入（带校验和重试）
 */
flash_err_t flash_safe_write(const char* name, uint32_t offset, const uint8_t* data, uint32_t size);

/* 调试接口 */
#ifdef DEBUG
void flash_print_parts(void);
#endif

#endif /* __FAL_H */

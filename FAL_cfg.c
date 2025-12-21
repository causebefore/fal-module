/**
 ******************************************************************************
 * @file    FAL_cfg.c
 * @brief   Flash抽象层配置实现
 * @note    用户根据硬件修改此文件
 ******************************************************************************
 */

#include "FAL.h"
#include "FAL_port.h"

/* ========== 硬件操作接口 ========== */

static const flash_ops_t g_internal_ops = {
    .init = internal_flash_init,
    .read = internal_flash_read,
    .write = internal_flash_write,
    .erase = internal_flash_erase,
};

static const flash_ops_t g_spi_ops = {
    .init = spi_flash_init,
    .read = spi_flash_read,
    .write = spi_flash_write,
    .erase = spi_flash_erase,
};

/* ========== 设备定义 ========== */
/* 用户根据硬件修改设备参数 */

static const flash_dev_t g_internal_dev = {
    .name = "internal",
    .addr = 0x08000000, /* 内部Flash起始地址 */
    .len = 512 * 1024,  /* 512KB */
    .blk_size = 2048,   /* 2KB页 */
    .write_gran = 2,    /* 2字节(半字) */
    .ops = &g_internal_ops,
};

static const flash_dev_t g_spi_dev = {
    .name = "spi_flash",
    .addr = 0x00000000,     /* SPI Flash起始地址 */
    .len = 8 * 1024 * 1024, /* 8MB (W25Q64) */
    .blk_size = 4096,       /* 4KB扇区 */
    .write_gran = 1,        /* 1字节 */
    .ops = &g_spi_ops,
};

/* ========== 分区表定义 ========== */
/* 用户可根据需要修改分区配置 */
/**
 * 分区表
 * 1. 名称：分区名称字符串
 * 2. 设备：所属Flash设备指针
 * 3. 偏移量：分区在设备中的起始偏移地址
 * 4. 大小：分区大小（字节）
 * 5. 写保护：是否启用写保护
 * 6. 擦后写：写入前是否自动擦除
 * 7. 校验：写入后是否校验
 */

/**
 * Note:
 * 1byte = 8 bits
 * 1KB = 1024 bytes
 * 1MB = 1024 * 1024 bytes
 * w25q64 64Mbit = 8MB （1024*1024*8） 共有 2048 个 4KB 扇区
 * stm32f103zet6 512KB
 * 一个stm32f103的flash页大小是2KB
 * w25q64的flash扇区大小是4KB 
 * 64 * 1024 是 64KB ，32个flash页
 */

const flash_part_t g_flash_part_table[] = {
    /* 名称                设备           偏移量                  大小                 写保护  擦后写  校验 */
    {"bootloader", &g_internal_dev,   0x00000000,           (64 * 1024) ,               true, false, false},
    {"app",        &g_internal_dev,   0x00010000,           (128 * 1024),               true, false, false},
    {"download",   &g_internal_dev,   0x00020000,           (128 * 1024),               false, false, false},
    {"kv",         &g_internal_dev,   0x00030000,           (16 * 1024),                false, false, false},
    {"user",       &g_internal_dev,   0x00040000,           (16 * 1024),                false, false, false},
    {"littlefs",   &g_spi_dev,        0x00000000,           (4 * 1024 * 1024),          false, false, false},
};

const uint32_t g_flash_part_count = sizeof(g_flash_part_table) / sizeof(flash_part_t);

/* ========== 设备初始化函数 ========== */

int flash_dev_init(void)
{

    for (uint32_t i = 0; i < g_flash_part_count; i++)
    {

        const flash_dev_t *dev = g_flash_part_table[i].dev;
        if (dev == NULL)
        {
            return -1;
        }
        if (dev->ops->init() != 0)
        {
            return -1;
        }
    }

    return 0;
}

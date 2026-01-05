/**
 ******************************************************************************
 * @file    FAL.c
 * @brief   Flash抽象层实现
 ******************************************************************************
 */

#include "FAL.h"

#include <stdio.h>
#include <string.h>

#ifdef DEBUG
    #define FLASH_DBG(fmt, ...) printf("[FLASH] " fmt "\r\n", ##__VA_ARGS__)
#else
    #define FLASH_DBG(fmt, ...)
#endif

/* 使用FAL_cfg.c中定义的分区表 */
#define g_part_table g_flash_part_table
#define g_part_count g_flash_part_count

/* ========== 私有变量 ========== */

static bool    g_initialized = false;
static uint8_t g_verify_buf[FLASH_VERIFY_BUF_SIZE];

/* ========== 私有函数声明 ========== */

static bool check_access(const flash_part_t* p, uint32_t offset, uint32_t size);

/* ========== API实现 ========== */

flash_err_t flash_init(void)
{
    if (g_initialized)
    {
        return FLASH_OK;
    }

    FLASH_DBG("Initializing flash devices");

    if (flash_dev_init() != 0)
    {
        FLASH_DBG("Flash device init failed");
        return FLASH_ERR;
    }

    g_initialized = true;
    FLASH_DBG("Flash initialized");
    return FLASH_OK;
}

void flash_deinit(void)
{
    g_initialized = false;
}

const flash_part_t* flash_find_part(const char* name)
{
    if (name == NULL)
    {
        return NULL;
    }

    for (uint32_t i = 0; i < g_part_count; i++)
    {
        if (strcmp(g_part_table[i].name, name) == 0)
        {
            return &g_part_table[i];
        }
    }

    return NULL;
}

flash_err_t flash_read(const char* name, uint32_t offset, uint8_t* data, uint32_t size)
{
    if (!g_initialized || data == NULL || size == 0)
    {
        return FLASH_ERR_PARAM;
    }
    if (!name)
    {
        return FLASH_ERR_PARAM;
    }
    const flash_part_t* p = flash_find_part(name);
    if (p == NULL)
    {
        return FLASH_ERR_PART;
    }

    // 检查访问范围
    if (!check_access(p, offset, size))
    {
        return FLASH_ERR_PART;
    }

    uint32_t addr = p->dev->addr + p->offset + offset;
    if (p->dev == NULL || p->dev->ops == NULL || p->dev->ops->read == NULL || p->dev->ops->write == NULL ||
        p->dev->ops->erase == NULL)
    {
        return FLASH_ERR;
    }

    if (p->dev->ops->read(addr, data, size) < 0)
    {
        return FLASH_ERR_READ;
    }

    return FLASH_OK;
}

flash_err_t flash_write(const char* name, uint32_t offset, const uint8_t* data, uint32_t size)
{
    if (!g_initialized || data == NULL || size == 0)
    {
        return FLASH_ERR_PARAM;
    }
    if (!name)
    {
        return FLASH_ERR_PARAM;
    }
    const flash_part_t* p = flash_find_part(name);
    if (p == NULL)
    {
        return FLASH_ERR_PART;
    }

    if (p->write_protect)
    {
        return FLASH_ERR;
    }

    if (!check_access(p, offset, size))
    {
        return FLASH_ERR_PART;
    }

    uint32_t addr = p->dev->addr + p->offset + offset;
    if (p->dev == NULL || p->dev->ops == NULL || p->dev->ops->read == NULL || p->dev->ops->write == NULL ||
        p->dev->ops->erase == NULL)
    {
        return FLASH_ERR;
    }
    /* 写前擦除 */
    if (p->erase_before_write)
    {
        uint32_t blk        = p->dev->blk_size;
        uint32_t start_blk  = offset / blk;
        uint32_t end_blk    = (offset + size - 1) / blk;
        uint32_t erase_size = (end_blk - start_blk + 1) * blk;
        uint32_t erase_addr = p->dev->addr + p->offset + start_blk * blk;

        if (p->dev->ops->erase(erase_addr, erase_size) < 0)
        {
            return FLASH_ERR_ERASE;
        }
    }

    /* 写入 */
    if (p->dev->ops->write(addr, data, size) < 0)
    {
        return FLASH_ERR_WRITE;
    }

    /* 写后校验 */
    if (p->verify_write)
    {
        return flash_verify(name, offset, data, size);
    }

    return FLASH_OK;
}

flash_err_t flash_erase(const char* name, uint32_t offset, uint32_t size)
{
    if (!g_initialized || size == 0)
    {
        return FLASH_ERR_PARAM;
    }
    if (!name)
    {
        return FLASH_ERR_PARAM;
    }
    const flash_part_t* p = flash_find_part(name);
    if (p == NULL)
    {
        return FLASH_ERR_PART;
    }

    if (p->write_protect)
    {
        return FLASH_ERR;
    }

    if (!check_access(p, offset, size))
    {
        return FLASH_ERR_PART;
    }

    uint32_t addr = p->dev->addr + p->offset + offset;
    if (p->dev == NULL || p->dev->ops == NULL || p->dev->ops->read == NULL || p->dev->ops->write == NULL ||
        p->dev->ops->erase == NULL)
    {
        return FLASH_ERR;
    }
    if (p->dev->ops->erase(addr, size) < 0)
    {
        return FLASH_ERR_ERASE;
    }

    return FLASH_OK;
}

flash_err_t flash_erase_part(const char* name)
{
    if (!g_initialized)
    {
        return FLASH_ERR_PARAM;
    }
    if (!name)
    {
        return FLASH_ERR_PARAM;
    }
    const flash_part_t* p = flash_find_part(name);
    if (p == NULL)
    {
        return FLASH_ERR_PART;
    }
    if (p->dev == NULL || p->dev->ops == NULL || p->dev->ops->read == NULL || p->dev->ops->write == NULL ||
        p->dev->ops->erase == NULL)
    {
        return FLASH_ERR;
    }
    return flash_erase(name, 0, p->len);
}

flash_err_t flash_verify(const char* name, uint32_t offset, const uint8_t* data, uint32_t size)
{
    if (!g_initialized || data == NULL || size == 0)
    {
        return FLASH_ERR_PARAM;
    }
    if (!name)
    {
        return FLASH_ERR_PARAM;
    }
    uint32_t       remaining  = size;
    uint32_t       cur_offset = offset;
    const uint8_t* cur_data   = data;

    while (remaining > 0)
    {
        uint32_t chunk = (remaining > FLASH_VERIFY_BUF_SIZE) ? FLASH_VERIFY_BUF_SIZE : remaining;

        flash_err_t err = flash_read(name, cur_offset, g_verify_buf, chunk);
        if (err != FLASH_OK)
        {
            return err;
        }

        if (memcmp(cur_data, g_verify_buf, chunk) != 0)
        {
            return FLASH_ERR_VERIFY;
        }

        remaining -= chunk;
        cur_offset += chunk;
        cur_data += chunk;
    }

    return FLASH_OK;
}

flash_err_t flash_safe_write(const char* name, uint32_t offset, const uint8_t* data, uint32_t size)
{
    flash_err_t err;
    if (!g_initialized || data == NULL || size == 0)
    {
        return FLASH_ERR_PARAM;
    }
    if (!name)
    {
        return FLASH_ERR_PARAM;
    }
    for (uint32_t i = 0; i < FLASH_RETRY_DEFAULT; i++)
    {
        err = flash_write(name, offset, data, size);

        if (err == FLASH_OK)
        {
            err = flash_verify(name, offset, data, size);
            if (err == FLASH_OK)
            {
                return FLASH_OK;
            }
        }

        /* 重试前擦除 */
        if (i < FLASH_RETRY_DEFAULT - 1)
        {
            flash_erase(name, offset, size);
        }
    }

    return err;
}

/* ========== 私有函数实现 ========== */

static bool check_access(const flash_part_t* p, uint32_t offset, uint32_t size)
{
    return (offset < p->len) && ((offset + size) <= p->len);
}

#ifdef DEBUG
void flash_print_parts(void)
{
    printf("Flash Partitions:\n");
    printf("%-12s %-10s %-10s %-8s %-4s\n", "Name", "Device", "Offset", "Size", "WP");
    printf("------------------------------------------------\n");

    for (uint32_t i = 0; i < g_part_count; i++)
    {
        const flash_part_t* p = &g_part_table[i];
        printf("%-12s %-10s 0x%08X %-8u %-4s\n",
               p->name,
               p->dev->name,
               p->offset,
               p->len,
               p->write_protect ? "Yes" : "No");
    }
}
#endif

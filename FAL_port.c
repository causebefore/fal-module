/**
 ******************************************************************************
 * @file    flash_hw_port.c
 * @author  [Your Name]
 * @version V2.0
 * @date    2025-12-20
 * @brief   Flash硬件接口移植层实现文件
 ******************************************************************************
 */

#include "FAL_port.h"
#include "bsp_flash.h"
#include "bsp_spi_flash.h"

/* 调试输出宏 */
#ifdef DEBUG
    #include <stdio.h>
    #define HW_DEBUG(fmt, ...) printf("[FLASH_HW] " fmt "\r\n", ##__VA_ARGS__)
    #define HW_ERROR(fmt, ...) printf("[FLASH_HW ERROR] " fmt "\r\n", ##__VA_ARGS__)
#else
    #define HW_DEBUG(fmt, ...)
    #define HW_ERROR(fmt, ...)
#endif

/* SPI Flash ID定义 */
#ifndef sFLASH_ID
    #define sFLASH_ID 0XEF4017 /* W25Q64 */
#endif

/* ========== 内部Flash硬件接口实现 ========== */

/**
 * @brief  初始化内部Flash
 */
int internal_flash_init(void)
{
    /* 内部Flash通常不需要额外初始化 */
    HW_DEBUG("Internal flash initialized");
    return FLASH_HW_OK;
}

/**
 * @brief  读取内部Flash数据
 */
int internal_flash_read(uint32_t addr, uint8_t* buf, size_t size)
{
    if (buf == NULL || size == 0)
    {
        return FLASH_HW_INVALID_PARAM;
    }

    int result = bsp_ReadFlash(addr, buf, size);
    if (result <= 0)
    {
        HW_ERROR("Internal flash read failed at 0x%08X", addr);
        return FLASH_HW_ERROR;
    }

    return result;
}

/**
 * @brief  写入内部Flash数据
 */
int internal_flash_write(uint32_t addr, const uint8_t* buf, size_t size)
{
    if (buf == NULL || size == 0)
    {
        return FLASH_HW_INVALID_PARAM;
    }

    int result = bsp_WriteFlash(addr, (uint8_t*) buf, size);
    if (result <= 0)
    {
        HW_ERROR("Internal flash write failed at 0x%08X", addr);
        return FLASH_HW_ERROR;
    }

    return result;
}

/**
 * @brief  擦除内部Flash数据
 */
int internal_flash_erase(uint32_t addr, size_t size)
{
    if (size == 0)
    {
        return FLASH_HW_INVALID_PARAM;
    }

    int result = bsp_EraseFlash(addr, size);
    if (result <= 0)
    {
        HW_ERROR("Internal flash erase failed at 0x%08X", addr);
        return FLASH_HW_ERROR;
    }

    return result;
}

/* ========== SPI Flash硬件接口实现 ========== */

/**
 * @brief  初始化SPI Flash
 */
int spi_flash_init(void)
{
    /* 初始化SPI Flash */
    SPI_FLASH_Init();

    /* 检查Flash ID */
    uint32_t flash_id = SPI_FLASH_ReadID();
    if (flash_id != sFLASH_ID)
    {
        HW_ERROR("SPI Flash ID mismatch: expected 0x%X, got 0x%X", sFLASH_ID, flash_id);
        return FLASH_HW_ERROR;
    }

    HW_DEBUG("SPI Flash initialized, ID: 0x%X", flash_id);
    return FLASH_HW_OK;
}

/**
 * @brief  读取SPI Flash数据
 */
int spi_flash_read(uint32_t addr, uint8_t* buf, size_t size)
{
    if (buf == NULL || size == 0)
    {
        return FLASH_HW_INVALID_PARAM;
    }

    SPI_FLASH_BufferRead(buf, addr, size);
    /* SPI Flash读取通常不返回错误，假设总是成功 */
    return size;
}

/**
 * @brief  写入SPI Flash数据
 */
int spi_flash_write(uint32_t addr, const uint8_t* buf, size_t size)
{
    if (buf == NULL || size == 0)
    {
        return FLASH_HW_INVALID_PARAM;
    }

    SPI_FLASH_BufferWrite((uint8_t*) buf, addr, size);
    /* SPI Flash写入通常不返回错误，假设总是成功 */
    return size;
}

/**
 * @brief  擦除SPI Flash数据
 */
int spi_flash_erase(uint32_t addr, size_t size)
{
    if (size == 0)
    {
        return FLASH_HW_INVALID_PARAM;
    }

    /* SPI Flash需要按扇区擦除 */
    uint32_t sector_size = 4096;                      /* 4KB扇区 */
    uint32_t sector_addr = addr & ~(sector_size - 1); /* 对齐到扇区 */
    uint32_t end_addr    = addr + size;

    while (sector_addr < end_addr)
    {
        SPI_FLASH_SectorErase(sector_addr);
        sector_addr += sector_size;
    }

    return size;
}

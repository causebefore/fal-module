/**
 ******************************************************************************
 * @file    flash_hw_port.h
 * @author  [Your Name]
 * @version V2.0
 * @date    2025-12-20
 * @brief   Flash硬件接口移植层头文件
 ******************************************************************************
 * @attention
 *
 * 此文件定义了Flash硬件抽象层，将具体的硬件操作从FAL系统中分离出来
 * 便于移植到不同的硬件平台
 *
 ******************************************************************************
 */

#ifndef __FAL_PORT_H
#define __FAL_PORT_H

#include <stdint.h>
#include <stddef.h>

/* 错误码定义 */
#define FLASH_HW_OK                 0
#define FLASH_HW_ERROR             -1
#define FLASH_HW_TIMEOUT           -2
#define FLASH_HW_INVALID_PARAM     -3

/* 硬件操作接口声明 */

/* ========== 内部Flash硬件接口 ========== */

/**
 * @brief  初始化内部Flash
 * @retval 0: 成功, <0: 失败
 */
int internal_flash_init(void);

/**
 * @brief  读取内部Flash数据
 * @param  addr: 绝对地址
 * @param  buf: 数据缓冲区
 * @param  size: 读取大小
 * @retval 实际读取大小，<0表示错误
 */
int internal_flash_read(uint32_t addr, uint8_t *buf, size_t size);

/**
 * @brief  写入内部Flash数据
 * @param  addr: 绝对地址
 * @param  buf: 数据缓冲区
 * @param  size: 写入大小
 * @retval 实际写入大小，<0表示错误
 */
int internal_flash_write(uint32_t addr, const uint8_t *buf, size_t size);

/**
 * @brief  擦除内部Flash数据
 * @param  addr: 绝对地址
 * @param  size: 擦除大小
 * @retval 实际擦除大小，<0表示错误
 */
int internal_flash_erase(uint32_t addr, size_t size);

/* ========== SPI Flash硬件接口 ========== */

/**
 * @brief  初始化SPI Flash
 * @retval 0: 成功, <0: 失败
 */
int spi_flash_init(void);

/**
 * @brief  读取SPI Flash数据
 * @param  addr: 绝对地址
 * @param  buf: 数据缓冲区
 * @param  size: 读取大小
 * @retval 实际读取大小，<0表示错误
 */
int spi_flash_read(uint32_t addr, uint8_t *buf, size_t size);

/**
 * @brief  写入SPI Flash数据
 * @param  addr: 绝对地址
 * @param  buf: 数据缓冲区
 * @param  size: 写入大小
 * @retval 实际写入大小，<0表示错误
 */
int spi_flash_write(uint32_t addr, const uint8_t *buf, size_t size);

/**
 * @brief  擦除SPI Flash数据
 * @param  addr: 绝对地址
 * @param  size: 擦除大小
 * @retval 实际擦除大小，<0表示错误
 */
int spi_flash_erase(uint32_t addr, size_t size);

#endif /* __FAL_PORT_H */

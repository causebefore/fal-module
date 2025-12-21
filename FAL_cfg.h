/**
 ******************************************************************************
 * @file    FAL_cfg.h
 * @brief   Flash抽象层配置文件
 * @note    用户可根据硬件修改此文件
 ******************************************************************************
 */

/* ========== 功能配置 ========== */

#ifndef __FAL_CFG_H
#define __FAL_CFG_H

#define FLASH_RETRY_DEFAULT     3       /* 默认重试次数 */
#define FLASH_VERIFY_BUF_SIZE   256     /* 校验缓冲区大小 */
#define FLASH_NAME_MAX          16      /* 名称最大长度 */
#define FLASH_PART_COUNT        6       /* 分区数量 */

/* ========== 分区名称定义 ========== */

#define PART_NAME_BOOTLOADER    "bootloader"
#define PART_NAME_APP           "app"
#define PART_NAME_DOWNLOAD      "download"
#define PART_NAME_CONFIG        "config"
#define PART_NAME_LOG           "log"
#define PART_NAME_USER          "user"
#define PART_NAME_OTA           "ota"
#define PART_NAME_LITTLEFS      "littlefs"

/* ========== 分区布局配置 ========== */
#define PART_BOOTLOADER_OFFSET  0x00000000
#define PART_BOOTLOADER_SIZE    (64 * 1024)          /* 64KB */

#define PART_APP_OFFSET         0x00010000
#define PART_APP_SIZE           (128 * 1024)         /* 128KB */

#define PART_DOWNLOAD_OFFSET      0x00020000
#define PART_DOWNLOAD_SIZE        (128 * 1024)       /* 128KB */

#define PART_CONFIG_OFFSET      0x00030000
#define PART_CONFIG_SIZE        (64 * 1024)          /* 64KB */



#define PART_LOG_OFFSET         0x00000000
#define PART_LOG_SIZE           (2 * 1024 * 1024)   /* 2MB */

#define PART_USER_OFFSET        0x00200000
#define PART_USER_SIZE          (4 * 1024 * 1024)   /* 4MB */

#define PART_OTA_OFFSET         0x00600000
#define PART_OTA_SIZE           (2 * 1024 * 1024)   /* 2MB */

#endif /* __FAL_CFG_H */

/**
 ******************************************************************************
 * @file    FAL_test.c
 * @brief   FAL模块测试用例
 ******************************************************************************
 */

#include "FAL.h"

#include <stdio.h>
#include <string.h>

/* 测试缓冲区 */
#define TEST_BUF_SIZE 256
static uint8_t g_write_buf[TEST_BUF_SIZE];
static uint8_t g_read_buf[TEST_BUF_SIZE];

/* 测试结果统计 */
static uint32_t g_test_pass = 0;
static uint32_t g_test_fail = 0;

/* 测试宏 */
#define TEST_ASSERT(cond, msg)                                                                                         \
    do                                                                                                                 \
    {                                                                                                                  \
        if (cond)                                                                                                      \
        {                                                                                                              \
            printf("  [PASS] %s\n", msg);                                                                              \
            g_test_pass++;                                                                                             \
        }                                                                                                              \
        else                                                                                                           \
        {                                                                                                              \
            printf("  [FAIL] %s\n", msg);                                                                              \
            g_test_fail++;                                                                                             \
        }                                                                                                              \
    }                                                                                                                  \
    while (0)

#define TEST_BEGIN(name) printf("\n=== Test: %s ===\n", name)
#define TEST_END()

/**
 * @brief  测试初始化
 */
static void test_init(void)
{
    TEST_BEGIN("flash_init");

    flash_err_t err = flash_init();
    TEST_ASSERT(err == FLASH_OK, "flash_init() returns FLASH_OK");

    /* 重复初始化应返回OK */
    err = flash_init();
    TEST_ASSERT(err == FLASH_OK, "flash_init() twice returns FLASH_OK");

    TEST_END();
}

/**
 * @brief  测试分区查找
 */
static void test_find_part(void)
{
    TEST_BEGIN("flash_find_part");

    const flash_part_t* p;

    /* 查找存在的分区 */
    p = flash_find_part(PART_NAME_USER);
    TEST_ASSERT(p != NULL, "find 'user' partition");

    if (p)
    {
        TEST_ASSERT(strcmp(p->name, PART_NAME_USER) == 0, "partition name matches");
        printf("    -> offset=0x%08X, size=%u\n", p->offset, p->len);
    }

    /* 查找不存在的分区 */
    p = flash_find_part("invalid");
    TEST_ASSERT(p == NULL, "find invalid partition returns NULL");

    /* NULL参数 */
    p = flash_find_part(NULL);
    TEST_ASSERT(p == NULL, "find NULL returns NULL");

    TEST_END();
}

/**
 * @brief  测试读写擦除 (使用user分区，无写保护)
 */
static void test_read_write_erase(void)
{
    TEST_BEGIN("read/write/erase on 'user' partition");

    flash_err_t err;
    const char* part   = PART_NAME_USER;
    uint32_t    offset = 0;

    /* 准备测试数据 */
    for (int i = 0; i < TEST_BUF_SIZE; i++)
    {
        g_write_buf[i] = (uint8_t) (i & 0xFF);
    }
    memset(g_read_buf, 0, TEST_BUF_SIZE);

    /* 擦除 */
    err = flash_erase(part, offset, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_OK, "flash_erase() returns FLASH_OK");

    /* 读取擦除后的数据 (应全为0xFF) */
    err = flash_read(part, offset, g_read_buf, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_OK, "flash_read() after erase returns FLASH_OK");

    bool all_ff = true;
    for (int i = 0; i < TEST_BUF_SIZE; i++)
    {
        if (g_read_buf[i] != 0xFF)
        {
            all_ff = false;
            break;
        }
    }
    TEST_ASSERT(all_ff, "erased data is all 0xFF");

    /* 写入 */
    err = flash_write(part, offset, g_write_buf, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_OK, "flash_write() returns FLASH_OK");

    /* 读取并验证 */
    memset(g_read_buf, 0, TEST_BUF_SIZE);
    err = flash_read(part, offset, g_read_buf, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_OK, "flash_read() returns FLASH_OK");

    bool match = (memcmp(g_write_buf, g_read_buf, TEST_BUF_SIZE) == 0);
    TEST_ASSERT(match, "read data matches written data");

    TEST_END();
}

/**
 * @brief  测试校验功能
 */
static void test_verify(void)
{
    TEST_BEGIN("flash_verify");

    flash_err_t err;
    const char* part   = PART_NAME_USER;
    uint32_t    offset = 0;

    /* 校验刚写入的数据 */
    err = flash_verify(part, offset, g_write_buf, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_OK, "flash_verify() with correct data returns FLASH_OK");

    /* 修改数据后校验应失败 */
    g_write_buf[0] ^= 0xFF;
    err = flash_verify(part, offset, g_write_buf, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_ERR_VERIFY, "flash_verify() with wrong data returns FLASH_ERR_VERIFY");
    g_write_buf[0] ^= 0xFF; /* 恢复 */

    TEST_END();
}

/**
 * @brief  测试安全写入
 */
static void test_safe_write(void)
{
    TEST_BEGIN("flash_safe_write");

    flash_err_t err;
    const char* part   = PART_NAME_USER;
    uint32_t    offset = 4096; /* 使用不同的偏移 */

    /* 准备数据 */
    for (int i = 0; i < TEST_BUF_SIZE; i++)
    {
        g_write_buf[i] = (uint8_t) (0xAA ^ i);
    }

    /* 安全写入 */
    err = flash_safe_write(part, offset, g_write_buf, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_OK, "flash_safe_write() returns FLASH_OK");

    /* 验证 */
    err = flash_verify(part, offset, g_write_buf, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_OK, "data verified after safe_write");

    TEST_END();
}

/**
 * @brief  测试写保护分区
 */
static void test_write_protect(void)
{
    TEST_BEGIN("write protect on 'bootloader' partition");

    flash_err_t err;
    const char* part = PART_NAME_BOOTLOADER;

    /* 写入应被拒绝 */
    err = flash_write(part, 0, g_write_buf, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_ERR, "flash_write() to protected partition returns FLASH_ERR");

    /* 擦除应被拒绝 */
    err = flash_erase(part, 0, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_ERR, "flash_erase() on protected partition returns FLASH_ERR");

    TEST_END();
}

/**
 * @brief  测试参数错误
 */
static void test_param_error(void)
{
    TEST_BEGIN("parameter errors");

    flash_err_t err;

    /* 无效分区名 */
    err = flash_read("invalid", 0, g_read_buf, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_ERR_PART, "read invalid partition returns FLASH_ERR_PART");

    /* NULL数据指针 */
    err = flash_read(PART_NAME_USER, 0, NULL, TEST_BUF_SIZE);
    TEST_ASSERT(err == FLASH_ERR_PARAM, "read with NULL data returns FLASH_ERR_PARAM");

    /* 0大小 */
    err = flash_read(PART_NAME_USER, 0, g_read_buf, 0);
    TEST_ASSERT(err == FLASH_ERR_PARAM, "read with size=0 returns FLASH_ERR_PARAM");

    /* 越界访问 */
    const flash_part_t* p = flash_find_part(PART_NAME_USER);
    if (p)
    {
        err = flash_read(PART_NAME_USER, p->len, g_read_buf, 1);
        TEST_ASSERT(err == FLASH_ERR_PART, "read beyond partition returns FLASH_ERR_PART");
    }

    TEST_END();
}

/**
 * @brief  测试擦除整个分区
 */
static void test_erase_part(void)
{
    TEST_BEGIN("flash_erase_part");

    flash_err_t err;

    /* 擦除user分区 */
    err = flash_erase_part(PART_NAME_USER);
    TEST_ASSERT(err == FLASH_OK, "flash_erase_part('user') returns FLASH_OK");

    /* 验证开头是否为0xFF */
    err = flash_read(PART_NAME_USER, 0, g_read_buf, TEST_BUF_SIZE);
    if (err == FLASH_OK)
    {
        bool all_ff = true;
        for (int i = 0; i < TEST_BUF_SIZE; i++)
        {
            if (g_read_buf[i] != 0xFF)
            {
                all_ff = false;
                break;
            }
        }
        TEST_ASSERT(all_ff, "partition start is all 0xFF after erase");
    }

    TEST_END();
}

/**
 * @brief  运行所有FAL测试
 */
void fal_test_run(void)
{
    printf("\n");
    printf("========================================\n");
    printf("          FAL Module Test Suite        \n");
    printf("========================================\n");

    g_test_pass = 0;
    g_test_fail = 0;

    /* 运行测试 */
    test_init();
    test_find_part();
    test_read_write_erase();
    test_verify();
    test_safe_write();
    test_write_protect();
    test_param_error();
    test_erase_part();

    /* 打印结果 */
    printf("\n========================================\n");
    printf("  Results: %u passed, %u failed\n", g_test_pass, g_test_fail);
    printf("========================================\n\n");

#ifdef DEBUG
    flash_print_parts();
#endif
}

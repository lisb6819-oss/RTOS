#include "usmart.h"
#include "led_service.h"
#include "buzzer_service.h"
#include "FreeRTOS.h"
#include "task.h"
#include "st7789.h"

/* 堆查询返回 size_t，转换为 USMART 调用时使用的 uint32_t。 */
static uint32_t GetHeap(void)    { return xPortGetFreeHeapSize(); }
static uint32_t GetMinHeap(void) { return xPortGetMinimumEverFreeHeapSize(); }

/* 左侧是实际函数地址，右侧是串口命令声明。 */
struct _m_usmart_nametab usmart_nametab[] = {
    {(void *)LEDService_Set,         "bool LEDService_Set(uint8_t id,bool state)"},
    {(void *)LEDService_Toggle,      "bool LEDService_Toggle(uint8_t id)"},
    {(void *)BuzzerService_Request,  "void BuzzerService_Request(void)"},
    {(void *)GetHeap,                "uint32_t GetHeap(void)"},
    {(void *)GetMinHeap,             "uint32_t GetMinHeap(void)"},
    {(void *)xTaskGetTickCount,      "uint32_t GetTick(void)"},
    {(void *)uxTaskGetNumberOfTasks, "uint32_t GetTaskCount(void)"},
    {(void *)show_string,            "void show_string(uint16_t row,uint16_t col,const char *data)"},
};

struct _m_usmart_dev usmart_dev = {
    .funs = usmart_nametab,
    .init = usmart_init,
    .cmd_rec = usmart_cmd_rec,
    .exe = usmart_exe,
    .scan = usmart_scan,
    .fnum = sizeof(usmart_nametab) / sizeof(usmart_nametab[0]),
    .sptype = SP_TYPE_HEX
};

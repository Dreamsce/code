#include "pit_debug.h"
#include "fsl_clock.h"
#include "fsl_pit.h"
#include "fsl_debug_console.h"
#include "board.h"

void Debug_PitClock(void)
{
    /* 1. 时钟频率（PIT 四个通道共用同一个时钟源，无需区分实例） */
    uint32_t pitClk = CLOCK_GetFreq(kCLOCK_PitClk);
    uint32_t ipgClk = CLOCK_GetFreq(kCLOCK_IpgClk);
    uint32_t ahbClk = CLOCK_GetFreq(kCLOCK_AhbClk);
    uint32_t oscClk = CLOCK_GetFreq(kCLOCK_OscClk);

    PRINTF("\r\n===== PIT Clock Debug =====\r\n");
    PRINTF("OscClk = %u Hz\r\n", oscClk);
    PRINTF("AhbClk = %u Hz\r\n", ahbClk);
    PRINTF("IpgClk = %u Hz\r\n", ipgClk);
    PRINTF("PitClk = %u Hz\r\n", pitClk);

    /* 2. 四个通道的 LDVAL 和理论周期（用整数打印，避免浮点依赖） */
    for (uint32_t ch = 0; ch < 4U; ch++)
    {
        uint32_t ldval = PIT->CHANNEL[ch].LDVAL;
        uint64_t ns    = 0U;

        if (ldval > 0U)
        {
            ns = (uint64_t)(ldval + 1U) * 1000000000ULL / pitClk;
        }

        PRINTF("CH%u: LDVAL=%u, period=%u.%03u ms\r\n",
               (unsigned)ch,
               (unsigned)ldval,
               (unsigned)(ns / 1000000ULL),          /* 整数毫秒 */
               (unsigned)((ns % 1000000ULL) / 1000ULL) /* 小数毫秒 */);
    }

    /* 3. 直接读寄存器，核对分频配置 */
    uint32_t cscmr1 = CCM->CSCMR1;
    uint32_t cbcdr  = CCM->CBCDR;

    PRINTF("CSCMR1 = 0x%08X, PERCLK_SEL=%u (0=IPG, 1=OSC24M), PERCLK_PODF=%u (div by %u)\r\n",
           (unsigned)cscmr1,
           (unsigned)((cscmr1 >> 24) & 1U),
           (unsigned)(cscmr1 & 0x7FU),
           (unsigned)((cscmr1 & 0x7FU) + 1U));
    PRINTF("CBCDR  = 0x%08X, IPG_PODF=%u (div by %u)\r\n",
           (unsigned)cbcdr,
           (unsigned)((cbcdr >> 30) & 0x7U),
           (unsigned)(((cbcdr >> 30) & 0x7U) + 1U));
    PRINTF("==========================\r\n\r\n");
}

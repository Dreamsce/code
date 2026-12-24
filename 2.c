void Debug_PitClock_Min(void)
{
    PRINTF("CSCMR1=0x%08X CBCDR=0x%08X CSCDR1=0x%08X\r\n",
           (unsigned)CCM->CSCMR1, (unsigned)CCM->CBCDR, (unsigned)CCM->CSCDR1);
    for (uint32_t ch = 0U; ch < 4U; ch++)
    {
        PRINTF("CH%u LDVAL=%u\r\n", (unsigned)ch, (unsigned)PIT->CHANNEL[ch].LDVAL);
    }
}

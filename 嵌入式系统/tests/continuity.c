#define main pause_cases_main
#include "harness.c"
#undef main

/* Compare the same motor-command sequence and elapsed time for each original mode. */
int main(void)
{
    static const DealMode modes[] = { DEAL_MODE_DDZ, DEAL_MODE_TEXAS, DEAL_MODE_CUSTOM, DEAL_MODE_SEQUENCE_TEST };
    unsigned i;
    for (i = 0; i < sizeof(modes)/sizeof(modes[0]); ++i) {
        uint32_t start, checksum = 2166136261U;
        unsigned steps = 0;
        begin_game(modes[i]);
        start = Millis();
        while (s_screen != SCR_DONE && Millis() - start < 180000U) {
            if (s_st.phase == DEAL_FEED) {
                checksum = (checksum ^ (unsigned)s_st.player) * 16777619U;
                checksum = (checksum ^ (unsigned)s_st.station) * 16777619U;
                checksum = (checksum ^ (uint16_t)Carousel_GetAngle()) * 16777619U;
                ++steps;
            }
            cycle();
        }
        expect(s_screen == SCR_DONE && steps == s_st.total_cards && steps == feed_starts, "motor sequence and total");
        printf("mode=%u feeds=%u target=%u elapsed=%u station_hash=%08X\n", (unsigned)modes[i], steps, s_st.total_cards, (unsigned)(Millis()-start), (unsigned)checksum);
    }
    return failed ? 1 : 0;
}

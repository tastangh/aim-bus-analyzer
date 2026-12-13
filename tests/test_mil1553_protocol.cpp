#include "mil1553/protocol.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    // 1. Command Word roundtrip & WC=0 -> 32 words
    mil1553::CommandWord cw{5, true, 12, 0};
    const uint16_t raw_cw = cw.encode();
    const auto dec_cw = mil1553::CommandWord::decode(raw_cw);
    assert(dec_cw.rt_address == 5);
    assert(dec_cw.transmit == true);
    assert(dec_cw.subaddress == 12);
    assert(dec_cw.word_count_field == 0);
    assert(dec_cw.effectiveWordCount() == 32);
    assert(!dec_cw.isModeCode());

    // 2. Mode Code detection (SA=0 or SA=31)
    mil1553::CommandWord mc{2, true, 0, 2};
    assert(mc.isModeCode());
    assert(mc.effectiveWordCount() == 0);
    assert(mil1553::BusAnalyzer::modeCodeName(2) == "Transmit Status Word");

    mil1553::CommandWord mc_data{2, true, 31, 18};
    assert(mc_data.isModeCode());
    assert(mc_data.effectiveWordCount() == 1);

    // 3. Status Word roundtrip & flags
    mil1553::StatusWord sw{};
    sw.rt_address = 14;
    sw.message_error = true;
    sw.service_request = true;
    sw.busy = true;
    const auto dec_sw = mil1553::StatusWord::decode(sw.encode());
    assert(dec_sw.rt_address == 14);
    assert(dec_sw.message_error && dec_sw.service_request && dec_sw.busy);
    assert(!dec_sw.terminal_flag);
    assert(dec_sw.hasAnyFlag());

    // 4. Bus timing & utilization accounting (1 Mbps, 20 us/word + 6 us RT gap)
    mil1553::BusAnalyzer analyzer;
    mil1553::BusMessage msg{};
    msg.bus = mil1553::BusId::A;
    msg.type = mil1553::TransferType::RT_TO_BC;
    msg.cmd = {1, true, 1, 10};
    msg.status.rt_address = 1;
    msg.data_words.assign(10, 0x1234);
    msg.response_time_us = 6.0;
    // 1 cmd + 1 status + 10 data = 12 words * 20 us + 6 us = 246 us
    assert(std::abs(msg.durationUs() - 246.0) < 1e-6);

    analyzer.ingest(msg);
    assert(analyzer.stats(mil1553::BusId::A).total_messages == 1);
    assert(analyzer.stats(mil1553::BusId::A).total_words == 12);
    assert(std::abs(analyzer.utilizationPercent(mil1553::BusId::A, 10000.0) - 2.46) < 1e-6);

    std::cout << "All MIL-STD-1553 protocol & bus analyzer tests passed.\n";
    return 0;
}

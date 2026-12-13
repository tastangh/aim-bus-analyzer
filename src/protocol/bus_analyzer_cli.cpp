#include "mil1553/protocol.hpp"

#include <iomanip>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    const bool csv_mode = (argc > 1 && std::string(argv[1]) == "--simulate-csv");
    mil1553::BusAnalyzer analyzer;

    // 100 ms minor frame schedule across Bus A (nominal) and Bus B (redundant)
    struct ScheduleItem {
        mil1553::BusId bus;
        mil1553::TransferType type;
        uint8_t rt;
        bool tx;
        uint8_t sa;
        uint8_t wc;
        uint64_t period_us;
    };

    const ScheduleItem schedule[] = {
        {mil1553::BusId::A, mil1553::TransferType::RT_TO_BC, 1, true,  1, 16, 2000},  // IMU 500 Hz
        {mil1553::BusId::A, mil1553::TransferType::BC_TO_RT, 2, false, 4,  8, 5000},  // RWA Cmd 200 Hz
        {mil1553::BusId::A, mil1553::TransferType::RT_TO_BC, 3, true,  2, 24, 10000}, // Star Tracker 100 Hz
        {mil1553::BusId::A, mil1553::TransferType::RT_TO_BC, 5, true,  6, 32, 20000}, // EPS Telemetry 50 Hz
        {mil1553::BusId::B, mil1553::TransferType::RT_TO_BC, 1, true,  1, 16, 4000},  // Redundant IMU 250 Hz
        {mil1553::BusId::B, mil1553::TransferType::MODE_CODE_NO_DATA, 2, true, 0, 2, 10000}, // Status poll
        {mil1553::BusId::B, mil1553::TransferType::RT_TO_RT, 4, false, 3, 12, 10000}, // AOCS->GNC 100 Hz
    };

    const uint64_t frame_us = 100000; // 100 ms minor frame
    if (csv_mode) {
        std::cout << "timestamp_us,bus,rt,sa,wc,cmd_hex,status_hex,duration_us\n";
    }

    for (const auto& item : schedule) {
        for (uint64_t t = 0; t < frame_us; t += item.period_us) {
            mil1553::BusMessage msg{};
            msg.timestamp_us = t;
            msg.bus = item.bus;
            msg.type = item.type;
            msg.cmd = {item.rt, item.tx, item.sa, static_cast<uint8_t>(item.wc == 32 ? 0 : item.wc)};
            msg.status.rt_address = item.rt;
            msg.status.service_request = (item.rt == 5 && t == 40000);
            const uint8_t eff_wc = msg.cmd.effectiveWordCount();
            msg.data_words.assign(eff_wc, static_cast<uint16_t>(0xA500u | item.rt));
            analyzer.ingest(msg);

            if (csv_mode) {
                std::cout << msg.timestamp_us << ","
                          << (msg.bus == mil1553::BusId::A ? "A" : "B") << ","
                          << static_cast<int>(msg.cmd.rt_address) << ","
                          << static_cast<int>(msg.cmd.subaddress) << ","
                          << static_cast<int>(eff_wc) << ","
                          << "0x" << std::hex << std::setw(4) << std::setfill('0') << msg.cmd.encode() << ","
                          << "0x" << std::setw(4) << std::setfill('0') << msg.status.encode() << std::dec << ","
                          << std::fixed << std::setprecision(1) << msg.durationUs() << "\n";
            }
        }
    }

    if (!csv_mode) {
        const auto& a = analyzer.stats(mil1553::BusId::A);
        const auto& b = analyzer.stats(mil1553::BusId::B);
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Bus A: " << a.total_messages << " msgs, " << a.total_words
                  << " words, utilization=" << analyzer.utilizationPercent(mil1553::BusId::A, frame_us) << "%\n";
        std::cout << "Bus B: " << b.total_messages << " msgs, " << b.total_words
                  << " words, utilization=" << analyzer.utilizationPercent(mil1553::BusId::B, frame_us) << "%\n";
    }
    return 0;
}

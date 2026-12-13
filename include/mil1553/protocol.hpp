#ifndef MIL1553_PROTOCOL_HPP
#define MIL1553_PROTOCOL_HPP

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace mil1553 {

enum class BusId : uint8_t { A = 0, B = 1 };

enum class TransferType : uint8_t {
    BC_TO_RT,
    RT_TO_BC,
    RT_TO_RT,
    MODE_CODE_NO_DATA,
    MODE_CODE_WITH_DATA,
};

struct CommandWord {
    uint8_t rt_address{0};       // 5 bits (0..31, 31 = broadcast)
    bool transmit{false};        // 1 bit  (0 = Receive, 1 = Transmit)
    uint8_t subaddress{0};       // 5 bits (0 or 31 = Mode Code)
    uint8_t word_count_field{0}; // 5 bits (0 represents 32 data words)

    uint16_t encode() const;
    static CommandWord decode(uint16_t raw);
    bool isModeCode() const { return subaddress == 0 || subaddress == 31; }
    uint8_t effectiveWordCount() const;
};

struct StatusWord {
    uint8_t rt_address{0};
    bool message_error{false};
    bool instrumentation{false};
    bool service_request{false};
    bool broadcast_received{false};
    bool busy{false};
    bool subsystem_flag{false};
    bool dynamic_bus_control{false};
    bool terminal_flag{false};

    uint16_t encode() const;
    static StatusWord decode(uint16_t raw);
    bool hasAnyFlag() const;
};

struct BusMessage {
    uint64_t timestamp_us{0};
    BusId bus{BusId::A};
    TransferType type{TransferType::BC_TO_RT};
    CommandWord cmd{};
    StatusWord status{};
    std::vector<uint16_t> data_words{};
    double response_time_us{6.0}; // MIL-STD-1553B nominal 4..12 us

    double durationUs() const;
};

struct BusStats {
    uint64_t total_messages{0};
    uint64_t total_words{0};
    uint64_t error_messages{0};
    double active_time_us{0.0};
    std::array<uint64_t, 32> rt_message_counts{};
};

class BusAnalyzer {
public:
    static constexpr double WORD_TIME_US = 20.0; // 20 bits @ 1 Mbps

    void ingest(const BusMessage& msg);
    const BusStats& stats(BusId bus) const { return stats_[static_cast<size_t>(bus)]; }
    double utilizationPercent(BusId bus, double window_us) const;
    static std::string modeCodeName(uint8_t code);

private:
    std::array<BusStats, 2> stats_{};
};

} // namespace mil1553

#endif // MIL1553_PROTOCOL_HPP

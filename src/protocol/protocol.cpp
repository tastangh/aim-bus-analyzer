#include "mil1553/protocol.hpp"

namespace mil1553 {

uint16_t CommandWord::encode() const {
    return static_cast<uint16_t>(
        ((rt_address & 0x1Fu) << 11) |
        ((transmit ? 1u : 0u) << 10) |
        ((subaddress & 0x1Fu) << 5) |
        (word_count_field & 0x1Fu));
}

CommandWord CommandWord::decode(uint16_t raw) {
    CommandWord cw{};
    cw.rt_address = static_cast<uint8_t>((raw >> 11) & 0x1Fu);
    cw.transmit = ((raw >> 10) & 0x1u) != 0u;
    cw.subaddress = static_cast<uint8_t>((raw >> 5) & 0x1Fu);
    cw.word_count_field = static_cast<uint8_t>(raw & 0x1Fu);
    return cw;
}

uint8_t CommandWord::effectiveWordCount() const {
    if (isModeCode()) {
        return (word_count_field >= 16) ? 1 : 0;
    }
    return (word_count_field == 0) ? 32 : word_count_field;
}

uint16_t StatusWord::encode() const {
    uint16_t raw = static_cast<uint16_t>((rt_address & 0x1Fu) << 11);
    if (message_error)       raw |= (1u << 10);
    if (instrumentation)     raw |= (1u << 9);
    if (service_request)     raw |= (1u << 8);
    if (broadcast_received)  raw |= (1u << 4);
    if (busy)                raw |= (1u << 3);
    if (subsystem_flag)      raw |= (1u << 2);
    if (dynamic_bus_control) raw |= (1u << 1);
    if (terminal_flag)       raw |= (1u << 0);
    return raw;
}

StatusWord StatusWord::decode(uint16_t raw) {
    StatusWord sw{};
    sw.rt_address = static_cast<uint8_t>((raw >> 11) & 0x1Fu);
    sw.message_error = ((raw >> 10) & 0x1u) != 0u;
    sw.instrumentation = ((raw >> 9) & 0x1u) != 0u;
    sw.service_request = ((raw >> 8) & 0x1u) != 0u;
    sw.broadcast_received = ((raw >> 4) & 0x1u) != 0u;
    sw.busy = ((raw >> 3) & 0x1u) != 0u;
    sw.subsystem_flag = ((raw >> 2) & 0x1u) != 0u;
    sw.dynamic_bus_control = ((raw >> 1) & 0x1u) != 0u;
    sw.terminal_flag = (raw & 0x1u) != 0u;
    return sw;
}

bool StatusWord::hasAnyFlag() const {
    return message_error || instrumentation || service_request ||
           broadcast_received || busy || subsystem_flag ||
           dynamic_bus_control || terminal_flag;
}

double BusMessage::durationUs() const {
    const size_t cmd_words = (type == TransferType::RT_TO_RT) ? 2 : 1;
    const size_t status_words = (cmd.rt_address == 31) ? 0 : ((type == TransferType::RT_TO_RT) ? 2 : 1);
    const size_t total_words = cmd_words + status_words + data_words.size();
    const double gaps = (status_words > 0) ? (response_time_us * static_cast<double>(status_words)) : 0.0;
    return static_cast<double>(total_words) * BusAnalyzer::WORD_TIME_US + gaps;
}

void BusAnalyzer::ingest(const BusMessage& msg) {
    auto& st = stats_[static_cast<size_t>(msg.bus)];
    st.total_messages += 1;
    const uint64_t cmd_words = (msg.type == TransferType::RT_TO_RT) ? 2 : 1;
    const uint64_t status_words = (msg.cmd.rt_address == 31) ? 0 : ((msg.type == TransferType::RT_TO_RT) ? 2 : 1);
    st.total_words += cmd_words + status_words + msg.data_words.size();
    if (msg.status.message_error || msg.status.busy || msg.status.terminal_flag) {
        st.error_messages += 1;
    }
    st.active_time_us += msg.durationUs();
    if (msg.cmd.rt_address < 32) {
        st.rt_message_counts[msg.cmd.rt_address] += 1;
    }
}

double BusAnalyzer::utilizationPercent(BusId bus, double window_us) const {
    if (window_us <= 0.0) {
        return 0.0;
    }
    return 100.0 * stats(bus).active_time_us / window_us;
}

std::string BusAnalyzer::modeCodeName(uint8_t code) {
    switch (code) {
        case 0:  return "Dynamic Bus Control";
        case 1:  return "Synchronize";
        case 2:  return "Transmit Status Word";
        case 3:  return "Initiate Self-Test";
        case 4:  return "Transmitter Shutdown";
        case 5:  return "Override Transmitter Shutdown";
        case 8:  return "Reset Remote Terminal";
        case 16: return "Transmit Vector Word";
        case 17: return "Synchronize (with data)";
        case 18: return "Transmit Last Command";
        case 19: return "Transmit BIT Word";
        default: return "Reserved / Vendor Mode Code";
    }
}

} // namespace mil1553

#include "log_parser.h"
#include <cstring>
#include <fstream>

LogParser::~LogParser()
{
    stopIfRunning();
}

void LogParser::parseFile(const std::string& filename)
{
    stopIfRunning();

    m_parse_progress = 0.0f;
    m_state = TaskState::InProcess;

    m_worker = std::thread(&LogParser::thread_func,
                           this,
                           filename);
}

void LogParser::stopIfRunning()
{
    m_cancel_requested = true;
    if (m_worker.joinable())
    {
        m_worker.join();
    }

    m_cancel_requested = false;
    m_state = TaskState::Waiting;
}

void LogParser::initStats(data_stats_t& stats, const data_packet_t& p)
{
    stats.temperature.min = stats.temperature.max = p.temperature;
    stats.voltage.min = stats.voltage.max = p.voltage;
    stats.rpm.min = stats.rpm.max = p.rpm;
}

void LogParser::updateStats(data_stats_t& stats, const data_packet_t& p)
{
    if (p.temperature < stats.temperature.min)
        stats.temperature.min = p.temperature;
    if (p.temperature > stats.temperature.max)
        stats.temperature.max = p.temperature;
    stats.temperature.sum += p.temperature;

    if (p.voltage < stats.voltage.min)
        stats.voltage.min = p.voltage;
    if (p.voltage > stats.voltage.max)
        stats.voltage.max = p.voltage;
    stats.voltage.sum += p.voltage;

    if (p.rpm < stats.rpm.min)
        stats.rpm.min = p.rpm;
    if (p.rpm > stats.rpm.max)
        stats.rpm.max = p.rpm;
    stats.rpm.sum += p.rpm;
}

void LogParser::finalizeStats(data_stats_t& stats)
{
    if (stats.valid_packets == 0) return;

    stats.temperature.avg = stats.temperature.sum / stats.valid_packets;
    stats.voltage.avg = stats.voltage.sum / stats.valid_packets;
    stats.rpm.avg = stats.rpm.sum / stats.valid_packets;
}

void LogParser::thread_func(LogParser* self, const std::string& filename)
{
    std::vector<data_packet_t> local_good_packets = std::move(self->m_good_packets);
    local_good_packets.clear();

    std::vector<bad_packet_t> local_bad_packets = std::move(self->m_bad_packets);
    local_bad_packets.clear();

    std::ifstream ifile(filename, std::ios::binary | std::ios::ate);
    if (!ifile)
    {
        self->m_state = TaskState::Error;
        return;
    }

    auto data_size = ifile.tellg();
    ifile.seekg(0, std::ios::beg);

    auto raw_data = std::vector<uint8_t>(data_size);
    ifile.read(reinterpret_cast<char*>(raw_data.data()), raw_data.size());
    if (ifile.gcount() != data_size)
    {
        self->m_state = TaskState::Error;
        return;
    }

    ifile.close();

    local_good_packets.reserve(raw_data.size() / sizeof(data_packet_t));
    local_bad_packets.reserve(local_good_packets.capacity() / 10);

    size_t offset = 0;
    int total_bytes = 0;
    int garbage_bytes = 0;
    int valid_packets = 0;
    int corrupted_packets = 0;

    data_stats_t local_stats{};
    bool stats_inited = false;

    while (offset + sizeof(data_packet_t) <= raw_data.size())
    {
        if (self->m_cancel_requested)
        {
            self->m_state = TaskState::Waiting;
            return;
        }
        if ((offset & 0x0FFF) == 0) {
            self->m_parse_progress = static_cast<float>(offset) / raw_data.size();
        }

        data_packet_t p;
        uint16_t hdr;
        std::memcpy(&hdr, &raw_data[offset], sizeof(hdr));
        if (hdr != p.header)
        {
            total_bytes++;
            garbage_bytes++;
            offset++;
            continue;
        }

        std::memcpy(&p, &raw_data[offset], sizeof(data_packet_t));
        auto crc16_expected = p.calcCrc16();
        if (crc16_expected != p.crc16)
        {
            total_bytes++;
            corrupted_packets++;
            offset++;

            bad_packet_t bp;
            bp.crc_expected = crc16_expected;
            bp.crc_real = p.crc16;
            bp.timestamp_ms_prev =
                local_good_packets.size() ? local_good_packets.back().timestamp_ms : 0;
            bp.data = p;
            local_bad_packets.push_back(bp);
            continue;
        }

        if (!stats_inited)
        {
            self->initStats(local_stats, p);
            stats_inited = true;
        }

        self->updateStats(local_stats, p);
        local_good_packets.push_back(p);
        total_bytes += sizeof(p);
        valid_packets++;
        offset += sizeof(p);
    }

    local_stats.valid_packets = valid_packets;
    local_stats.corrupted_packets = corrupted_packets;
    local_stats.total_packets = valid_packets + corrupted_packets;
    local_stats.total_bytes = total_bytes;
    local_stats.garbage_bytes = garbage_bytes;
    if (!local_good_packets.empty())
    {
        local_stats.time_interval =
            local_good_packets.back().timestamp_ms - local_good_packets.front().timestamp_ms;
    }
    self->finalizeStats(local_stats);

    self->m_parse_progress = 1.0f;
    self->m_stats = local_stats;
    self->m_good_packets = std::move(local_good_packets);
    self->m_bad_packets = std::move(local_bad_packets);

    self->m_state = TaskState::Complete;
}


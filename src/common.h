#ifndef COMMON_H
#define COMMON_H
#include <inttypes.h>
#include <ostream>

#pragma pack(push, 1)
struct data_packet_t
{
    uint16_t header = 0xAA55;
    uint32_t timestamp_ms;
    float temperature;
    float voltage;
    int16_t rpm;
    uint8_t status_flags;
    uint16_t crc16;

    uint16_t calcCrc16()
    {
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(this);

        uint16_t crc = 0xFFFF;
        const size_t payload_length = sizeof(data_packet_t) - sizeof(crc16);
        for (size_t i = 0; i < payload_length; ++i)
        {
            crc ^= bytes[i];
            for (int bit = 0; bit < 8; ++bit)
            {
                if (crc & 1)
                {
                    crc = (crc >> 1) ^ 0xA001;
                }
                else
                {
                    crc >>= 1;
                }
            }
        }

        return crc;
    }

    friend std::ostream& operator<<(std::ostream& os, const data_packet_t& p)
    {
        os.write(reinterpret_cast<const char*>(&p), sizeof(p));
        return os;
    }
};
#pragma pack(pop)

struct data_stats_t
{
    uint32_t total_packets;
    uint32_t valid_packets;
    uint32_t corrupted_packets;
    uint32_t total_bytes;
    uint32_t garbage_bytes;
    uint32_t time_interval;
    struct
    {
        float       min;
        float       max;
        double      sum;
        float       avg;
    } temperature;
    struct
    {
        float       min;
        float       max;
        double      sum;
        float       avg;
    } voltage;
    struct
    {
        int16_t     min;
        int16_t     max;
        int64_t     sum;
        int16_t     avg;
    } rpm;
};

struct bad_packet_t
{
    uint16_t        crc_expected;
    uint16_t        crc_real;
    uint32_t        timestamp_ms_prev;
    data_packet_t   data;
};

enum class PacketSource { GoodPackets, BadPackets };
struct bad_packet_ref_t {
    PacketSource    source;
    size_t          index;
};

enum class TaskState
{
    Waiting,
    InProcess,
    Complete,
    Error
};

#endif

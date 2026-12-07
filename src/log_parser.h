#ifndef LOG_PARSER_H
#define LOG_PARSER_H
#include <thread>
#include <vector>
#include <atomic>
#include <string>

#include "common.h"


class LogParser
{
public:
    ~LogParser();
    void parseFile(const std::string& filename = "telemetry.bin");
    void stopIfRunning();

    std::atomic<TaskState> m_state = TaskState::Waiting;
    std::atomic<float> m_parse_progress = 0.0f;

    std::vector<data_packet_t> m_good_packets;
    std::vector<bad_packet_t> m_bad_packets;
    data_stats_t m_stats{};

private:
    static void thread_func(LogParser* self,
                            const std::string& filename);
    void initStats(data_stats_t& stats, const data_packet_t& p);
    void updateStats(data_stats_t& stats, const data_packet_t& p);
    void finalizeStats(data_stats_t& stats);

    std::atomic_bool m_cancel_requested = false;
    std::thread m_worker;
};

#endif

#ifndef CSV_SAVER_H
#define CSV_SAVER_H
#include <string>
#include <vector>
#include <thread>
#include <atomic>

#include "common.h"

class CSVSaver
{
public:
    CSVSaver(const std::vector<data_packet_t>& good_packets,
             const std::vector<bad_packet_t>& bad_packets,
             const std::vector<bad_packet_ref_t>& refs);
    ~CSVSaver();
    void stopIfRunning();
    void saveToFile(const std::string& filename = "telemetry_errors.csv");

    std::atomic<TaskState> m_state = TaskState::Waiting;

private:
    static void thread_func(CSVSaver* self,
                            const std::string& filename,
                            const std::vector<data_packet_t>& good_packets,
                            const std::vector<bad_packet_t>& bad_packets,
                            const std::vector<bad_packet_ref_t>& refs);


    const std::vector<data_packet_t>& m_good_packets;
    const std::vector<bad_packet_t>& m_bad_packets;
    const std::vector<bad_packet_ref_t>& m_refs;

    std::atomic_bool m_cancel_requested = false;
    std::thread m_worker;
};

#endif // CSV_SAVER_H

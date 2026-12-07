#ifndef DATA_GENERATOR_H
#define DATA_GENERATOR_H
#include <vector>
#include <queue>
#include <thread>
#include <atomic>
#include "common.h"


class DataGenerator
{
public:
    ~DataGenerator();
    void stopIfRunning();
    void generateRandomData(int packets_count, int error_prc, const std::string& filename);
    std::atomic<TaskState> m_state = TaskState::Waiting;

 private:
    static void thread_func(DataGenerator* self,
                            int packets_count,
                            int error_prc,
                            const std::string& filename);
    static void generateData(DataGenerator* self, int packets_count);
    static void writeDataToFile(DataGenerator* self,
                                int error_prc,
                                const std::string& filename);
    static std::queue<float> makeVoltageDip(float v_max, float v_min);

    std::vector<data_packet_t> m_data;

    std::atomic_bool m_cancel_requested = false;
    std::thread m_worker;
};

#endif

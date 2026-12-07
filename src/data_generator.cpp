#include "data_generator.h"
#include <random>
#include <chrono>
#include <algorithm>
#include <fstream>

DataGenerator::~DataGenerator()
{
    stopIfRunning();
}

void DataGenerator::stopIfRunning()
{
    m_cancel_requested = true;
    if (m_worker.joinable())
    {
        m_worker.join();
    }

    m_cancel_requested = false;
    m_state = TaskState::Waiting;
}

std::queue<float> DataGenerator::makeVoltageDip(float v_max, float v_min)
{
    std::queue<float> q;

    float v = v_max;
    while (v >= v_min)
    {
        q.push(v);
        v -= 0.1;
    }
    while (v <= v_max)
    {
        q.push(v);
        v += 0.1;
    }

    return q;
}

void DataGenerator::generateRandomData(int packets_count,
                                       int error_prc,
                                       const std::string& filename)
{
    stopIfRunning();

    m_state = TaskState::InProcess;

    m_worker = std::thread(&DataGenerator::thread_func,
                           this,
                           packets_count,
                           error_prc,
                           filename);
}


void DataGenerator::thread_func(DataGenerator* self,
                                int packets_count,
                                int error_prc,
                                const std::string& filename)
{
    generateData(self, packets_count);
    if (!self->m_cancel_requested)
        writeDataToFile(self, error_prc, filename);
}

void DataGenerator::generateData(DataGenerator* self, int packets_count)
{
    std::vector<data_packet_t> local_data = std::move(self->m_data);
    local_data.clear();
    local_data.reserve(packets_count);

    uint32_t seed = static_cast<uint32_t>(
        std::random_device{}() ^
        std::chrono::high_resolution_clock::now().time_since_epoch().count()
    );
    std::mt19937 gen{ seed };

    uint32_t timestamp = 0;
    const float temp_min = 25;
    const float temp_max = 85;
    const float temp_ampl = (temp_max - temp_min) / 2;
    float temp = temp_min;
    const float voltage_max = 3.7;
    const float voltage_min = 2.5;
    float voltage = voltage_max;
    const float voltage_delta = (voltage_max - voltage_min) / (1.2 * packets_count);

    const int16_t rpm_max = 10'000;
    const int16_t rpm_min = 1'000;
    int16_t rpm = rpm_min;
    int16_t rpm_delta = 1'000;

    std::uniform_real_distribution temp_dist(-2.5, +2.5);
    std::uniform_real_distribution volt_dist(-1.0, -0.1);
    std::uniform_int_distribution randomness(1, 100);

    bool over_temp = false;
    bool under_voltage = false;

    std::queue<float> voltage_dip;

    for (int i = 0; i < packets_count; i++)
    {
        if (self->m_cancel_requested)
        {
            self->m_state = TaskState::Waiting;
            return;
        }

        data_packet_t new_packet;
        new_packet.timestamp_ms = timestamp;
        new_packet.temperature = temp;
        if (!voltage_dip.empty())
        {
            voltage = voltage_dip.front();
            voltage_dip.pop();
        }
        new_packet.voltage = voltage;
        new_packet.rpm = rpm;

        over_temp = temp > temp_max;
        under_voltage = voltage < voltage_min;
        new_packet.status_flags =
                static_cast<uint8_t>(over_temp) | (static_cast<uint8_t>(under_voltage) << 1);
        new_packet.crc16 = new_packet.calcCrc16();
        local_data.push_back(new_packet);


        timestamp += 10;
        rpm_delta = randomness(gen) <= 20 ? -rpm_delta : rpm_delta;
        rpm += rpm_delta;
        rpm = rpm > rpm_max ? rpm_max : rpm;
        rpm = rpm < rpm_min ? rpm_min : rpm;

        double angle = -M_PI / 2.0 + (2.0 * M_PI * 8.0 * i) / packets_count;
        temp = (temp_min + temp_ampl) + temp_ampl * std::sin(angle) + temp_dist(gen);


        voltage -= voltage_delta;

        bool makeDip = randomness(gen) <= 10;
        if (makeDip && voltage_dip.empty())
        {
            float v_min = voltage + volt_dist(gen);
            voltage_dip = makeVoltageDip(voltage, v_min);
        }
    }

    self->m_data = std::move(local_data);
}

void DataGenerator::writeDataToFile(DataGenerator* self,
                                    int error_prc,
                                    const std::string& filename)
{
    std::ofstream ofile(filename, std::ios::binary | std::ios::trunc);
    if (!ofile)
    {
        self->m_state = TaskState::Error;
        return;
    }

    std::vector<data_packet_t> local_data = std::move(self->m_data);

    error_prc = std::clamp(error_prc, 0, 100);

    std::mt19937 gen{std::random_device{}()};
    std::uniform_int_distribution err_dist(1, 100);
    const char garbage[] = { 1, 2, 3, 4, 5, '\0' };
    std::uniform_int_distribution len_dist(1, int(sizeof(garbage) - 1));

    for (auto packet: local_data)
    {
        if (self->m_cancel_requested)
        {
            self->m_state = TaskState::Waiting;
            return;
        }

        if (err_dist(gen) <= error_prc)
        {
            packet.crc16++;
        }
        if (err_dist(gen) <= 2)
        {
            int rand_len = len_dist(gen);
            ofile.write(garbage, rand_len);
        }
        ofile << packet;
    }

    ofile.close();
    if (!ofile)
    {
        self->m_state = TaskState::Error;
        return;
    }

    self->m_data = std::move(local_data);
    self->m_state = TaskState::Complete;
}

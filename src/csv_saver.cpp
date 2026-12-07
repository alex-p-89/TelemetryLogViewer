#include "csv_saver.h"
#include <fstream>
#include <iomanip>


CSVSaver::CSVSaver(const std::vector<data_packet_t>& good_packets,
                   const std::vector<bad_packet_t>& bad_packets,
                   const std::vector<bad_packet_ref_t>& refs)
    : m_good_packets(good_packets),
      m_bad_packets(bad_packets),
      m_refs(refs)
{

}

void CSVSaver::stopIfRunning()
{
    m_cancel_requested = true;
    if (m_worker.joinable())
    {
        m_worker.join();
    }

    m_cancel_requested = false;
    m_state = TaskState::Waiting;
}

CSVSaver::~CSVSaver()
{
    stopIfRunning();
}

void CSVSaver::saveToFile(const std::string &filename)
{
    stopIfRunning();

    m_state = TaskState::InProcess;

    m_worker = std::thread(&CSVSaver::thread_func,
                           this,
                           filename,
                           std::cref(m_good_packets),
                           std::cref(m_bad_packets),
                           std::cref(m_refs));
}

void CSVSaver::thread_func(CSVSaver* self,
                           const std::string& filename,
                           const std::vector<data_packet_t>& good_packets,
                           const std::vector<bad_packet_t>& bad_packets,
                           const std::vector<bad_packet_ref_t>& refs
                           )
{
    std::ofstream ofile(filename, std::ios::binary | std::ios::trunc);
    if (!ofile)
    {
        self->m_state = TaskState::Error;
        return;
    }

    bool header_written = false;
    for (const auto& ref: refs)
    {
        if (self->m_cancel_requested)
        {
            self->m_state = TaskState::Waiting;
            return;
        }

        if (!header_written)
        {
            ofile <<
                "Time_sec;Event_Type;Temperature_C;Voltage_V;RPM;CRC_Packet;CRC_Calculated\n";

            ofile << std::fixed;
            header_written = true;
        }

        if (ref.source == PacketSource::GoodPackets)
        {
            const auto& p = good_packets[ref.index];
            ofile << std::setprecision(3)
                  << p.timestamp_ms / 1000.0
                  << ";";

            const char* errs[] = {
                "", "OVERHEAT", "UNDERVOLTAGE", "OVERHEAT+UNDERVOLTAGE"
            };
            ofile << errs[p.status_flags] << ";";

            ofile << std::setprecision(1) << p.temperature << ";";
            ofile << std::setprecision(2) << p.voltage << ";";
            ofile << p.rpm << ";-;-" << "\n";
        }
        else if (ref.source == PacketSource::BadPackets)
        {
            const auto& p = bad_packets[ref.index];
            ofile << std::setprecision(3)
                  << p.timestamp_ms_prev / 1000.0
                  << ";";

            ofile << "CRC_ERROR;-;-;-;";
            ofile << std::hex << std::setfill('0') << std::uppercase
                  << "0x" << std::setw(4) << p.crc_real << ";"
                  << "0x" << std::setw(4) << p.crc_expected << "\n";

            ofile << std::dec << std::setfill(' ') << std::right;
        }
    }

    self->m_state = TaskState::Complete;
}



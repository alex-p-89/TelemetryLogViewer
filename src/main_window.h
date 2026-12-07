#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <string>
#include <vector>
#include <memory>
#include "data_generator.h"
#include "log_parser.h"
#include "plot_channel.h"
#include "csv_saver.h"


class MainWindow
{
public:
    MainWindow();
    void Render();

private:
    void DrawLeftPanel();
    void DrawCursorInfoBar();
    void DrawPlotsArea(float plots_height = 220.f);
    void DrawEventsArea();
    void LoadFile(const std::string& filename);
    void ProcessBadPackets();
    void ExportToCSV(const std::string& filename);

    void DrawPlot(const char* group_name,
                  float plot_h,
                  double& plot_x_min,
                  double& plot_x_max,
                  double full_x_max,
                  double plot_y_min,
                  double plot_y_max,
                  const std::vector<PlotChannel*>& channels);

    TaskState GetGenState() const;
    TaskState GetParseState() const;
    TaskState GetSaveState() const;

    std::string GetFileNameFromPath(const std::string& path);

    template<class... Args>
    void writeText(const char* fmt, Args... args)
    {
        writeTextAligned(fmt, false, false, args...);
    }

    template<class... Args>
    void writeTextCentered(const char* fmt, Args... args)
    {
        writeTextAligned(fmt, true, true, args...);
    }

    template<class... Args>
    void writeTextAligned(const char* fmt,
                          bool x_centered,
                          bool y_centered,
                          Args... args)
    {
        std::string text;
        if constexpr (sizeof...(args) == 0)
        {
            text = fmt;
        }
        else
        {
            int sz = std::snprintf(nullptr, 0, fmt, args...);
            if (sz > 0)
            {
                text.resize(static_cast<size_t>(sz));
                std::snprintf(text.data(), text.size() + 1, fmt, args...);
            }
        }
        writeTextImpl(text, x_centered, y_centered);
    }

    void writeTextImpl(const std::string& text,
                       bool x_centered,
                       bool y_centered);


    std::string m_current_file = "telemetry.bin";

    PlotChannel m_ch_temp;
    PlotChannel m_ch_overheat;
    PlotChannel m_ch_voltage;
    PlotChannel m_ch_undervoltage;
    PlotChannel m_ch_rpm;

    double m_plot_x_min = 0.0;
    double m_plot_x_max = 10.0;
    double m_full_x_max = 10.0;
    bool m_plots_initialized = false;

    int m_gen_count = 1'000'000;
    int m_gen_error_prc = 5;
    bool m_show_temp = true;
    bool m_show_voltage = true;
    bool m_show_rpm = true;
    bool m_show_errors = true;
    int m_events_offset = 0;
    int m_selected_event_row = -1;

    bool m_is_any_plot_hovered = false;
    bool m_was_any_plot_hovered = false;
    double m_hovered_time = 0.0;

    bool m_events_expanded = false;

    std::vector<bad_packet_ref_t> m_bad_packets;
    bool m_bad_packets_ready = false;

    DataGenerator m_gen;
    LogParser m_parser;
    CSVSaver m_saver{m_parser.m_good_packets, m_parser.m_bad_packets, this->m_bad_packets};
};

#endif // MAINWINDOW_H

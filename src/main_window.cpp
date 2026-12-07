#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <cstdio>
#include <algorithm>
#include <fstream>

#include "main_window.h"
#include "imgui.h"
#include "implot.h"
#include "plot_channel.h"
#include "log_parser.h"
#include "file_dialog.h"
#include "common.h"


MainWindow::MainWindow()
{
    m_ch_temp = {
        "T, °C", &m_parser.m_good_packets,
        [](const data_packet_t& p) -> double { return p.temperature; }
    };
    m_ch_overheat = {
        "Перегрев", &m_parser.m_good_packets,
        [](const data_packet_t& p) -> double { return (p.status_flags & (1 << 0)) ? 85.0 : 0.0; }
    };
    m_ch_voltage = {
        "Напряжение, V", &m_parser.m_good_packets,
        [](const data_packet_t& p) -> double { return p.voltage; }
    };
    m_ch_undervoltage = {
        "Низкое напряжение", &m_parser.m_good_packets,
        [](const data_packet_t& p) -> double { return (p.status_flags & (1 << 1)) ? 3.7 : 0.0; }
    };
    m_ch_rpm = {
        "об/мин", &m_parser.m_good_packets,
        [](const data_packet_t& p) -> double { return p.rpm; }
    };

    // Если файла при старте нет — генерируем базовый
    if (!std::ifstream(m_current_file).good())
    {
        m_gen.generateRandomData(m_gen_count,
                                 m_gen_error_prc,
                                 m_current_file.c_str());
    }
    else
    {
        LoadFile(m_current_file);
    }
}

void MainWindow::Render()
{   
    if (GetGenState() == TaskState::Complete)
    {
        m_gen.stopIfRunning();
        LoadFile(m_current_file);
    }

    if (ImGui::BeginTable("MainLayout", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable))
    {
        ImGui::TableSetupColumn("LeftCol", ImGuiTableColumnFlags_WidthFixed, 290.0f);
        ImGui::TableSetupColumn("RightCol", ImGuiTableColumnFlags_WidthStretch);

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        DrawLeftPanel();

        ImGui::TableSetColumnIndex(1);

        float start_y      = ImGui::GetCursorPosY();
        float total_height = ImGui::GetContentRegionAvail().y;
        float events_height = m_events_expanded ?
                    220.0f
                  : (ImGui::GetFrameHeightWithSpacing() + 6.0f);
        float plots_height  = std::max(120.0f, total_height - events_height);
        DrawPlotsArea(plots_height);

        ImGui::SetCursorPosY(start_y + plots_height);
        DrawEventsArea();
        ImGui::EndTable();
    }
}

void MainWindow::DrawLeftPanel()
{
    bool is_busy = (GetGenState() == TaskState::InProcess)
                || (GetParseState() == TaskState::InProcess)
                || (GetSaveState() == TaskState::InProcess);

    // --- 1. Файл ---
    ImGui::SeparatorText("Файл телеметрии");
    std::string short_name = GetFileNameFromPath(m_current_file);
    ImGui::TextWrapped("Файл: %s", short_name.c_str());

    ImGui::BeginDisabled(is_busy);
    if (ImGui::Button("Открыть файл...", ImVec2(-1, 30)))
    {
        std::string selected = FileDialog::OpenTelemetryFile();
        if (!selected.empty())
        {
            LoadFile(selected);
        }
    }
    ImGui::EndDisabled();

    ImGui::Spacing();

    // --- 2. Генератор ---
    if (ImGui::CollapsingHeader("Генератор тестового лога", 0))
    {
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderInt("##gen_cnt", &m_gen_count, 100'000, 5'000'000, "Пакетов: %d");
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderInt("##gen_err", &m_gen_error_prc, 0, 20, "Битых пакетов: %d%%");

        ImGui::BeginDisabled(is_busy);
        if (ImGui::Button("Сгенерировать лог", ImVec2(-1, 30)))
        {
            const std::string filename = "telemetry.bin";
            m_gen.generateRandomData(m_gen_count, m_gen_error_prc, filename);
        }
        ImGui::EndDisabled();
    }

    // --- 3. Статистика ---
    if (ImGui::CollapsingHeader("Статистика", ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (GetParseState() == TaskState::Complete)
        {
            const auto& st = m_parser.m_stats;
            ImGui::Text("Размер: %.2f МБ", st.total_bytes / (1024.0 * 1024.0));
            ImGui::SameLine();
            ImGui::Text("Длительность: %.1f с", st.time_interval / 1000.0);
            ImGui::TextColored(ImVec4(0.2f, 0.9f, 0.2f, 1.0f), "Валидных: %u", st.valid_packets);
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "Битых: %u", st.corrupted_packets);
            ImGui::Text("Мусорных байт: %u", st.garbage_bytes);

            ImGui::Spacing();
            if (ImGui::BeginTable("StatsTbl", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
            {
                ImGui::TableSetupColumn("Датчик");
                ImGui::TableSetupColumn("Мин");
                ImGui::TableSetupColumn("Макс");
                ImGui::TableSetupColumn("Средн");
                ImGui::TableHeadersRow();

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("T, °C");
                ImGui::TableSetColumnIndex(1); ImGui::Text("%.1f", st.temperature.min);
                ImGui::TableSetColumnIndex(2); ImGui::Text("%.1f", st.temperature.max);
                ImGui::TableSetColumnIndex(3); ImGui::Text("%.1f", st.temperature.avg);

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("U, В");
                ImGui::TableSetColumnIndex(1); ImGui::Text("%.2f", st.voltage.min);
                ImGui::TableSetColumnIndex(2); ImGui::Text("%.2f", st.voltage.max);
                ImGui::TableSetColumnIndex(3); ImGui::Text("%.2f", st.voltage.avg);

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("RPM");
                ImGui::TableSetColumnIndex(1); ImGui::Text("%d", st.rpm.min);
                ImGui::TableSetColumnIndex(2); ImGui::Text("%d", st.rpm.max);
                ImGui::TableSetColumnIndex(3); ImGui::Text("%d", st.rpm.avg);

                ImGui::EndTable();
            }
        }
        else
        {
            ImGui::TextDisabled("Ожидание данных...");
        }
    }

    // --- 4. Управление графиками и фильтрами ---
    if (ImGui::CollapsingHeader("Графики и фильтры", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::SeparatorText("Графики и фильтры");
        ImGui::Checkbox("Температура", &m_show_temp);
        ImGui::Checkbox("Напряжение", &m_show_voltage);
        ImGui::Checkbox("Обороты (RPM)", &m_show_rpm);
        ImGui::Checkbox("Показывать маркеры ошибок", &m_show_errors);
    }
}

void MainWindow::DrawCursorInfoBar()
{
    TaskState parse_state = GetParseState();
    if (m_was_any_plot_hovered && (parse_state == TaskState::Complete))
    {
        if (m_parser.m_good_packets.empty())
        {
            ImGui::TextDisabled("Нет данных для отображения");
            ImGui::TextDisabled("Статус: —");
        }
        else
        {
            const auto& packets = m_parser.m_good_packets;
            uint32_t target_ms = m_hovered_time <= 0.0 ? 0 : static_cast<uint32_t>(m_hovered_time * 1000.0);

            auto it = std::lower_bound(packets.begin(), packets.end(), target_ms,
                [](const data_packet_t& p, uint32_t val) { return p.timestamp_ms < val; });
            if (it == packets.end()) it = std::prev(packets.end());

            ImGui::Text("Курсор [%.3f с]:  T = %.1f °C  |  U = %.2f В  |  RPM = %d",
                        it->timestamp_ms / 1000.0, it->temperature, it->voltage, it->rpm);

            if (it->status_flags == 0)
            {
                ImGui::TextColored(ImVec4(0.15f, 0.55f, 0.15f, 1.0f), "Статус: НОРМА");
            }
            else
            {
                bool overheat = (it->status_flags & (1 << 0)) != 0;
                bool low_volt = (it->status_flags & (1 << 1)) != 0;

                std::string err_text = "ОШИБКА: ";
                if (overheat && low_volt)
                    err_text += "ПЕРЕГРЕВ + НИЗКОЕ НАПРЯЖЕНИЕ";
                else if (overheat)
                    err_text += "ПЕРЕГРЕВ";
                else if (low_volt)
                    err_text += "НИЗКОЕ НАПРЯЖЕНИЕ";

                ImGui::TextColored(ImVec4(0.85f, 0.1f, 0.1f, 1.0f), "%s", err_text.c_str());
            }
        }
    }
    else
    {
        ImGui::TextDisabled("Наведите мышь на график для просмотра значений...");
        ImGui::TextDisabled("Статус: —");
    }
}

void MainWindow::DrawPlotsArea(float plots_height)
{
    if (GetGenState() == TaskState::InProcess)
    {
        writeTextAligned("%s", true, false, "Генерация тестового лога...");
        return;
    }

    TaskState parse_state = GetParseState();
    switch (parse_state)
    {
        case TaskState::InProcess:
        {
            float prc = m_parser.m_parse_progress;
            writeTextAligned("Разбор файла телеметрии... (%.1f%%)", true, false, prc * 100.0f);
            ImGui::ProgressBar(prc, ImVec2(-1.0f, 32.0f));
            break;
        }
        case TaskState::Error:
        {
             writeTextAligned("%s", true, false, "Ошибка разбора файла");
             break;
        }
        case TaskState::Waiting:
        {
            ImGui::TextDisabled("Выберите .bin файл или сгенерируйте тестовый лог в панели слева");
            return;
        }
        case TaskState::Complete:
        {
            m_was_any_plot_hovered = m_is_any_plot_hovered;
            m_is_any_plot_hovered = false;

            if (!m_plots_initialized)
            {
                m_full_x_max = m_parser.m_good_packets.empty() ?
                            10.0
                          : m_parser.m_good_packets.back().timestamp_ms / 1000.0;
                m_plot_x_min = 0.0;
                m_plot_x_max = m_full_x_max;
                m_plots_initialized = true;
            }

            int active_plots = (m_show_temp ? 1 : 0) + (m_show_voltage ? 1 : 0) + (m_show_rpm ? 1 : 0);
            if (active_plots == 0)
            {
                ImGui::TextDisabled("Выберите хотя бы один график на панели слева");
            }
            else
            {
                DrawCursorInfoBar();

                float plot_h = std::max(60.0f, (plots_height - 64.0f) / active_plots);

                if (m_show_temp)
                {
                    std::vector<PlotChannel*> g1 = { &m_ch_temp };
                    if (m_show_errors) g1.push_back(&m_ch_overheat);
                    DrawPlot("Температура и перегрев", plot_h, m_plot_x_min, m_plot_x_max, m_full_x_max, 0.0, 100.0, g1);
                }

                if (m_show_voltage)
                {
                    std::vector<PlotChannel*> g2 = { &m_ch_voltage };
                    if (m_show_errors) g2.push_back(&m_ch_undervoltage);
                    DrawPlot("Напряжение и просадки", plot_h, m_plot_x_min, m_plot_x_max, m_full_x_max, 0.0, 4.2, g2);
                }

                if (m_show_rpm)
                {
                    std::vector<PlotChannel*> g3 = { &m_ch_rpm };
                    DrawPlot("Обороты двигателя", plot_h, m_plot_x_min, m_plot_x_max, m_full_x_max, 0.0, 11000.0, g3);
                }
            }
            break;
        }
    }
}


void MainWindow::DrawEventsArea()
{
    ProcessBadPackets();

    m_events_expanded = ImGui::CollapsingHeader("События", 0);
    if (m_events_expanded)
    {
        ImGui::BeginDisabled(!m_bad_packets_ready);

        const int visible_rows = 5;
        int total_events = static_cast<int>(m_bad_packets.size());
        int max_offset = std::max(0, total_events - visible_rows);
        m_events_offset = std::clamp(m_events_offset, 0, max_offset);

        ImGui::SetNextItemWidth(220.0f);
        ImGui::SliderInt("##EventsScroll", &m_events_offset, 0, max_offset, "Позиция: %d");
        ImGui::SameLine();
        ImGui::Text("Всего событий: %d", total_events);
        // --- csv
        ImGui::SameLine();
        TaskState save_state = GetSaveState();
        ImGui::BeginDisabled(save_state == TaskState::InProcess);
        if (ImGui::Button("Экспорт в CSV", ImVec2(-1, 0)))
        {
            std::string filename = FileDialog::SaveCsvFile();
            if (!filename.empty())
            {
                ExportToCSV(filename);
            }
        }
        ImGui::EndDisabled();
        //--------

        if (ImGui::BeginTable("Events", 4,
                              ImGuiTableFlags_Borders
                              | ImGuiTableFlags_RowBg
                              | ImGuiTableFlags_Resizable,
                              ImVec2(-1.0f, 130.0f)))
        {
            ImGui::TableSetupColumn("Время, с", ImGuiTableColumnFlags_WidthFixed, 80.0f);
            ImGui::TableSetupColumn("Ошибка", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("CRC ожид.", ImGuiTableColumnFlags_WidthFixed, 90.0f);
            ImGui::TableSetupColumn("CRC реальн.", ImGuiTableColumnFlags_WidthFixed, 95.0f);
            ImGui::TableHeadersRow();

            int end_row = std::min(total_events, m_events_offset + visible_rows);

            for (int row = m_events_offset; row < end_row; ++row)
            {
                ImGui::TableNextRow();

                const auto& ref = m_bad_packets[row];

                double event_time = 0.0;
                char time_label[32];

                if (ref.source == PacketSource::GoodPackets)
                {
                    event_time = m_parser.m_good_packets[ref.index].timestamp_ms / 1000.0;
                    std::snprintf(time_label, sizeof(time_label), "%.3f##row%d", event_time, row);
                }
                else
                {
                    event_time = m_parser.m_bad_packets[ref.index].timestamp_ms_prev / 1000.0;
                    std::snprintf(time_label, sizeof(time_label), "~%.3f##row%d", event_time, row);
                }

                ImGui::TableSetColumnIndex(0);
                if (ImGui::Selectable(time_label,
                                      row == m_selected_event_row,
                                      ImGuiSelectableFlags_SpanAllColumns))
                {
                    m_selected_event_row = row;
                    const double half_window = 2.5;
                    m_plot_x_min = std::max(0.0, event_time - half_window);
                    m_plot_x_max = std::min(m_full_x_max, event_time + half_window);
                }

                if (ref.source == PacketSource::GoodPackets)
                {
                    const auto& g_ref = m_parser.m_good_packets[ref.index];
                    ImGui::TableSetColumnIndex(1);
                    if (g_ref.status_flags == (1 << 0))
                    {
                        ImGui::TextUnformatted("ПЕРЕГРЕВ");
                    }
                    else if (g_ref.status_flags == (1 << 1))
                    {
                        ImGui::TextUnformatted("НИЗК. НАПР.");
                    }
                    else
                    {
                        ImGui::TextUnformatted("ПЕРЕГРЕВ + НИЗК. НАПР.");
                    }
                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextDisabled("-");
                    ImGui::TableSetColumnIndex(3);
                    ImGui::TextDisabled("-");
                }
                else
                {
                    const auto& b_ref = m_parser.m_bad_packets[ref.index];
                    ImGui::TableSetColumnIndex(1);
                    ImGui::TextUnformatted("CRC");
                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("0x%04X", b_ref.crc_expected);
                    ImGui::TableSetColumnIndex(3);
                    ImGui::Text("0x%04X", b_ref.crc_real);
                }
            }

            ImGui::EndTable();

            if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0.0f)
            {
                int step = (ImGui::GetIO().MouseWheel > 0.0f) ? -3 : +3;
                m_events_offset = std::clamp(m_events_offset + step, 0, max_offset);
            }
        }
        ImGui::EndDisabled();
    }
}

void MainWindow::LoadFile(const std::string &filename)
{
    m_saver.stopIfRunning();
    m_parser.stopIfRunning();

    m_current_file = filename;
    m_plots_initialized = false;
    m_bad_packets_ready = false;
    m_events_offset = 0;
    m_selected_event_row = -1;
    m_bad_packets.clear();

    for (auto* ch : { &m_ch_temp, &m_ch_overheat, &m_ch_voltage, &m_ch_undervoltage, &m_ch_rpm })
    {
        ch->resetCache();
    }

    m_parser.parseFile(filename);
}

void MainWindow::ProcessBadPackets()
{
    TaskState parse_state = GetParseState();
    if (parse_state == TaskState::Complete && !m_bad_packets_ready)
    {
        const auto& good_packets_ref = m_parser.m_good_packets;
        const auto& bad_packets_ref = m_parser.m_bad_packets;

        m_bad_packets.clear();
        m_bad_packets.reserve(good_packets_ref.size() / 10
                              + bad_packets_ref.size());

        for (size_t g = 0, b = 0; g < m_parser.m_good_packets.size(); ++g)
        {
            const auto& g_ref = good_packets_ref[g];
            if (g_ref.status_flags != 0)
                m_bad_packets.push_back({PacketSource::GoodPackets, g});

            while (b < bad_packets_ref.size()
                   && bad_packets_ref[b].timestamp_ms_prev <= g_ref.timestamp_ms)
            {
                m_bad_packets.push_back({PacketSource::BadPackets, b});
                ++b;
            }
        }

        size_t b = 0;
        while (b < bad_packets_ref.size())
        {
            m_bad_packets.push_back({PacketSource::BadPackets, b});
            ++b;
        }

        m_bad_packets_ready = true;
    }
}

void MainWindow::ExportToCSV(const std::string &filename)
{
    m_saver.saveToFile(filename);
}

void MainWindow::DrawPlot(const char *group_name,
                          float plot_h,
                          double &plot_x_min,
                          double &plot_x_max,
                          double full_x_max,
                          double plot_y_min,
                          double plot_y_max,
                          const std::vector<PlotChannel*>& channels)
{
    if (channels.empty()) return;

    if (ImPlot::BeginPlot(group_name, ImVec2(-1, plot_h)))
    {
        ImPlot::SetupAxisLinks(ImAxis_X1, &plot_x_min, &plot_x_max);
        ImPlot::SetupAxisLimits(ImAxis_Y1, plot_y_min, plot_y_max, ImPlotCond_Once);

        if (ImPlot::IsPlotHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
           plot_x_min = 0.0;
           plot_x_max = full_x_max;
        }

        int new_x_pixels = static_cast<int>(ImPlot::GetPlotSize().x);
        bool size_changed = std::abs(new_x_pixels - channels[0]->x_pixels) > 10;
        bool zoom_changed =
            std::abs(plot_x_min - channels[0]->last_x_min) > 1e-6
            || std::abs(plot_x_max - channels[0]->last_x_max) > 1e-6;

        if (size_changed || zoom_changed)
        {
            for (auto* pplot : channels)
            {
                pplot->x_pixels = new_x_pixels;
                pplot->last_x_min = plot_x_min;
                pplot->last_x_max = plot_x_max;
                pplot->rebuild(plot_x_min, plot_x_max);
            }
        }

        for (auto* pplot: channels)
        {
            ImPlot::PlotLineG(
                pplot->name.c_str(),
                &PlotChannel::DataGetter,
                pplot,
                static_cast<int>(pplot->cached_points.size())
            );
        }


        if (ImPlot::IsPlotHovered())
        {
            m_is_any_plot_hovered = true;
            m_hovered_time = ImPlot::GetPlotMousePos().x;
        }

        if (m_was_any_plot_hovered && m_hovered_time >= 0.0 && m_hovered_time <= full_x_max)
        {
            ImPlot::PlotInfLines("##Crosshair", &m_hovered_time, 1);
        }

        ImPlot::EndPlot();
    }
}

TaskState MainWindow::GetGenState() const
{
    return m_gen.m_state.load();
}

TaskState MainWindow::GetParseState() const
{
    return m_parser.m_state.load();
}

TaskState MainWindow::GetSaveState() const
{
    return m_saver.m_state.load();
}

std::string MainWindow::GetFileNameFromPath(const std::string& path)
{
    size_t pos = path.find_last_of("\\/");
    return (pos == std::string::npos) ? path : path.substr(pos + 1);
}

void MainWindow::writeTextImpl(const std::string &text, bool x_centered, bool y_centered)
{
    float x_offset = 0.0f;
    float y_offset = 0.0f;
    if (x_centered || y_centered)
    {
        ImVec2 avail_space = ImGui::GetContentRegionAvail();
        ImVec2 text_size  = ImGui::CalcTextSize(text.c_str());

        if (x_centered) x_offset = (avail_space.x - text_size.x) * 0.5f;
        if (y_centered) y_offset = (avail_space.y - text_size.y) * 0.5f;
    }

    ImGui::SetCursorPos(ImVec2(
        ImGui::GetCursorPosX() + x_offset,
        ImGui::GetCursorPosY() + y_offset
    ));

    ImGui::Text("%s", text.c_str());
}




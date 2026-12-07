#include "plot_channel.h"
#include <algorithm>

void PlotChannel::rebuild(double view_min, double view_max)
{
    if (!pdata || pdata->empty() || !extractor) return;

    const auto& data = *pdata;

    uint32_t min_ms = view_min <= 0.0 ? 0 : static_cast<uint32_t>(view_min * 1000.0);
    uint32_t max_ms = view_max <= 0.0 ? 0 : static_cast<uint32_t>(view_max * 1000.0);

    // Находим итераторы начала и конца видимого отрезка
    // (с запасом 1 пакет по краям, чтобы линия не обрывалась у рамки)
    auto it_start = std::lower_bound(data.begin(), data.end(), min_ms,
       [](const data_packet_t& p, uint32_t val) { return p.timestamp_ms < val; });
    auto it_end = std::lower_bound(data.begin(), data.end(), max_ms,
       [](const data_packet_t& p, uint32_t val) { return p.timestamp_ms < val; });

    size_t start_idx = (it_start == data.begin()) ? 0 : std::distance(data.begin(), it_start) - 1;
    size_t end_idx = (it_end == data.end()) ?
        data.size() : static_cast<size_t>(std::distance(data.begin(), it_end)) + 1;

    if (end_idx <= start_idx) return;

    size_t visible_points_count = end_idx - start_idx;
    int safe_pixels = std::max(1, x_pixels);
    size_t x_step = std::max<size_t>(1, visible_points_count / safe_pixels);

    cached_points.clear();
    cached_points.reserve(2 * (visible_points_count / x_step + 1));

    for (size_t i = start_idx; i < end_idx; i += x_step)
    {
        size_t block_end = std::min(i + x_step, end_idx);
        size_t ind_min = i;
        size_t ind_max = i;
        double val_min = extractor(data[i]);
        double val_max = val_min;

        for (size_t j = i; j < block_end; ++j)
        {
            double v = extractor(data[j]);
            if (v < val_min) { val_min = v; ind_min = j; }
            if (v > val_max) { val_max = v; ind_max = j; }
        }

        size_t first  = std::min(ind_min, ind_max);
        size_t second = std::max(ind_min, ind_max);
        cached_points.emplace_back(data[first].timestamp_ms / 1000.0, extractor(data[first]));
        if (second != first) {
            cached_points.emplace_back(data[second].timestamp_ms / 1000.0, extractor(data[second]));
        }
    }
}

void PlotChannel::resetCache()
{
    x_pixels = -1; last_x_min = -1.0; last_x_max = -1.0;
}


ImPlotPoint PlotChannel::DataGetter(int idx, void* pdata)
{
    const auto* pch = static_cast<const PlotChannel*>(pdata);
    return pch->cached_points[idx];
}



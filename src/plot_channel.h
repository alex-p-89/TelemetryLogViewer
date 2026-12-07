#ifndef PLOTCHANNEL_H
#define PLOTCHANNEL_H
#include <string>
#include <vector>

#include "implot.h"
#include "common.h"

class PlotChannel
{
public:
    std::string name = "";
    const std::vector<data_packet_t>* pdata = nullptr;
    using ValueExtractor = double (*)(const data_packet_t&);
    ValueExtractor extractor = nullptr;

    int x_pixels = -1;
    double last_x_min = -1.0;
    double last_x_max = -1.0;

    std::vector<ImPlotPoint> cached_points = std::vector<ImPlotPoint>{};

    void rebuild(double view_min, double view_max);
    void resetCache();

    static ImPlotPoint DataGetter(int idx, void* pdata);
};

#endif // PLOTCHANNEL_H

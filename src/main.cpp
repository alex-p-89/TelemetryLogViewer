#include "common.h"
#include "plot_channel.h"
#include "data_generator.h"
#include "log_parser.h"
#include "gui_engine.h"
#include "main_window.h"

int main() {
    if (!GuiEngine::Init(L"Telemetry Log Viewer", 1000, 650))
        return 1;

    MainWindow mw;

    GuiEngine::Run([&]() {
        mw.Render();
    });

    GuiEngine::Shutdown();
    return 0;
}

#include "circle_fitter.hpp"
#include "grid_window.hpp"

#include <iomanip>
#include <sstream>

namespace {

using namespace articulus;
using namespace articulus::ui;

class Problem2Handler : public SelectableGridHandler {
public:
    std::wstring windowTitle() const override {
        return L"Articulus Assignment - Problem 2: Best-Fit Circle";
    }

    std::wstring headerTitle() const override {
        return L"Problem 2 \u2013 Best-Fit Circle (Least Squares)";
    }

    std::wstring headerSubtitle() const override {
        return L"Click grid points to select/deselect  |  Press [G] to fit circle  |  Press [C] to reset grid";
    }

    std::wstring statusText() const override {
        if (statusIsError()) {
            return errorMessage();
        }
        if (fitResult_.valid) {
            std::wostringstream ss;
            ss << std::fixed << std::setprecision(2)
               << L"Selected: " << selectedPoints().size() << L" pts"
               << L"  |  Best-Fit Center: (" << fitResult_.circle.center.x << L", " << fitResult_.circle.center.y << L")"
               << L"  |  Radius: " << fitResult_.circle.radius
               << L"  |  RMS Error: " << std::setprecision(4) << fitResult_.rmsError;
            return ss.str();
        }
        std::wostringstream ss;
        ss << L"Selected points: " << selectedPoints().size()
           << L"  |  Select at least 3 points and press G to calculate best-fit circle.";
        return ss.str();
    }

    std::vector<LegendItem> legendItems() const override {
        return {
            {Gdiplus::Color(37, 99, 235), L"Selected Points", false, true},
            {Gdiplus::Color(22, 163, 74), L"Best-Fit Circle", false, false}
        };
    }

protected:
    bool fitSelection(const std::vector<Point2D>& points, std::string& errorOut) override {
        fitResult_ = fitBestCircle(points);
        if (!fitResult_.valid) {
            errorOut = fitResult_.errorMessage;
            return false;
        }
        return true;
    }

    void clearFitResult() override {
        fitResult_ = FitCircleResult{};
    }

    void drawFitResult(Gdiplus::Graphics& g, const GridLayout& layout) override {
        if (fitResult_.valid) {
            drawCircleStroke(g, layout, fitResult_.circle,
                             Gdiplus::Color(22, 163, 74), 2.5f, false);
            drawCrosshair(g, layout, fitResult_.circle.center,
                          Gdiplus::Color(22, 163, 74), 7.0f);
        }
    }

private:
    FitCircleResult fitResult_{};
};

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    Problem2Handler handler;
    return articulus::ui::runGridApp(hInstance, nCmdShow, handler);
}

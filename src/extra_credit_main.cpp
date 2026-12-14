#include "ellipse_fitter.hpp"
#include "grid_window.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>

namespace {

using namespace articulus;
using namespace articulus::ui;

constexpr double kPi = 3.14159265358979323846;

void drawEllipseOverlay(Gdiplus::Graphics& g,
                        const GridLayout& layout,
                        const articulus::Ellipse& e,
                        const Gdiplus::Color& color) {
    if (!e.valid || e.semiMajor <= 0.0 || e.semiMinor <= 0.0) {
        return;
    }

    Point2D sc = layout.gridToScreen(e.center);
    float rx = static_cast<float>(e.semiMajor * layout.spacing);
    float ry = static_cast<float>(e.semiMinor * layout.spacing);
    float angleDeg = static_cast<float>(e.angleRad * 180.0 / kPi);

    Gdiplus::GraphicsState saved = g.Save();
    g.TranslateTransform(static_cast<float>(sc.x), static_cast<float>(sc.y));
    g.RotateTransform(angleDeg);

    // Subtle major/minor axis guides
    Gdiplus::Pen axisPen(Gdiplus::Color(140, color.GetR(), color.GetG(), color.GetB()), 1.2f);
    axisPen.SetDashStyle(Gdiplus::DashStyleDot);
    g.DrawLine(&axisPen, -rx, 0.0f, rx, 0.0f);
    g.DrawLine(&axisPen, 0.0f, -ry, 0.0f, ry);

    // Ellipse boundary
    Gdiplus::Pen ellipsePen(color, 2.5f);
    g.DrawEllipse(&ellipsePen, -rx, -ry, 2.0f * rx, 2.0f * ry);

    g.Restore(saved);
    drawCrosshair(g, layout, e.center, color, 7.0f);
}

class ExtraCreditHandler : public SelectableGridHandler {
public:
    std::wstring windowTitle() const override {
        return L"Articulus Assignment - Extra Credit: Best-Fit Ellipse";
    }

    std::wstring headerTitle() const override {
        return L"Extra Credit \u2013 Best-Fit Ellipse (Direct Least Squares)";
    }

    std::wstring headerSubtitle() const override {
        return L"Click grid points to select/deselect  |  Press [G] to fit ellipse  |  Press [C] to reset grid";
    }

    std::wstring statusText() const override {
        if (statusIsError()) {
            return errorMessage();
        }
        if (fitResult_.valid) {
            double deg = fitResult_.ellipse.angleRad * 180.0 / kPi;
            std::wostringstream ss;
            ss << std::fixed << std::setprecision(2)
               << L"Selected: " << selectedPoints().size() << L" pts"
               << L"  |  Center: (" << fitResult_.ellipse.center.x << L", " << fitResult_.ellipse.center.y << L")"
               << L"  |  Axes (a, b): (" << fitResult_.ellipse.semiMajor << L", " << fitResult_.ellipse.semiMinor << L")"
               << L"  |  Angle: " << std::setprecision(1) << deg << L"\u00B0"
               << L"  |  RMS Err: " << std::setprecision(4) << fitResult_.rmsError;
            return ss.str();
        }
        std::wostringstream ss;
        ss << L"Selected points: " << selectedPoints().size()
           << L"  |  Select at least 5 points and press G to calculate best-fit ellipse.";
        return ss.str();
    }

    std::vector<LegendItem> legendItems() const override {
        return {
            {Gdiplus::Color(37, 99, 235), L"Selected Points", false, true},
            {Gdiplus::Color(147, 51, 234), L"Best-Fit Ellipse", false, false}
        };
    }

protected:
    bool fitSelection(const std::vector<Point2D>& points, std::string& errorOut) override {
        fitResult_ = fitBestEllipse(points);
        if (!fitResult_.valid) {
            errorOut = fitResult_.errorMessage;
            return false;
        }
        return true;
    }

    void clearFitResult() override {
        fitResult_ = FitEllipseResult{};
    }

    void drawFitResult(Gdiplus::Graphics& g, const GridLayout& layout) override {
        if (fitResult_.valid) {
            drawEllipseOverlay(g, layout, fitResult_.ellipse,
                               Gdiplus::Color(147, 51, 234));
        }
    }

private:
    FitEllipseResult fitResult_{};
};

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    ExtraCreditHandler handler;
    return articulus::ui::runGridApp(hInstance, nCmdShow, handler);
}

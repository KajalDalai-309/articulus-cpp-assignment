#include "circle_rasterizer.hpp"
#include "grid_window.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>

namespace {

using namespace articulus;
using namespace articulus::ui;

class Problem1Handler : public IGridAppHandler {
public:
    std::wstring windowTitle() const override {
        return L"Articulus Assignment - Problem 1: Circle Rasterization";
    }

    std::wstring headerTitle() const override {
        return L"Problem 1 \u2013 Circle Rasterization";
    }

    std::wstring headerSubtitle() const override {
        return L"Click and drag on the 20\u00D720 grid to draw a circle. Drawing a new circle resets the previous result.";
    }

    std::wstring statusText() const override {
        if (!hasResult_ || !result_.original.valid) {
            return L"Ready: Press and drag left mouse button from circle center to desired radius.";
        }
        std::wostringstream ss;
        ss << std::fixed << std::setprecision(2)
           << L"Center: (" << result_.original.center.x << L", " << result_.original.center.y << L")"
           << L"  |  R: " << result_.original.radius
           << L"  |  Inner R: " << result_.inner.radius
           << L"  |  Outer R: " << result_.outer.radius
           << L"  |  Highlighted: " << result_.highlightedPoints.size() << L" pts";
        return ss.str();
    }

    std::vector<LegendItem> legendItems() const override {
        return {
            {Gdiplus::Color(37, 99, 235), L"Highlighted Grid Points", false, true},
            {Gdiplus::Color(2, 132, 199), L"Original Circle", false, false},
            {Gdiplus::Color(22, 163, 74), L"Inner Circle (Lower Bound)", true, false},
            {Gdiplus::Color(220, 38, 38), L"Outer Circle (Upper Bound)", true, false}
        };
    }

    void onMouseDown(int sx, int sy, const GridLayout& layout) override {
        // Reset previous result immediately when a new circle starts.
        result_ = RasterizedCircleResult{};
        hasResult_ = false;
        drawing_ = true;
        centerGrid_ = layout.screenToGrid(sx, sy);
    }

    void onMouseMove(int sx, int sy, bool leftDown, const GridLayout& layout) override {
        if (!drawing_ || !leftDown) {
            return;
        }
        updateCircle(sx, sy, layout);
    }

    void onMouseUp(int sx, int sy, const GridLayout& layout) override {
        if (!drawing_) {
            return;
        }
        updateCircle(sx, sy, layout);
        drawing_ = false;
    }

    void onRightClick(int, int, const GridLayout&) override {
        clear();
    }

    void onKeyDown(WPARAM vk, const GridLayout&) override {
        if (vk == 'C' || vk == VK_ESCAPE) {
            clear();
        }
    }

    void drawOverlay(Gdiplus::Graphics& g, const GridLayout& layout) override {
        if (!hasResult_ || !result_.original.valid) {
            if (drawing_) {
                drawCrosshair(g, layout, centerGrid_, Gdiplus::Color(2, 132, 199), 6.0f);
            }
            return;
        }

        drawHighlightedPoints(g, layout, result_.highlightedPoints,
                              Gdiplus::Color(37, 99, 235),
                              Gdiplus::Color(30, 64, 175));

        drawCircleStroke(g, layout, result_.inner, Gdiplus::Color(22, 163, 74), 2.0f, true);
        drawCircleStroke(g, layout, result_.outer, Gdiplus::Color(220, 38, 38), 2.0f, true);
        drawCircleStroke(g, layout, result_.original, Gdiplus::Color(2, 132, 199), 2.4f, false);

        drawCrosshair(g, layout, result_.original.center, Gdiplus::Color(2, 132, 199), 6.0f);
    }

private:
    void updateCircle(int sx, int sy, const GridLayout& layout) {
        Point2D edgeGrid = layout.screenToGrid(sx, sy);
        double radiusGrid = std::hypot(edgeGrid.x - centerGrid_.x,
                                       edgeGrid.y - centerGrid_.y);
        double dotRadiusGrid = layout.dotRadiusPx / layout.spacing;
        result_ = rasterizeCircle(centerGrid_, radiusGrid, dotRadiusGrid, GRID_SIZE);
        hasResult_ = result_.original.valid;
    }

    void clear() {
        drawing_ = false;
        hasResult_ = false;
        result_ = RasterizedCircleResult{};
    }

    bool drawing_ = false;
    bool hasResult_ = false;
    Point2D centerGrid_{};
    RasterizedCircleResult result_{};
};

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    Problem1Handler handler;
    return articulus::ui::runGridApp(hInstance, nCmdShow, handler);
}

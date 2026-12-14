#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <gdiplus.h>

#include "types.hpp"
#include <set>
#include <string>
#include <vector>

namespace articulus {
namespace ui {

struct GridLayout {
    int width = 0;
    int height = 0;
    double originX = 0.0;
    double originY = 0.0;
    double spacing = 24.0;
    double dotRadiusPx = 5.0;

    Point2D gridToScreen(Point2D g) const {
        return Point2D{originX + g.x * spacing, originY + g.y * spacing};
    }

    Point2D screenToGrid(int sx, int sy) const {
        return Point2D{
            (static_cast<double>(sx) - originX) / spacing,
            (static_cast<double>(sy) - originY) / spacing
        };
    }

    bool nearestGridPoint(int sx, int sy, GridPoint& out, double maxDistGrid = 0.45) const {
        Point2D g = screenToGrid(sx, sy);
        int col = static_cast<int>(std::lround(g.x));
        int row = static_cast<int>(std::lround(g.y));
        if (col < 0 || col >= GRID_SIZE || row < 0 || row >= GRID_SIZE) {
            return false;
        }
        double d = std::hypot(g.x - static_cast<double>(col),
                              g.y - static_cast<double>(row));
        if (d <= maxDistGrid) {
            out = GridPoint{col, row};
            return true;
        }
        return false;
    }
};

struct LegendItem {
    Gdiplus::Color color;
    std::wstring label;
    bool dashed = false;
    bool isDot = false;
};

class IGridAppHandler {
public:
    virtual ~IGridAppHandler() = default;

    virtual std::wstring windowTitle() const = 0;
    virtual std::wstring headerTitle() const = 0;
    virtual std::wstring headerSubtitle() const = 0;
    virtual std::wstring statusText() const = 0;
    virtual bool statusIsError() const { return false; }
    virtual std::vector<LegendItem> legendItems() const = 0;
    virtual bool showActionButtons() const { return false; }

    virtual void onMouseDown(int sx, int sy, const GridLayout& layout) = 0;
    virtual void onMouseMove(int sx, int sy, bool leftDown, const GridLayout& layout) = 0;
    virtual void onMouseUp(int sx, int sy, const GridLayout& layout) = 0;
    virtual void onRightClick(int /*sx*/, int /*sy*/, const GridLayout& /*layout*/) {}
    virtual void onKeyDown(WPARAM vk, const GridLayout& layout) = 0;

    virtual void drawOverlay(Gdiplus::Graphics& g, const GridLayout& layout) = 0;
};

/**
 * Runs the Win32 + GDI+ application message loop for a given grid handler.
 */
int runGridApp(HINSTANCE hInstance, int nCmdShow, IGridAppHandler& handler);

/**
 * Helper drawing utilities for GDI+ overlays.
 */
void drawCircleStroke(Gdiplus::Graphics& g,
                      const GridLayout& layout,
                      const Circle& c,
                      const Gdiplus::Color& color,
                      float widthPx,
                      bool dashed);

void drawCrosshair(Gdiplus::Graphics& g,
                   const GridLayout& layout,
                   Point2D centerGrid,
                   const Gdiplus::Color& color,
                   float sizePx = 6.0f);

void drawHighlightedPoints(Gdiplus::Graphics& g,
                           const GridLayout& layout,
                           const std::vector<GridPoint>& pts,
                           const Gdiplus::Color& fillColor,
                           const Gdiplus::Color& borderColor);

std::wstring utf8ToWide(const std::string& s);

/**
 * Shared interactive handler for Problem 2 and Extra Credit:
 * manages 20x20 point selection/deselection, hover ring, [G] fit, and [C] reset.
 */
class SelectableGridHandler : public IGridAppHandler {
public:
    bool showActionButtons() const override { return true; }
    bool statusIsError() const override { return hasError_; }

    void onMouseDown(int sx, int sy, const GridLayout& layout) override;
    void onMouseMove(int sx, int sy, bool leftDown, const GridLayout& layout) override;
    void onMouseUp(int /*sx*/, int /*sy*/, const GridLayout& /*layout*/) override {}
    void onKeyDown(WPARAM vk, const GridLayout& layout) override;
    void drawOverlay(Gdiplus::Graphics& g, const GridLayout& layout) override;

protected:
    virtual bool fitSelection(const std::vector<Point2D>& points, std::string& errorOut) = 0;
    virtual void clearFitResult() = 0;
    virtual void drawFitResult(Gdiplus::Graphics& g, const GridLayout& layout) = 0;

    const std::set<GridPoint>& selectedPoints() const { return selected_; }
    const std::wstring& errorMessage() const { return errorMsg_; }

private:
    std::set<GridPoint> selected_;
    bool hasHover_ = false;
    GridPoint hoverPt_{};
    bool hasError_ = false;
    std::wstring errorMsg_;
};

} // namespace ui
} // namespace articulus

#include "grid_window.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <sstream>

namespace articulus {
namespace ui {

namespace {

constexpr int kHeaderHeight = 68;
constexpr int kFooterHeight = 64;
constexpr int kGridPadding = 38;

struct WindowState {
    IGridAppHandler* handler = nullptr;
    GridLayout layout{};
    bool leftDown = false;
    Gdiplus::RectF fitBtnRect{};
    Gdiplus::RectF resetBtnRect{};
    bool hoverFitBtn = false;
    bool hoverResetBtn = false;
};

GridLayout computeLayout(int clientW, int clientH) {
    GridLayout layout;
    layout.width = clientW;
    layout.height = clientH;

    int availW = std::max(120, clientW - 2 * kGridPadding);
    int availH = std::max(120, clientH - kHeaderHeight - kFooterHeight - 2 * kGridPadding);
    int span = std::min(availW, availH);

    layout.spacing = static_cast<double>(span) / static_cast<double>(GRID_SIZE - 1);
    double gridPx = layout.spacing * static_cast<double>(GRID_SIZE - 1);
    layout.originX = 0.5 * (static_cast<double>(clientW) - gridPx);
    layout.originY = static_cast<double>(kHeaderHeight) +
                     0.5 * (static_cast<double>(clientH - kHeaderHeight - kFooterHeight) - gridPx);
    layout.dotRadiusPx = std::max(3.5, std::min(6.5, layout.spacing * 0.21));
    return layout;
}

void drawButton(Gdiplus::Graphics& g,
                const Gdiplus::RectF& rect,
                const std::wstring& text,
                bool primary,
                bool hovered) {
    Gdiplus::Color fill = primary
        ? (hovered ? Gdiplus::Color(29, 78, 216) : Gdiplus::Color(37, 99, 235))
        : (hovered ? Gdiplus::Color(226, 232, 240) : Gdiplus::Color(241, 245, 249));
    Gdiplus::Color border = primary
        ? Gdiplus::Color(29, 78, 216)
        : Gdiplus::Color(203, 213, 225);
    Gdiplus::Color textColor = primary
        ? Gdiplus::Color(255, 255, 255)
        : Gdiplus::Color(30, 41, 59);

    Gdiplus::GraphicsPath path;
    float r = 6.0f;
    float d = 2.0f * r;
    path.AddArc(rect.X, rect.Y, d, d, 180, 90);
    path.AddArc(rect.X + rect.Width - d, rect.Y, d, d, 270, 90);
    path.AddArc(rect.X + rect.Width - d, rect.Y + rect.Height - d, d, d, 0, 90);
    path.AddArc(rect.X, rect.Y + rect.Height - d, d, d, 90, 90);
    path.CloseFigure();

    Gdiplus::SolidBrush fillBrush(fill);
    Gdiplus::Pen borderPen(border, 1.0f);
    g.FillPath(&fillBrush, &path);
    g.DrawPath(&borderPen, &path);

    Gdiplus::FontFamily fontFamily(L"Segoe UI");
    Gdiplus::Font font(&fontFamily, 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush textBrush(textColor);
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    g.DrawString(text.c_str(), -1, &font, rect, &fmt, &textBrush);
}

void paintWindow(HWND hwnd, WindowState* state) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);

    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = std::max(1, static_cast<int>(rc.right - rc.left));
    int h = std::max(1, static_cast<int>(rc.bottom - rc.top));
    state->layout = computeLayout(w, h);

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

    {
        Gdiplus::Graphics g(memDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        // Background
        g.Clear(Gdiplus::Color(248, 250, 252));

        // Header card
        Gdiplus::SolidBrush headerBg(Gdiplus::Color(255, 255, 255));
        g.FillRectangle(&headerBg, 0, 0, w, kHeaderHeight);
        Gdiplus::Pen dividerPen(Gdiplus::Color(226, 232, 240), 1.0f);
        g.DrawLine(&dividerPen, 0, kHeaderHeight, w, kHeaderHeight);

        Gdiplus::FontFamily fontFamily(L"Segoe UI");
        Gdiplus::Font titleFont(&fontFamily, 18.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font subFont(&fontFamily, 12.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::Font labelFont(&fontFamily, 10.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::Font statusFont(&fontFamily, 12.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font legendFont(&fontFamily, 11.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

        Gdiplus::SolidBrush darkBrush(Gdiplus::Color(15, 23, 42));
        Gdiplus::SolidBrush mutedBrush(Gdiplus::Color(100, 116, 139));

        g.DrawString(state->handler->headerTitle().c_str(), -1, &titleFont,
                     Gdiplus::PointF(20.0f, 12.0f), &darkBrush);
        g.DrawString(state->handler->headerSubtitle().c_str(), -1, &subFont,
                     Gdiplus::PointF(20.0f, 39.0f), &mutedBrush);

        if (state->handler->showActionButtons()) {
            state->resetBtnRect = Gdiplus::RectF(static_cast<float>(w - 110), 18.0f, 90.0f, 32.0f);
            state->fitBtnRect = Gdiplus::RectF(static_cast<float>(w - 216), 18.0f, 96.0f, 32.0f);
            drawButton(g, state->fitBtnRect, L"Fit (G)", true, state->hoverFitBtn);
            drawButton(g, state->resetBtnRect, L"Reset (C)", false, state->hoverResetBtn);
        } else {
            state->fitBtnRect = Gdiplus::RectF();
            state->resetBtnRect = Gdiplus::RectF();
        }

        // Grid background card
        const GridLayout& lay = state->layout;
        float gridLeft = static_cast<float>(lay.originX);
        float gridTop = static_cast<float>(lay.originY);
        float gridSpan = static_cast<float>(lay.spacing * (GRID_SIZE - 1));

        Gdiplus::SolidBrush canvasBg(Gdiplus::Color(255, 255, 255));
        Gdiplus::Pen canvasBorder(Gdiplus::Color(226, 232, 240), 1.0f);
        float cardPad = 24.0f;
        g.FillRectangle(&canvasBg, gridLeft - cardPad, gridTop - cardPad,
                        gridSpan + 2.0f * cardPad, gridSpan + 2.0f * cardPad);
        g.DrawRectangle(&canvasBorder, gridLeft - cardPad, gridTop - cardPad,
                        gridSpan + 2.0f * cardPad, gridSpan + 2.0f * cardPad);

        // Subtle gridlines and coordinate indices (0..19)
        Gdiplus::Pen gridLinePen(Gdiplus::Color(241, 245, 249), 1.0f);
        Gdiplus::StringFormat centerFmt;
        centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
        centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        for (int i = 0; i < GRID_SIZE; ++i) {
            float x = static_cast<float>(lay.originX + i * lay.spacing);
            float y = static_cast<float>(lay.originY + i * lay.spacing);
            g.DrawLine(&gridLinePen, x, gridTop, x, gridTop + gridSpan);
            g.DrawLine(&gridLinePen, gridLeft, y, gridLeft + gridSpan, y);

            std::wostringstream oss;
            oss << i;
            std::wstring idxStr = oss.str();
            Gdiplus::RectF colRect(x - 12.0f, gridTop - 21.0f, 24.0f, 14.0f);
            g.DrawString(idxStr.c_str(), -1, &labelFont, colRect, &centerFmt, &mutedBrush);
            Gdiplus::RectF rowRect(gridLeft - 23.0f, y - 7.0f, 18.0f, 14.0f);
            g.DrawString(idxStr.c_str(), -1, &labelFont, rowRect, &centerFmt, &mutedBrush);
        }

        // Base 20x20 grid of gray points
        Gdiplus::SolidBrush grayDotBrush(Gdiplus::Color(156, 163, 175));
        Gdiplus::Pen grayDotPen(Gdiplus::Color(107, 114, 128), 1.0f);
        float r = static_cast<float>(lay.dotRadiusPx);
        for (int row = 0; row < GRID_SIZE; ++row) {
            for (int col = 0; col < GRID_SIZE; ++col) {
                Point2D sp = lay.gridToScreen(Point2D{static_cast<double>(col), static_cast<double>(row)});
                float x = static_cast<float>(sp.x) - r;
                float y = static_cast<float>(sp.y) - r;
                g.FillEllipse(&grayDotBrush, x, y, 2.0f * r, 2.0f * r);
                g.DrawEllipse(&grayDotPen, x, y, 2.0f * r, 2.0f * r);
            }
        }

        // Mode-specific overlay (selected points, circles, ellipses)
        state->handler->drawOverlay(g, lay);

        // Footer bar
        int footerY = h - kFooterHeight;
        g.FillRectangle(&headerBg, 0, footerY, w, kFooterHeight);
        g.DrawLine(&dividerPen, 0, footerY, w, footerY);

        Gdiplus::SolidBrush statusBrush(state->handler->statusIsError()
                                            ? Gdiplus::Color(220, 38, 38)
                                            : Gdiplus::Color(30, 41, 59));
        g.DrawString(state->handler->statusText().c_str(), -1, &statusFont,
                     Gdiplus::PointF(20.0f, static_cast<float>(footerY + 10)), &statusBrush);

        // Legend row
        float lx = 20.0f;
        float ly = static_cast<float>(footerY + 38);
        for (const LegendItem& item : state->handler->legendItems()) {
            if (item.isDot) {
                Gdiplus::SolidBrush b(item.color);
                g.FillEllipse(&b, lx, ly + 2.0f, 10.0f, 10.0f);
            } else {
                Gdiplus::Pen p(item.color, 2.2f);
                if (item.dashed) {
                    p.SetDashStyle(Gdiplus::DashStyleDash);
                }
                g.DrawLine(&p, lx, ly + 7.0f, lx + 16.0f, ly + 7.0f);
            }
            float textOffset = item.isDot ? 15.0f : 22.0f;
            Gdiplus::RectF measured;
            g.MeasureString(item.label.c_str(), -1, &legendFont, Gdiplus::PointF(0, 0), &measured);
            g.DrawString(item.label.c_str(), -1, &legendFont,
                         Gdiplus::PointF(lx + textOffset, ly), &mutedBrush);
            lx += textOffset + measured.Width + 16.0f;
        }
    }

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
    EndPaint(hwnd, &ps);
}

LRESULT CALLBACK GridWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* state = reinterpret_cast<WindowState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            state = reinterpret_cast<WindowState*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_SIZE:
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_PAINT:
            if (state && state->handler) {
                paintWindow(hwnd, state);
            }
            return 0;
        case WM_LBUTTONDOWN: {
            if (!state || !state->handler) break;
            SetFocus(hwnd);
            int sx = static_cast<short>(LOWORD(lParam));
            int sy = static_cast<short>(HIWORD(lParam));
            if (state->handler->showActionButtons()) {
                Gdiplus::PointF pt(static_cast<float>(sx), static_cast<float>(sy));
                if (state->fitBtnRect.Contains(pt)) {
                    state->handler->onKeyDown('G', state->layout);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                if (state->resetBtnRect.Contains(pt)) {
                    state->handler->onKeyDown('C', state->layout);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
            }
            state->leftDown = true;
            SetCapture(hwnd);
            state->handler->onMouseDown(sx, sy, state->layout);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (!state || !state->handler) break;
            int sx = static_cast<short>(LOWORD(lParam));
            int sy = static_cast<short>(HIWORD(lParam));
            if (state->handler->showActionButtons()) {
                Gdiplus::PointF pt(static_cast<float>(sx), static_cast<float>(sy));
                state->hoverFitBtn = state->fitBtnRect.Contains(pt);
                state->hoverResetBtn = state->resetBtnRect.Contains(pt);
            }
            state->handler->onMouseMove(sx, sy, state->leftDown, state->layout);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_LBUTTONUP: {
            if (!state || !state->handler) break;
            int sx = static_cast<short>(LOWORD(lParam));
            int sy = static_cast<short>(HIWORD(lParam));
            if (state->leftDown) {
                state->leftDown = false;
                ReleaseCapture();
            }
            state->handler->onMouseUp(sx, sy, state->layout);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_RBUTTONDOWN: {
            if (!state || !state->handler) break;
            int sx = static_cast<short>(LOWORD(lParam));
            int sy = static_cast<short>(HIWORD(lParam));
            state->handler->onRightClick(sx, sy, state->layout);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_KEYDOWN: {
            if (!state || !state->handler) break;
            state->handler->onKeyDown(wParam, state->layout);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

void drawCircleStroke(Gdiplus::Graphics& g,
                      const GridLayout& layout,
                      const Circle& c,
                      const Gdiplus::Color& color,
                      float widthPx,
                      bool dashed) {
    if (!c.valid || c.radius <= 0.0) {
        return;
    }
    Point2D sc = layout.gridToScreen(c.center);
    float rPx = static_cast<float>(c.radius * layout.spacing);
    Gdiplus::Pen pen(color, widthPx);
    if (dashed) {
        pen.SetDashStyle(Gdiplus::DashStyleDash);
    }
    g.DrawEllipse(&pen,
                  static_cast<float>(sc.x) - rPx,
                  static_cast<float>(sc.y) - rPx,
                  2.0f * rPx,
                  2.0f * rPx);
}

void drawCrosshair(Gdiplus::Graphics& g,
                   const GridLayout& layout,
                   Point2D centerGrid,
                   const Gdiplus::Color& color,
                   float sizePx) {
    Point2D sc = layout.gridToScreen(centerGrid);
    Gdiplus::Pen pen(color, 1.8f);
    float cx = static_cast<float>(sc.x);
    float cy = static_cast<float>(sc.y);
    g.DrawLine(&pen, cx - sizePx, cy, cx + sizePx, cy);
    g.DrawLine(&pen, cx, cy - sizePx, cx, cy + sizePx);
}

void drawHighlightedPoints(Gdiplus::Graphics& g,
                           const GridLayout& layout,
                           const std::vector<GridPoint>& pts,
                           const Gdiplus::Color& fillColor,
                           const Gdiplus::Color& borderColor) {
    float r = static_cast<float>(layout.dotRadiusPx * 1.28);
    Gdiplus::SolidBrush brush(fillColor);
    Gdiplus::Pen pen(borderColor, 1.6f);
    for (const GridPoint& pt : pts) {
        Point2D sp = layout.gridToScreen(Point2D{static_cast<double>(pt.col),
                                                 static_cast<double>(pt.row)});
        float x = static_cast<float>(sp.x) - r;
        float y = static_cast<float>(sp.y) - r;
        g.FillEllipse(&brush, x, y, 2.0f * r, 2.0f * r);
        g.DrawEllipse(&pen, x, y, 2.0f * r, 2.0f * r);
    }
}

int runGridApp(HINSTANCE hInstance, int nCmdShow, IGridAppHandler& handler) {
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken = 0;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

    const wchar_t* kClassName = L"ArticulusGridWindowClass";

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = GridWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_CROSS));
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kClassName;
    RegisterClassExW(&wc);

    WindowState state;
    state.handler = &handler;

    RECT desired{0, 0, 720, 720};
    AdjustWindowRect(&desired, WS_OVERLAPPEDWINDOW, FALSE);

    HWND hwnd = CreateWindowExW(
        0,
        kClassName,
        handler.windowTitle().c_str(),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        desired.right - desired.left,
        desired.bottom - desired.top,
        nullptr, nullptr, hInstance, &state);

    if (!hwnd) {
        Gdiplus::GdiplusShutdown(gdiplusToken);
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    return static_cast<int>(msg.wParam);
}

std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) {
        return L"";
    }
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring out(static_cast<size_t>(n > 0 ? n - 1 : 0), L'\0');
    if (n > 1) {
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &out[0], n);
    }
    return out;
}

void SelectableGridHandler::onMouseDown(int sx, int sy, const GridLayout& layout) {
    GridPoint gp{};
    if (layout.nearestGridPoint(sx, sy, gp)) {
        auto it = selected_.find(gp);
        if (it != selected_.end()) {
            selected_.erase(it);
        } else {
            selected_.insert(gp);
        }
        clearFitResult();
        hasError_ = false;
        errorMsg_.clear();
    }
}

void SelectableGridHandler::onMouseMove(int sx, int sy, bool, const GridLayout& layout) {
    GridPoint gp{};
    hasHover_ = layout.nearestGridPoint(sx, sy, gp);
    if (hasHover_) {
        hoverPt_ = gp;
    }
}

void SelectableGridHandler::onKeyDown(WPARAM vk, const GridLayout&) {
    if (vk == 'G') {
        std::vector<Point2D> pts;
        pts.reserve(selected_.size());
        for (const GridPoint& gp : selected_) {
            pts.push_back(Point2D{static_cast<double>(gp.col),
                                  static_cast<double>(gp.row)});
        }
        std::string err;
        if (!fitSelection(pts, err)) {
            hasError_ = true;
            errorMsg_ = utf8ToWide(err);
        } else {
            hasError_ = false;
            errorMsg_.clear();
        }
    } else if (vk == 'C') {
        selected_.clear();
        clearFitResult();
        hasError_ = false;
        errorMsg_.clear();
    }
}

void SelectableGridHandler::drawOverlay(Gdiplus::Graphics& g, const GridLayout& layout) {
    if (hasHover_) {
        Point2D sp = layout.gridToScreen(Point2D{static_cast<double>(hoverPt_.col),
                                                 static_cast<double>(hoverPt_.row)});
        float hr = static_cast<float>(layout.dotRadiusPx * 1.8);
        Gdiplus::Pen hoverPen(Gdiplus::Color(148, 163, 184), 1.5f);
        g.DrawEllipse(&hoverPen,
                      static_cast<float>(sp.x) - hr,
                      static_cast<float>(sp.y) - hr,
                      2.0f * hr, 2.0f * hr);
    }

    std::vector<GridPoint> pts(selected_.begin(), selected_.end());
    drawHighlightedPoints(g, layout, pts,
                          Gdiplus::Color(37, 99, 235),
                          Gdiplus::Color(30, 64, 175));

    drawFitResult(g, layout);
}

} // namespace ui
} // namespace articulus

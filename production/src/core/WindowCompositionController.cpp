#include "WindowCompositionController.h"
#include <QDebug>
#include <algorithm>

namespace ClinicalCore {

WindowCompositionController::WindowCompositionController(QObject* parent)
    : QObject(parent)
{
}

WindowCompositionController::~WindowCompositionController()
{
}

void WindowCompositionController::attachToWindow(QQuickWindow* window)
{
    if (!window || m_window == window) {
        return;
    }
    m_window = window;

#ifdef Q_OS_WIN
    m_hwnd = reinterpret_cast<HWND>(m_window->winId());
    if (m_hwnd) {
        setupDwmComposition();
    }
#endif
}

void WindowCompositionController::setupDwmComposition()
{
#ifdef Q_OS_WIN
    if (!m_hwnd) return;

    // Extend DWM frame into client area for transparent glass composition without black background
    MARGINS margins = {-1, -1, -1, -1};
    DwmExtendFrameIntoClientArea(m_hwnd, &margins);

    m_compositionActive = true;
    emit compositionActiveChanged();
#endif
}

void WindowCompositionController::prepareTransitionEnvelope(int currentW, int currentH, int targetW, int targetH, int anchorRightX, int anchorTopY)
{
    Q_UNUSED(currentW)
    Q_UNUSED(currentH)
    Q_UNUSED(targetW)
    Q_UNUSED(targetH)
    Q_UNUSED(anchorRightX)
    Q_UNUSED(anchorTopY)
}

void WindowCompositionController::commitSettledBounds(int finalX, int finalY, int finalW, int finalH)
{
    Q_UNUSED(finalX)
    Q_UNUSED(finalY)
    Q_UNUSED(finalW)
    Q_UNUSED(finalH)
}

void WindowCompositionController::syncDwmFrame()
{
}

} // namespace ClinicalCore

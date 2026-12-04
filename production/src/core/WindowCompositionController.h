#pragma once

#include <QObject>
#include <QQuickWindow>
#include <QRect>

#ifdef Q_OS_WIN
#include <windows.h>
#include <dwmapi.h>
#include <dcomp.h>
#endif

namespace ClinicalCore {

class WindowCompositionController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool compositionActive READ compositionActive NOTIFY compositionActiveChanged)

public:
    explicit WindowCompositionController(QObject* parent = nullptr);
    ~WindowCompositionController() override;

    Q_INVOKABLE void attachToWindow(QQuickWindow* window);
    Q_INVOKABLE void prepareTransitionEnvelope(int currentW, int currentH, int targetW, int targetH, int anchorRightX, int anchorTopY);
    Q_INVOKABLE void commitSettledBounds(int finalX, int finalY, int finalW, int finalH);

    bool compositionActive() const { return m_compositionActive; }

signals:
    void compositionActiveChanged();

private:
    void setupDwmComposition();
    void syncDwmFrame();

    QQuickWindow* m_window{nullptr};
    bool m_compositionActive{false};

#ifdef Q_OS_WIN
    HWND m_hwnd{nullptr};
    IDCompositionDevice* m_dcompDevice{nullptr};
    IDCompositionTarget* m_dcompTarget{nullptr};
    IDCompositionVisual* m_rootVisual{nullptr};
#endif
};

} // namespace ClinicalCore


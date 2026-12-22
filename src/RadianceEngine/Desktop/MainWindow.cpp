#include "MainWindow.h"
#include "Viewport.h"

app::MainWindow::MainWindow()
{
    setWindowTitle("RadianceEngine");
    resize(560, 320);

    // The container takes ownership of the native window.
    auto* container = QWidget::createWindowContainer(new Viewport, this);
    container->setFocusPolicy(Qt::StrongFocus);
    setCentralWidget(container);
}

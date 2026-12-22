#include "MainWindow.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QImage>

app::MainWindow::MainWindow()
{
    setWindowTitle("RadianceEngine");
    resize(560, 320);

    // Qt releases the central widget and its children when the window closes.
    auto* content = new QWidget(this);
    auto* layout = new QVBoxLayout(content);
    setCentralWidget(content);

    auto* message = new QLabel("Ready", content);
    auto* button = new QPushButton("Run", content);

    layout->addWidget(message);
    layout->addWidget(button);

    connect(button, &QPushButton::clicked, this, [message] {
        // Call application code from the button handler.
        message->setText("Running RadianceEngine");
    });
}

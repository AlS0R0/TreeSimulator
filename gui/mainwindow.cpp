#include "mainwindow.h"

#include "web_bridge.h"

#include <QUrl>
#include <QWebChannel>
#include <QWebEnginePage>
#include <QWebEngineView>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("TreeSimulator");
    resize(1280, 800);

    view_ = new QWebEngineView(this);
    bridge_ = new WebBridge(this);
    QWebChannel* channel = new QWebChannel(this);
    channel->registerObject(QStringLiteral("backend"), bridge_);
    view_->page()->setWebChannel(channel);
    view_->setUrl(QUrl(QStringLiteral("qrc:/web/index.html")));
    setCentralWidget(view_);
}

MainWindow::~MainWindow() = default;

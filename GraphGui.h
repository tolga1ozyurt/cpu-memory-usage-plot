#ifndef GRAPHGUI_H
#define GRAPHGUI_H

#include <QDialog>
#include <mainwindow.h>

namespace Ui {
class GraphGui;
}

class GraphGui : public QDialog
{
    Q_OBJECT

public:
    explicit GraphGui(QWidget *parent = nullptr);
    ~GraphGui();

private:
    Ui::GraphGui *ui;
};

#endif // GRAPHGUI_H

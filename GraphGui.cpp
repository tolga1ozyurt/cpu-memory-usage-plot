#include "GraphGui.h"
#include "ui_GraphGui.h"

GraphGui::GraphGui(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::GraphGui)
{
    ui->setupUi(this);
}

GraphGui::~GraphGui()
{
    delete ui;
}

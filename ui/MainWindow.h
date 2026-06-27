#pragma once
#include <QMainWindow>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTabWidget>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QHeaderView>
#include <QGroupBox>
#include <chrono>
#include "../src/MiniDB.h"
#include "../src/MovieParser.h"
#include "RBTreeWidget.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow() {}

private slots:
    void loadData();
    void onSearch();
    void onRangeQuery();
    void onTopK();
    void onMedian();
    void onPercentile();
    void onInsert();
    void onDelete();
    void onExperiment();

private:
    MiniDB db;
    bool dataLoaded = false;

    // Widgets principales
    QTabWidget* tabs;

    // Tab 1: Datos
    QTableWidget* table;
    QPushButton* btnLoad;
    QLabel* lblStatus;

    // Tab 2: Consultas
    QLineEdit* editSearchId;
    QDoubleSpinBox* spinRangeL;
    QDoubleSpinBox* spinRangeR;
    QSpinBox* spinTopK;
    QDoubleSpinBox* spinPercentile;
    QTextEdit* queryResult;
    QLabel* lblQueryTime;

    // Tab 3: Árbol
    RBTreeWidget* treeWidget;

    // Tab 4: Experimentos
    QTextEdit* experimentResult;

    void setupUI();
    void populateTable(const std::vector<Record>& records);
    void showResult(const std::vector<Record>& records, const QString& op,
                    long long rbtUs, long long linearUs, int nodesVisited);
    QString recordToString(const Record& r);
};
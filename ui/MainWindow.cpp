#include "MainWindow.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Mini DB — Red-Black Tree Aumentado");
    setMinimumSize(1100, 700);
    setupUI();
}

void MainWindow::setupUI() {
    QWidget* central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout* mainLayout = new QVBoxLayout(central);

    // Header
    QLabel* title = new QLabel("🎬 Mini DB con Red-Black Tree Aumentado — MovieLens 100K");
    title->setStyleSheet("font-size: 16px; font-weight: bold; color: #61afef; padding: 8px;");
    mainLayout->addWidget(title);

    // Botón cargar
    QHBoxLayout* topBar = new QHBoxLayout();
    btnLoad = new QPushButton("📂 Cargar MovieLens");
    btnLoad->setFixedHeight(36);
    lblStatus = new QLabel("Sin datos cargados");
    lblStatus->setStyleSheet("color: #98c379;");
    topBar->addWidget(btnLoad);
    topBar->addWidget(lblStatus);
    topBar->addStretch();
    mainLayout->addLayout(topBar);

    // Tabs
    tabs = new QTabWidget();
    mainLayout->addWidget(tabs);

    // ── TAB 1: DATOS ────────────────────────────────────
    QWidget* tabData = new QWidget();
    QVBoxLayout* dataLayout = new QVBoxLayout(tabData);
    table = new QTableWidget();
    table->setColumnCount(5);
    table->setHorizontalHeaderLabels({"ID", "Título", "Géneros", "Rating Promedio", "N° Ratings"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    dataLayout->addWidget(table);

    // Insert / Delete
    QGroupBox* crudBox = new QGroupBox("Insertar / Eliminar");
    QHBoxLayout* crudLayout = new QHBoxLayout(crudBox);
    QLineEdit* editInsertId    = new QLineEdit(); editInsertId->setPlaceholderText("ID");
    QLineEdit* editInsertTitle = new QLineEdit(); editInsertTitle->setPlaceholderText("Título");
    QLineEdit* editInsertGenre = new QLineEdit(); editInsertGenre->setPlaceholderText("Géneros");
    QDoubleSpinBox* spinInsertRating = new QDoubleSpinBox();
    spinInsertRating->setRange(0.0, 5.0); spinInsertRating->setSingleStep(0.5);
    QPushButton* btnInsert = new QPushButton("Insertar");
    QLineEdit* editDeleteId = new QLineEdit(); editDeleteId->setPlaceholderText("ID a eliminar");
    QPushButton* btnDelete = new QPushButton("Eliminar");
    crudLayout->addWidget(editInsertId);
    crudLayout->addWidget(editInsertTitle);
    crudLayout->addWidget(editInsertGenre);
    crudLayout->addWidget(spinInsertRating);
    crudLayout->addWidget(btnInsert);
    crudLayout->addSpacing(20);
    crudLayout->addWidget(editDeleteId);
    crudLayout->addWidget(btnDelete);
    dataLayout->addWidget(crudBox);
    tabs->addTab(tabData, "📋 Datos");

    connect(btnInsert, &QPushButton::clicked, [=]() {
        if (!dataLoaded) return;
        Record r;
        r.movieId = editInsertId->text().toInt();
        r.title = editInsertTitle->text().toStdString();
        r.genres = editInsertGenre->text().toStdString();
        r.avgRating = spinInsertRating->value();
        r.ratingCount = 1;
        if (db.contains(r.movieId)) {
            QMessageBox::warning(this, "Error", "Ya existe un registro con ese ID.");
            return;
        }
        db.insertRecord(r);
        populateTable({r});
        treeWidget->setTree(db.getIndex());
    });

    connect(btnDelete, &QPushButton::clicked, [=]() {
        if (!dataLoaded) return;
        int id = editDeleteId->text().toInt();
        if (!db.contains(id)) {
            QMessageBox::warning(this, "Error", "ID no encontrado.");
            return;
        }
        db.deleteRecord(id);
        treeWidget->setTree(db.getIndex());
        lblStatus->setText(QString("Registro %1 eliminado").arg(id));

        for (int row = 0; row < table->rowCount(); row++) {
            QTableWidgetItem* item = table->item(row, 0);
            if (item && item->text().toInt() == id) {
                table->removeRow(row);
                break;
            }
        }
    });

    // ── TAB 2: CONSULTAS ────────────────────────────────
    QWidget* tabQuery = new QWidget();
    QVBoxLayout* queryLayout = new QVBoxLayout(tabQuery);

    // Buscar por ID
    QGroupBox* boxId = new QGroupBox("Buscar por ID");
    QHBoxLayout* idLayout = new QHBoxLayout(boxId);
    editSearchId = new QLineEdit(); editSearchId->setPlaceholderText("movieId");
    QPushButton* btnSearch = new QPushButton("Buscar");
    idLayout->addWidget(editSearchId);
    idLayout->addWidget(btnSearch);
    queryLayout->addWidget(boxId);

    // Rango
    QGroupBox* boxRange = new QGroupBox("Consulta por rango de rating");
    QHBoxLayout* rangeLayout = new QHBoxLayout(boxRange);
    spinRangeL = new QDoubleSpinBox(); spinRangeL->setRange(0,5); spinRangeL->setValue(3.5); spinRangeL->setSingleStep(0.5);
    spinRangeR = new QDoubleSpinBox(); spinRangeR->setRange(0,5); spinRangeR->setValue(4.5); spinRangeR->setSingleStep(0.5);
    QPushButton* btnRange = new QPushButton("Consultar rango");
    rangeLayout->addWidget(new QLabel("De:"));
    rangeLayout->addWidget(spinRangeL);
    rangeLayout->addWidget(new QLabel("A:"));
    rangeLayout->addWidget(spinRangeR);
    rangeLayout->addWidget(btnRange);
    queryLayout->addWidget(boxRange);

    // TopK + Median + Percentile
    QGroupBox* boxStats = new QGroupBox("Estadísticas");
    QHBoxLayout* statsLayout = new QHBoxLayout(boxStats);
    spinTopK = new QSpinBox(); spinTopK->setRange(1,100); spinTopK->setValue(10);
    QPushButton* btnTopK = new QPushButton("Top-K");
    QPushButton* btnMedian = new QPushButton("Mediana");
    spinPercentile = new QDoubleSpinBox(); spinPercentile->setRange(0,100); spinPercentile->setValue(90);
    QPushButton* btnPercentile = new QPushButton("Percentil");
    statsLayout->addWidget(new QLabel("K:"));
    statsLayout->addWidget(spinTopK);
    statsLayout->addWidget(btnTopK);
    statsLayout->addWidget(btnMedian);
    statsLayout->addWidget(new QLabel("P:"));
    statsLayout->addWidget(spinPercentile);
    statsLayout->addWidget(btnPercentile);
    queryLayout->addWidget(boxStats);

    // Resultado
    queryResult = new QTextEdit();
    queryResult->setReadOnly(true);
    queryResult->setStyleSheet("background: #1e1e2e; color: #abb2bf; font-family: monospace;");
    lblQueryTime = new QLabel("Tiempo: —");
    lblQueryTime->setStyleSheet("color: #e5c07b; font-weight: bold;");
    queryLayout->addWidget(queryResult);
    queryLayout->addWidget(lblQueryTime);
    tabs->addTab(tabQuery, "🔍 Consultas");

    connect(btnSearch, &QPushButton::clicked, this, &MainWindow::onSearch);
    connect(btnRange,  &QPushButton::clicked, this, &MainWindow::onRangeQuery);
    connect(btnTopK,   &QPushButton::clicked, this, &MainWindow::onTopK);
    connect(btnMedian, &QPushButton::clicked, this, &MainWindow::onMedian);
    connect(btnPercentile, &QPushButton::clicked, this, &MainWindow::onPercentile);

    // ── TAB 3: ÁRBOL ────────────────────────────────────
    QWidget* tabTree = new QWidget();
    QVBoxLayout* treeLayout = new QVBoxLayout(tabTree);
    QLabel* treeLegend = new QLabel("🔴 Nodo rojo   ⚫ Nodo negro   🟡 Nodo visitado   [n] = subtreeSize");
    treeLegend->setStyleSheet("color: #abb2bf; padding: 4px;");
    treeWidget = new RBTreeWidget();
    treeLayout->addWidget(treeLegend);
    treeLayout->addWidget(treeWidget);
    tabs->addTab(tabTree, "🌳 Árbol RBT");

    // ── TAB 4: EXPERIMENTOS ─────────────────────────────
    QWidget* tabExp = new QWidget();
    QVBoxLayout* expLayout = new QVBoxLayout(tabExp);
    QPushButton* btnExp = new QPushButton("▶ Ejecutar experimentos (3 tamaños)");
    btnExp->setFixedHeight(40);
    experimentResult = new QTextEdit();
    experimentResult->setReadOnly(true);
    experimentResult->setStyleSheet("background: #1e1e2e; color: #98c379; font-family: monospace; font-size: 12px;");
    expLayout->addWidget(btnExp);
    expLayout->addWidget(experimentResult);
    tabs->addTab(tabExp, "📊 Experimentos");
    connect(btnExp, &QPushButton::clicked, this, &MainWindow::onExperiment);

    // Conectar carga
    connect(btnLoad, &QPushButton::clicked, this, &MainWindow::loadData);

    // Estilo global
    setStyleSheet(R"(
        QMainWindow, QWidget { background: #282c34; color: #abb2bf; }
        QPushButton { background: #61afef; color: #282c34; border-radius: 4px; padding: 6px 12px; font-weight: bold; }
        QPushButton:hover { background: #528bce; }
        QTabWidget::pane { border: 1px solid #3e4451; }
        QTabBar::tab { background: #3e4451; color: #abb2bf; padding: 8px 16px; }
        QTabBar::tab:selected { background: #61afef; color: #282c34; }
        QGroupBox { border: 1px solid #3e4451; border-radius: 4px; margin-top: 8px; padding-top: 8px; }
        QGroupBox::title { color: #61afef; }
        QLineEdit, QSpinBox, QDoubleSpinBox { background: #3e4451; color: #abb2bf; border: 1px solid #528bce; border-radius: 3px; padding: 4px; }
        QTableWidget { background: #21252b; color: #abb2bf; gridline-color: #3e4451; }
        QHeaderView::section { background: #3e4451; color: #61afef; padding: 4px; }
    )");
}

void MainWindow::loadData() {
    QString moviesPath  = QFileDialog::getOpenFileName(this, "Selecciona movies.csv",  "", "CSV (*.csv)");
    if (moviesPath.isEmpty()) return;
    QString ratingsPath = QFileDialog::getOpenFileName(this, "Selecciona ratings.csv", "", "CSV (*.csv)");
    if (ratingsPath.isEmpty()) return;

    auto records = MovieParser::parse(moviesPath.toStdString(), ratingsPath.toStdString());
    for (const auto& r : records) db.insertRecord(r);

    populateTable(records);
    treeWidget->setTree(db.getIndex());
    dataLoaded = true;
    lblStatus->setText(QString("✅ %1 películas cargadas").arg(records.size()));
}

void MainWindow::populateTable(const std::vector<Record>& records) {
    int row = table->rowCount();
    table->setRowCount(row + (int)records.size());
    for (const auto& r : records) {
        table->setItem(row, 0, new QTableWidgetItem(QString::number(r.movieId)));
        table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(r.title)));
        table->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(r.genres)));
        table->setItem(row, 3, new QTableWidgetItem(QString::number(r.avgRating, 'f', 3)));
        table->setItem(row, 4, new QTableWidgetItem(QString::number(r.ratingCount)));
        row++;
    }
}

void MainWindow::onSearch() {
    if (!dataLoaded) return;
    int id = editSearchId->text().toInt();
    auto t1 = std::chrono::high_resolution_clock::now();
    try {
        Record r = db.findById(id);
        auto t2 = std::chrono::high_resolution_clock::now();
        long long us = std::chrono::duration_cast<std::chrono::microseconds>(t2-t1).count();
        queryResult->setText(recordToString(r));
        lblQueryTime->setText(QString("Tiempo HashTable: %1 µs  |  O(1)").arg(us));
    } catch (...) {
        queryResult->setText("ID no encontrado.");
    }
}

void MainWindow::onRangeQuery() {
    if (!dataLoaded) return;
    double l = spinRangeL->value();
    double r = spinRangeR->value();

    // RBT
    auto t1 = std::chrono::high_resolution_clock::now();
    auto rbtResult = db.findBetween(l, r);
    auto t2 = std::chrono::high_resolution_clock::now();
    long long rbtUs = std::chrono::duration_cast<std::chrono::microseconds>(t2-t1).count();

    // Escaneo lineal
    auto t3 = std::chrono::high_resolution_clock::now();
    auto linResult = db.linearScan(l, r);
    auto t4 = std::chrono::high_resolution_clock::now();
    long long linUs = std::chrono::duration_cast<std::chrono::microseconds>(t4-t3).count();

    int nodesVisited = db.countBetween(l, r);
    showResult(rbtResult, "Rango", rbtUs, linUs, nodesVisited);

    // Resaltar nodos visitados en el árbol
    std::vector<double> keys;
    for (double k = l; k <= r; k += 0.5) keys.push_back(k);
    treeWidget->highlightNodes(keys);
    tabs->setCurrentIndex(2);
}

void MainWindow::onTopK() {
    if (!dataLoaded) return;
    int k = spinTopK->value();
    auto t1 = std::chrono::high_resolution_clock::now();
    auto result = db.topK(k);
    auto t2 = std::chrono::high_resolution_clock::now();
    long long us = std::chrono::duration_cast<std::chrono::microseconds>(t2-t1).count();
    showResult(result, QString("Top-%1").arg(k), us, 0, k);
}

void MainWindow::onMedian() {
    if (!dataLoaded) return;
    auto t1 = std::chrono::high_resolution_clock::now();
    double med = db.median();
    auto t2 = std::chrono::high_resolution_clock::now();
    long long us = std::chrono::duration_cast<std::chrono::microseconds>(t2-t1).count();
    queryResult->setText(QString("Mediana de ratings: %1").arg(med, 0, 'f', 3));
    lblQueryTime->setText(QString("RBT: %1 µs  |  O(log n)").arg(us));
}

void MainWindow::onPercentile() {
    if (!dataLoaded) return;
    double p = spinPercentile->value();
    auto t1 = std::chrono::high_resolution_clock::now();
    double perc = db.percentile(p);
    auto t2 = std::chrono::high_resolution_clock::now();
    long long us = std::chrono::duration_cast<std::chrono::microseconds>(t2-t1).count();
    queryResult->setText(QString("Percentil %1: %2").arg(p).arg(perc, 0, 'f', 3));
    lblQueryTime->setText(QString("RBT: %1 µs  |  O(log n)").arg(us));
}

void MainWindow::onInsert() {}
void MainWindow::onDelete() {}

void MainWindow::onExperiment() {
    if (!dataLoaded) { experimentResult->setText("Carga los datos primero."); return; }

    QString report = "═══════════════════════════════════════════════════\n";
    report += "  EXPERIMENTOS: RBT vs Escaneo Lineal\n";
    report += "═══════════════════════════════════════════════════\n\n";

    std::vector<std::pair<double,double>> ranges = {{3.0,3.5},{2.0,4.0},{0.5,5.0}};
    std::vector<QString> labels = {"Pequeño (3.0-3.5)","Mediano (2.0-4.0)","Grande (0.5-5.0)"};

    for (int i = 0; i < 3; i++) {
        double l = ranges[i].first, r = ranges[i].second;
        report += QString("── Experimento %1: %2 ──\n").arg(i+1).arg(labels[i]);

        // RBT
        long long rbtTotal = 0;
        for (int rep = 0; rep < 5; rep++) {
            auto t1 = std::chrono::high_resolution_clock::now();
            db.findBetween(l, r);
            auto t2 = std::chrono::high_resolution_clock::now();
            rbtTotal += std::chrono::duration_cast<std::chrono::microseconds>(t2-t1).count();
        }

        // Lineal
        long long linTotal = 0;
        for (int rep = 0; rep < 5; rep++) {
            auto t1 = std::chrono::high_resolution_clock::now();
            db.linearScan(l, r);
            auto t2 = std::chrono::high_resolution_clock::now();
            linTotal += std::chrono::duration_cast<std::chrono::microseconds>(t2-t1).count();
        }

        int count = db.countBetween(l, r);
        report += QString("  Resultados encontrados : %1\n").arg(count);
        report += QString("  RBT promedio           : %1 µs\n").arg(rbtTotal/5);
        report += QString("  Escaneo lineal promedio: %1 µs\n").arg(linTotal/5);
        double speedup = (double)linTotal / std::max((long long)1, rbtTotal);
                report += QString("  Speedup RBT            : %1x\n\n").arg(speedup, 0, 'f', 2);
    }

    report += "═══════════════════════════════════════════════════\n";
    report += "Complejidad RBT    : O(log n + k)\n";
    report += "Complejidad lineal : O(n)\n";
    experimentResult->setText(report);
}

void MainWindow::showResult(const std::vector<Record>& records, const QString& op,
                             long long rbtUs, long long linearUs, int nodesVisited) {
    QString text = QString("── %1 ── %2 resultados\n\n").arg(op).arg(records.size());
    int shown = std::min((int)records.size(), 20);
    for (int i = 0; i < shown; i++) text += recordToString(records[i]) + "\n";
    if ((int)records.size() > 20) text += QString("... y %1 más\n").arg(records.size()-20);

    text += QString("\n── Comparación ──\n");
    text += QString("RBT         : %1 µs  |  nodos visitados: %2\n").arg(rbtUs).arg(nodesVisited);
    if (linearUs > 0)
        text += QString("Escaneo lin.: %1 µs  |  registros revisados: %2\n").arg(linearUs).arg(db.size());

    queryResult->setText(text);
    lblQueryTime->setText(QString("RBT: %1 µs  vs  Lineal: %2 µs").arg(rbtUs).arg(linearUs));
}

QString MainWindow::recordToString(const Record& r) {
    return QString("[%1] %2 | %3 | ★ %4 (%5 ratings)")
        .arg(r.movieId)
        .arg(QString::fromStdString(r.title))
        .arg(QString::fromStdString(r.genres))
        .arg(r.avgRating, 0, 'f', 3)
        .arg(r.ratingCount);
}


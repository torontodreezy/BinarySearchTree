#ifndef LAB1_BINARY_SEARCH_TREE_UI_H
#define LAB1_BINARY_SEARCH_TREE_UI_H

#include "BinarySearchTree.h"
#include <QtWidgets>
#include <algorithm>
#include <stdexcept>

namespace bst_ui {
using Tree = BinarySearchTree<int, std::string>;

class TreeView : public QGraphicsView {
    QGraphicsScene* canvas = new QGraphicsScene(this);
    QHash<int, QGraphicsEllipseItem*> circles;
    QGraphicsEllipseItem* selected = nullptr;
    bool autoFit = true;

    void addNode(int key, const std::string& value, QPointF position) {
        auto* circle = canvas->addEllipse(-32, -32, 64, 64, QPen(QColor("#619fff"), 2),
                                          QColor("#20395e"));
        circle->setPos(position);
        circles.insert(key, circle);

        QString number = QString::number(key);
        QString text = QString::fromStdString(value);
        circle->setToolTip(Qt::convertFromPlainText(number + "  ·  " + text));
        QFont font = this->font();
        font.setBold(true);
        font.setPixelSize(20);
        while (QFontMetrics(font).horizontalAdvance(number) > 56 && font.pixelSize() > 8) {
            font.setPixelSize(font.pixelSize() - 1);
        }
        auto* label = new QGraphicsSimpleTextItem(number, circle);
        label->setFont(font);
        label->setBrush(Qt::white);
        label->setPos(-label->boundingRect().center());

        font.setBold(false);
        font.setPixelSize(13);
        QString shortText = QFontMetrics(font).elidedText(text.simplified(), Qt::ElideRight, 58);
        auto* caption = new QGraphicsSimpleTextItem(shortText, circle);
        caption->setFont(font);
        caption->setBrush(QColor("#bccce3"));
        caption->setPos(-caption->boundingRect().width() / 2, 38);
        caption->setToolTip(circle->toolTip());
    }

    void resizeEvent(QResizeEvent* event) override {
        QGraphicsView::resizeEvent(event);
        if (autoFit) {
            fitTree();
        }
    }

    void wheelEvent(QWheelEvent* event) override {
        if (event->angleDelta().y() > 0) {
            zoom(1.16);
        } else if (event->angleDelta().y() < 0) {
            zoom(1 / 1.16);
        }
        event->accept();
    }

    void drawBackground(QPainter* painter, const QRectF& rect) override {
        painter->fillRect(rect, QColor("#111823"));
        painter->save();
        painter->resetTransform();
        painter->setPen(QColor("#273344"));
        for (int x = 14; x < viewport()->width(); x += 24) {
            for (int y = 14; y < viewport()->height(); y += 24) {
                painter->drawPoint(x, y);
            }
        }
        painter->restore();
    }

public:
    TreeView() {
        setScene(canvas);
        setRenderHint(QPainter::Antialiasing);
        setDragMode(ScrollHandDrag);
        setTransformationAnchor(AnchorUnderMouse);
        setMinimumHeight(190);
        setFrameShape(QFrame::NoFrame);
    }

    void fitTree() {
        autoFit = true;
        resetTransform();
        fitInView(sceneRect(), Qt::KeepAspectRatio);
        if (transform().m11() > 1.25) {
            resetTransform();
            scale(1.25, 1.25);
        }
        centerOn(sceneRect().center());
    }

    void zoom(double factor) {
        double next = transform().m11() * factor;
        if (next <= 5 && (factor > 1 || next >= 0.01)) {
            autoFit = false;
            scale(factor, factor);
        }
    }

    void highlight(int key, bool found) {
        clearHighlight();
        selected = circles.value(key);
        if (!selected) {
            return;
        }
        if (found) {
            selected->setBrush(QColor("#096949"));
            selected->setPen(QPen(QColor("#52e8a4"), 3));
        } else {
            selected->setBrush(QColor("#2563eb"));
            selected->setPen(QPen(QColor("#afd6ff"), 3));
        }
        ensureVisible(selected, 18, 30);
    }

    void clearHighlight() {
        if (selected) {
            selected->setBrush(QColor("#20395e"));
            selected->setPen(QPen(QColor("#619fff"), 2));
            selected = nullptr;
        }
    }

    int drawTree(const Tree& tree) {
        selected = nullptr;
        circles.clear();
        canvas->clear();
        int height = 0;
        if (tree.empty()) {
            auto* message = canvas->addSimpleText("Дерево пустое");
            message->setBrush(QColor("#9daec6"));
        }

        // Симметричный обход даёт каждому ключу отдельную колонку.
        QHash<int, int> columns;
        tree.traverse("LKR", [&](int key, const std::string&) {
            columns.insert(key, columns.size());
        });

        // В прямом обходе левый потомок идёт сразу за родителем.
        // Для правого поднимаемся до последнего меньшего предка.
        QList<int> path;
        QHash<int, QPointF> positions;
        tree.traverse("KLR", [&](int key, const std::string& value) {
            QPointF point(columns.value(key) * 100.0, 0);
            if (!path.isEmpty()) {
                int parent = path.last();
                while (!path.isEmpty() && path.last() < key) {
                    parent = path.takeLast();
                }
                QPointF start = positions.value(parent);
                point.setY(start.y() + 124);
                auto* edge = canvas->addLine(QLineF(start, point),
                                             QPen(QColor("#526e94"), 2));
                edge->setZValue(-1);
            }
            height = std::max(height, int(point.y() / 124) + 1);
            path.append(key);
            positions.insert(key, point);
            addNode(key, value, point);
        });
        setSceneRect(canvas->itemsBoundingRect().adjusted(-30, -24, 30, 24));
        fitTree();
        return height;
    }
};
} // namespace bst_ui

class BinarySearchTreeUI : public QWidget {
    using Tree = bst_ui::Tree;
    Tree tree;
    bst_ui::TreeView* view = new bst_ui::TreeView;
    QLineEdit* keyInput = new QLineEdit;
    QLineEdit* valueInput = new QLineEdit;
    QComboBox* order = new QComboBox;
    QComboBox* mapChoice = new QComboBox;
    QComboBox* whereChoice = new QComboBox;
    QComboBox* reduceChoice = new QComboBox;
    QLineEdit* sequence = new QLineEdit;
    QLabel* stats = new QLabel;
    QLabel* status = new QLabel;
    QPlainTextEdit* journal = new QPlainTextEdit;
    QTimer timer;
    QList<int> keys;
    int index = 0;

    static QLabel* heading(const QString& text) {
        auto* label = new QLabel(text);
        label->setObjectName("heading");
        return label;
    }

    void report(const QString& message, bool error = false) {
        QString text = message;
        if (error) {
            text.prepend("Ошибка · ");
            status->setStyleSheet("color: #ff939d");
        } else {
            status->setStyleSheet("color: #b6d6ff");
        }
        status->setText(text);
        status->setToolTip(text);
        journal->appendPlainText(QTime::currentTime().toString("HH:mm:ss  ") + text);
    }

    void run(const std::function<void()>& operation) {
        try {
            operation();
        } catch (const std::exception& error) {
            timer.stop();
            report(QString::fromUtf8(error.what()), true);
        }
    }

    QPushButton* button(const QString& title, const std::function<void()>& action) {
        auto* result = new QPushButton(title);
        result->setCursor(Qt::PointingHandCursor);
        connect(result, &QPushButton::clicked, this, [this, action] { run(action); });
        return result;
    }

    int readKey() const {
        bool ok = false;
        int key = keyInput->text().trimmed().toInt(&ok);
        if (!ok) {
            throw std::invalid_argument("Введите целый ключ в диапазоне int.");
        }
        return key;
    }

    void resetWalk() {
        timer.stop();
        keys.clear();
        index = 0;
        sequence->clear();
        view->clearHighlight();
    }

    void refresh(const QString& message) {
        resetWalk();
        int height = view->drawTree(tree);
        stats->setText(QString("Узлов  %1     •     Высота  %2").arg(tree.size()).arg(height));
        report(message);
    }

    void insertNode() {
        int key = readKey();
        if (valueInput->text().trimmed().isEmpty()) {
            throw std::invalid_argument("Введите значение.");
        }
        if (!tree.insert(key, valueInput->text().toStdString())) {
            throw std::invalid_argument("Такой ключ уже есть.");
        }
        refresh(QString("Добавлен ключ %1").arg(key));
    }

    void eraseNode() {
        int key = readKey();
        if (!tree.erase(key)) {
            throw std::invalid_argument("Ключ не найден.");
        }
        refresh(QString("Удалён ключ %1").arg(key));
    }

    void search(bool onlyPresence) {
        int key = readKey();
        resetWalk();
        if (onlyPresence) {
            if (tree.contains(key)) {
                view->highlight(key, true);
                report(QString("Ключ %1 есть в дереве").arg(key));
            } else {
                report(QString("Ключ %1 отсутствует").arg(key));
            }
            return;
        }
        const auto* value = tree.find(key);
        if (!value) {
            report(QString("Ключ %1 не найден").arg(key));
            return;
        }
        view->highlight(key, true);
        valueInput->setText(QString::fromStdString(*value));
        report(QString("Найден узел %1 · %2").arg(key).arg(valueInput->text()));
    }

    void demo() {
        Tree sample;
        for (int key : {8, 4, 12, 2, 6, 10, 14}) {
            sample.insert(key, QString("Узел %1").arg(key).toStdString());
        }
        tree = std::move(sample);
        refresh("Загружен демонстрационный пример");
    }

    void preview(const Tree& result, const QString& title) {
        timer.stop();
        auto* dialog = new QDialog(this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle(title);
        dialog->resize(760, 520);
        auto* layout = new QVBoxLayout(dialog);
        auto* picture = new bst_ui::TreeView;
        layout->addWidget(heading(title));
        layout->addWidget(picture);
        int height = picture->drawTree(result);
        QString details = QString("Узлов  %1     •     Высота  %2").arg(result.size()).arg(height);
        layout->addWidget(new QLabel(details));
        dialog->show();
        report(title + " · " + details);
    }

    void subtree() {
        int key = readKey();
        if (!tree.contains(key)) {
            throw std::invalid_argument("Нет узла с таким ключом.");
        }
        preview(tree.extractSubtree(key), QString("Поддерево с корнем %1").arg(key));
    }

    void applyMap() {
        auto result = tree.map([this](const std::string& value) {
            QString text = QString::fromStdString(value);
            switch (mapChoice->currentIndex()) {
            case 0: return text.toUpper().toStdString();
            case 1: return text.toLower().toStdString();
            default: return std::to_string(text.size());
            }
        });
        preview(result, "Map · " + mapChoice->currentText());
    }

    void applyWhere() {
        auto result = tree.where([this](int key, const std::string&) {
            switch (whereChoice->currentIndex()) {
            case 0: return key % 2 == 0;
            case 1: return key % 2 != 0;
            default: return key > 0;
            }
        });
        preview(result, "Where · " + whereChoice->currentText());
    }

    void applyReduce() {
        auto result = tree.reduce(qint64{0}, [this](qint64 total, int key, const std::string& value) {
            switch (reduceChoice->currentIndex()) {
            case 0: return total + key;
            case 1: return total + QString::fromStdString(value).size();
            default: return total + int(key % 2 == 0);
            }
        });
        report(QString("Reduce · %1 = %2").arg(reduceChoice->currentText()).arg(result));
    }

    std::string selectedOrder() const {
        return order->currentData().toString().toStdString();
    }

    void requireNodes() const {
        if (tree.empty()) {
            throw std::invalid_argument("Дерево пустое.");
        }
    }

    void prepareWalk() {
        resetWalk();
        requireNodes();
        // traverse использует итераторы дерева. Между тактами храним только ключи.
        tree.traverse(selectedOrder(), [this](int key, const std::string&) {
            keys.append(key);
        });
    }

    void showKeys(const QList<int>& numbers) {
        QStringList parts;
        for (int key : numbers) {
            parts.append(QString::number(key));
        }
        sequence->setText(parts.join(" → "));
        sequence->setCursorPosition(0);
    }

    void fullWalk() {
        prepareWalk();
        showKeys(keys);
        report(order->currentText() + " · " + sequence->text());
        keys.clear();
    }

    void step() {
        if (index >= keys.size()) {
            prepareWalk();
        }
        int key = keys.at(index);
        sequence->end(false);
        if (index > 0) {
            sequence->insert(" → ");
        }
        sequence->insert(QString::number(key));
        view->highlight(key, false);
        ++index;
        if (index == keys.size()) {
            timer.stop();
            report("Обход завершён · " + sequence->text());
        } else {
            report(QString("Шаг %1 из %2 · ключ %3").arg(index).arg(keys.size()).arg(key));
        }
    }

    void animate() {
        if (timer.isActive()) {
            return;
        }
        step();
        if (index < keys.size()) {
            timer.start(700);
        }
    }

    void showThread() {
        resetWalk();
        requireNodes();
        QList<int> threaded;
        tree.traverseThread([&](int key, const std::string&) {
            threaded.append(key);
        });
        if (threaded.isEmpty()) {
            throw std::invalid_argument("Сначала выполните прошивку.");
        }
        showKeys(threaded);
        report("Прошивка · " + sequence->text());
    }

    void saveTree() {
        timer.stop();
        QString path = QFileDialog::getSaveFileName(this, "Сохранить дерево", "tree.bst",
                                                     "Дерево (*.bst);;Все файлы (*)");
        if (path.isEmpty()) {
            return;
        }
        QByteArray data = QByteArray::fromStdString(tree.serialize());
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
            throw std::runtime_error("Не удалось сохранить файл.");
        }
        report("Дерево сохранено · " + path);
    }

    void loadTree() {
        timer.stop();
        QString path = QFileDialog::getOpenFileName(this, "Загрузить дерево", {},
                                                     "Дерево (*.bst);;Все файлы (*)");
        if (path.isEmpty()) {
            return;
        }
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            throw std::runtime_error("Не удалось открыть файл.");
        }
        QByteArray data = file.readAll();
        if (file.error() != QFileDevice::NoError) {
            throw std::runtime_error("Ошибка чтения файла.");
        }
        tree.deserialize(data.toStdString());
        refresh("Дерево загружено · " + path);
    }

    QScrollArea* controls() {
        auto* area = new QScrollArea;
        area->setWidgetResizable(true);
        area->setFrameShape(QFrame::NoFrame);
        auto* panel = new QFrame;
        panel->setObjectName("panel");
        auto* layout = new QVBoxLayout(panel);
        layout->setContentsMargins(16, 18, 16, 18);
        layout->setSpacing(9);
        layout->addWidget(heading("Управление деревом"));
        auto* fields = new QHBoxLayout;
        keyInput->setPlaceholderText("Ключ");
        valueInput->setPlaceholderText("Значение");
        fields->addWidget(keyInput, 2);
        fields->addWidget(valueInput, 3);
        layout->addLayout(fields);
        auto* add = button("Добавить элемент", [this] { insertNode(); });
        add->setObjectName("primary");
        connect(valueInput, &QLineEdit::returnPressed, add, &QPushButton::click);
        layout->addWidget(add);
        layout->addWidget(button("Удалить элемент", [this] { eraseNode(); }));
        layout->addWidget(button("Найти элемент", [this] { search(false); }));
        layout->addWidget(button("Проверить наличие", [this] { search(true); }));
        layout->addWidget(button("Извлечь поддерево", [this] { subtree(); }));
        layout->addWidget(button("Копировать дерево", [this] {
            preview(tree.Clone(), "Копия дерева");
        }));
        layout->addWidget(button("Очистить дерево", [this] {
            tree.clear();
            refresh("Дерево очищено");
        }));
        auto* fill = button("Заполнить демонстрационными данными", [this] { demo(); });
        fill->setObjectName("demo");
        layout->addWidget(fill);
        layout->addSpacing(12);
        layout->addWidget(heading("Функциональные операции"));
        mapChoice->addItems({"Верхний регистр", "Нижний регистр", "Длина значения"});
        whereChoice->addItems({"Чётные ключи", "Нечётные ключи", "Положительные ключи"});
        reduceChoice->addItems({"Сумма ключей", "Сумма длин", "Число чётных ключей"});
        auto* functions = new QGridLayout;
        functions->addWidget(mapChoice, 0, 0);
        functions->addWidget(whereChoice, 1, 0);
        functions->addWidget(reduceChoice, 2, 0);
        functions->addWidget(button("Map", [this] { applyMap(); }), 0, 1);
        functions->addWidget(button("Where", [this] { applyWhere(); }), 1, 1);
        functions->addWidget(button("Reduce", [this] { applyReduce(); }), 2, 1);
        functions->setColumnStretch(0, 1);
        layout->addLayout(functions);
        layout->addStretch();
        area->setWidget(panel);
        area->setFixedWidth(panel->minimumSizeHint().width() + 18);
        return area;
    }

    QFrame* visualization() {
        auto* panel = new QFrame;
        panel->setObjectName("panel");
        auto* layout = new QVBoxLayout(panel);
        auto* bar = new QHBoxLayout;
        bar->addWidget(heading("Бинарное дерево поиска"));
        bar->addStretch();
        bar->addWidget(button("−", [this] { view->zoom(1 / 1.2); }));
        bar->addWidget(button("+", [this] { view->zoom(1.2); }));
        bar->addWidget(button("Вписать", [this] { view->fitTree(); }));
        layout->addLayout(bar);
        layout->addWidget(view, 1);
        return panel;
    }

    QFrame* walkPanel() {
        auto* panel = new QFrame;
        panel->setObjectName("panel");
        auto* layout = new QVBoxLayout(panel);
        auto* selection = new QHBoxLayout;
        selection->addWidget(heading("Порядок обхода"));
        order->addItem("Preorder — прямой обход (КЛП)", "KLR");
        order->addItem("ReversePreorder — зеркальный прямой обход (КПЛ)", "KRL");
        order->addItem("Inorder — симметричный обход (ЛКП)", "LKR");
        order->addItem("ReverseInorder — обратный симметричный обход (ПКЛ)", "RKL");
        order->addItem("Postorder — обратный обход (ЛПК)", "LRK");
        order->addItem("ReversePostorder — зеркальный обратный обход (ПЛК)", "RLK");
        connect(order, &QComboBox::currentIndexChanged, this, [this] {
            resetWalk();
            report("Выбран " + order->currentText());
        });
        selection->addWidget(order, 1);
        layout->addLayout(selection);

        auto* actions = new QGridLayout;
        auto* start = button("Выполнить обход", [this] { fullWalk(); });
        start->setObjectName("primary");
        actions->addWidget(start, 0, 0);
        actions->addWidget(button("Следующий узел", [this] {
            timer.stop();
            step();
        }), 0, 1);
        actions->addWidget(button("Запустить анимацию", [this] { animate(); }), 0, 2);
        actions->addWidget(button("Остановить анимацию", [this] {
            timer.stop();
            report("Анимация остановлена");
        }), 0, 3);
        layout->addLayout(actions);
        sequence->setReadOnly(true);
        sequence->setPlaceholderText("Последовательность ключей");
        sequence->setObjectName("sequence");
        sequence->setMaxLength(std::numeric_limits<int>::max());
        layout->addWidget(sequence);

        auto* extra = new QHBoxLayout;
        extra->addWidget(button("Прошить дерево", [this] {
            requireNodes();
            resetWalk();
            tree.thread(selectedOrder());
            report("Дерево прошито · " + order->currentText());
        }));
        extra->addWidget(button("Показать прошивку", [this] { showThread(); }));
        extra->addSpacing(12);
        extra->addWidget(button("Сохранить дерево", [this] { saveTree(); }));
        extra->addWidget(button("Загрузить дерево", [this] { loadTree(); }));
        layout->addLayout(extra);
        return panel;
    }

    QFrame* bottomPanel() {
        auto* panel = new QFrame;
        panel->setObjectName("panel");
        auto* layout = new QVBoxLayout(panel);
        auto* row = new QHBoxLayout;
        row->addWidget(heading("Журнал операций"));
        row->addStretch();
        row->addWidget(stats);
        layout->addLayout(row);
        journal->setReadOnly(true);
        journal->setMaximumBlockCount(300);
        journal->setFixedHeight(68);
        layout->addWidget(journal);
        status->setTextFormat(Qt::PlainText);
        status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        layout->addWidget(status);
        return panel;
    }

    void applyTheme() {
        setStyleSheet(R"(
            QWidget { color: #e4ecfa; background: #10141c; font-size: 13px; }
            QFrame#panel, QDialog { background: #1a212d; border-radius: 14px; }
            QLabel { background: transparent; color: #a9bad3; }
            QLabel#heading { font-size: 16px; font-weight: 600; color: #f0f5ff; padding: 3px; }
            QPushButton, QComboBox, QLineEdit, QPlainTextEdit {
                background: #252f40; border: 1px solid #35435a;
                border-radius: 8px; padding: 7px 10px; min-height: 18px;
                selection-background-color: #2563eb;
            }
            QPushButton:hover, QComboBox:hover { background: #30425e; border-color: #5584c2; }
            QPushButton#primary { background: #2968da; border-color: #397ff2; color: white; }
            QPushButton#primary:hover { background: #377df3; }
            QPushButton#demo { color: #99c5ff; font-size: 12px; }
            QPushButton:pressed, QPushButton#primary:pressed { background: #194993; }
            QLineEdit, QPlainTextEdit { background: #111823; color: #c9d6e8; }
            QLineEdit:focus, QComboBox:focus { border-color: #579eff; }
            QLineEdit#sequence { color: #8ebeff; font-weight: 600; }
            QComboBox QAbstractItemView { background: #252f40; selection-background-color: #2968da; }
            QScrollBar { background: #151c26; border: none; }
            QScrollBar::handle { background: #455773; border-radius: 5px; min-height: 20px; min-width: 20px; }
            QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
        )");
    }

public:
    BinarySearchTreeUI() {
        setWindowTitle("Binary Search Tree — Лабораторная работа №1");
        applyTheme();
        auto* layout = new QHBoxLayout(this);
        layout->setContentsMargins(14, 14, 14, 14);
        layout->setSpacing(12);
        layout->addWidget(controls());
        auto* right = new QVBoxLayout;
        right->setSpacing(10);
        right->addWidget(visualization(), 1);
        right->addWidget(walkPanel());
        right->addWidget(bottomPanel());
        layout->addLayout(right, 1);
        connect(&timer, &QTimer::timeout, this, [this] {
            run([this] { step(); });
        });
        resize(1240, 850);
        refresh("Готово к работе");
    }
};

#endif

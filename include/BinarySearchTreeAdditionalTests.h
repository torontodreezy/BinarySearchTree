#ifndef LAB1_BINARY_SEARCH_TREE_ADDITIONAL_TESTS_H
#define LAB1_BINARY_SEARCH_TREE_ADDITIONAL_TESTS_H

// Использует Runner и вспомогательные функции из BinarySearchTreeTests.h.
namespace bst_tests {

template <typename Tree, typename Key>
const auto& valueAt(const Tree& tree, const Key& key) {
    const auto* value = tree.find(key);
    if (!value) throw std::runtime_error("Не найден ключ " + show(key));
    return *value;
}

template <typename Tree>
std::string keyOrder(const Tree& tree, const std::string& order = "KLR") {
    std::string result;
    tree.traverse(order, [&](const auto& key, const auto&) { result += show(key) + ","; });
    return result;
}

template <typename Tree>
std::string threadOrder(const Tree& tree) {
    std::string result;
    std::size_t count = 0;
    tree.traverseThread([&](const auto& key, const auto&) {
        if (++count > tree.size()) throw std::runtime_error("Цикл в прошивке");
        result += show(key) + ",";
    });
    return result;
}

template <typename Iterator>
void expectIteratorOrder(Iterator begin, Iterator end, const std::vector<int>& expected) {
    Iterator assigned;
    expect(assigned == end, true, "Начальная позиция по умолчанию");
    assigned = begin;
    auto current = begin;
    for (int key : expected) {
        expect(current != end, true, "Итератор дошёл до конца слишком рано");
        const auto [actualKey, value] = *current;
        expect(actualKey, key, "Ключ при разыменовании");
        expect(value, key, "Значение при разыменовании");

        auto copy = current;
        const auto previous = current++;
        expect(previous == copy, true, "Постфиксный инкремент вернул прежнюю позицию");
        expect((*copy).first, key, "Копия сохранила позицию");
        expect(current != copy, true, "Разные позиции итераторов");
        expect(&(++copy) == &copy, true, "Префиксный инкремент вернул ссылку");
        expect(current == copy, true, "Префиксный и постфиксный переход совпадают");
    }
    expect(current == end, true, "После последнего узла достигнут конец");
    expect(current++ == end, true, "Постфиксный шаг в конце");
    expect(++current == end, true, "Префиксный шаг в конце");

    for (int key : expected) {
        expect(assigned != end, true, "Присвоенный итератор завершил обход раньше времени");
        expect((*assigned).first, key, "Независимый повторный проход");
        ++assigned;
    }
    expect(assigned == end, true, "Конец повторного прохода");
}

struct IteratorOrders {
    std::vector<int> preorder, reversePreorder, inorder, postorder, reverseInorder, reversePostorder;
};

inline void expectIteratorOrders(BinarySearchTree<int, int>& tree, const IteratorOrders& expected) {
    const auto check = [&](const char* order, auto begin, auto end, const std::vector<int>& keys) {
        try {
            expectIteratorOrder(begin, end, keys);
            auto checkAction = [&](auto visit) {
                std::size_t index = 0;
                visit([&](int key, int value) {
                    expect(index < keys.size(), true, "Обход посетил лишний узел");
                    expect(key, keys[index], "Ключ при обходе");
                    expect(value, keys[index], "Значение при обходе");
                    ++index;
                });
                expect(index, keys.size(), "Число посещённых узлов");
            };
            checkAction([&](auto action) { tree.traverse(order, action); });
            tree.thread(order);
            checkAction([&](auto action) { tree.traverseThread(action); });
        } catch (const std::exception& error) {
            throw std::runtime_error(std::string(order) + ": " + error.what());
        }
    };
    check("KLR", tree.beginPreorder(), tree.endPreorder(), expected.preorder);
    check("KRL", tree.beginReversePreorder(), tree.endReversePreorder(), expected.reversePreorder);
    check("LKR", tree.beginInorder(), tree.endInorder(), expected.inorder);
    check("LRK", tree.beginPostorder(), tree.endPostorder(), expected.postorder);
    check("RKL", tree.beginReverseInorder(), tree.endReverseInorder(), expected.reverseInorder);
    check("RLK", tree.beginReversePostorder(), tree.endReversePostorder(), expected.reversePostorder);
}

inline void runIteratorTests(Runner& tests) {
    tests.run("Шесть итераторов, обходов и прошивок на сбалансированном дереве", "begin/end, traverse, thread", [] {
        auto tree = makeTree({8, 4, 12, 2, 6, 10, 14});
        expectIteratorOrders(tree, {
            {8, 4, 2, 6, 12, 10, 14},
            {8, 12, 14, 10, 4, 6, 2},
            {2, 4, 6, 8, 10, 12, 14},
            {2, 6, 4, 10, 14, 12, 8},
            {14, 12, 10, 8, 6, 4, 2},
            {14, 10, 12, 6, 2, 4, 8},
        });
    });
    tests.run("Итераторы на пустом, одиночном и вырожденном дереве", "begin/end", [] {
        BinarySearchTree<int, int> empty;
        expectIteratorOrders(empty, {});
        auto single = makeTree({7});
        expectIteratorOrders(single, {{7}, {7}, {7}, {7}, {7}, {7}});

        const std::vector<int> ascending{1, 2, 3, 4, 5}, descending{5, 4, 3, 2, 1};
        auto rightChain = makeTree(ascending);
        expectIteratorOrders(rightChain, {ascending, ascending, ascending, descending, descending, descending});
        auto leftChain = makeTree(descending);
        expectIteratorOrders(leftChain, {descending, descending, ascending, ascending, descending, ascending});
        const std::vector<int> zigzag{1, 5, 2, 4, 3}, leafToRoot{3, 4, 2, 5, 1};
        auto alternatingChain = makeTree(zigzag);
        expectIteratorOrders(alternatingChain, {zigzag, zigzag, ascending, leafToRoot, descending, leafToRoot});
    });
    tests.run("Итератор на сохранённый узел", "insert, erase, move", [] {
        auto tree = makeTree({4, 2, 8, 6});
        auto successor = tree.beginInorder();
        ++successor;
        ++successor;
        expect((*successor).first, 6, "Преемник корня");
        tree.insert(7, 7);
        tree.erase(4);
        auto moved = std::move(tree);
        auto position = moved.beginInorder();
        ++position;
        expect(successor == position, true, "Позиция преемника после перемещения");
        expectIteratorOrder(successor, moved.endInorder(), {6, 7, 8});
    });
    tests.run("Одновременный обход несколькими итераторами", "operator++, operator==", [] {
        const auto tree = makeTree({4, 2, 6, 1, 3, 5, 7});
        auto preorder = tree.beginPreorder();
        auto inorder = tree.beginInorder();
        auto reversePostorder = tree.beginReversePostorder();
        ++preorder;
        expect((*inorder).first, 1, "Позиция ЛКП после шага КЛП");
        ++inorder;
        expect((*reversePostorder).first, 7, "Позиция ПЛК после шага ЛКП");
        ++reversePostorder;
        expect((*reversePostorder).first, 5, "Следующий узел ПЛК");
        expect((*preorder).first, 2, "Позиция КЛП после шагов других итераторов");
        expect((*inorder).first, 2, "Позиция ЛКП после шага ПЛК");
    });
    tests.run("Итератор возвращает ссылки на пользовательские ключ и значение", "operator*, Compare", [] {
        struct Key { int rank; };
        struct Value { std::string name; };
        struct Compare {
            bool operator()(const Key& a, const Key& b) const { return a.rank > b.rank; }
        };
        BinarySearchTree<Key, Value, Compare> tree;
        tree.insert({2}, {"два"});
        tree.insert({1}, {"один"});
        tree.insert({3}, {"три"});
        expect(tree.insert({3}, {"дубликат"}), false, "Эквивалентность ключей по компаратору");

        const auto& source = tree;
        auto iterator = source.beginInorder();
        const auto entry = *iterator;
        static_assert(std::is_same_v<decltype(entry.first), const Key&>);
        static_assert(std::is_same_v<decltype(entry.second), const Value&>);
        expect(entry.first.rank, 3, "Первый ключ при обратном компараторе");
        expect(&entry.second == source.find({3}), true, "Ссылка на исходное значение");
        expect(entry.second.name, std::string("три"), "Значение ключа");
        expect((*++iterator).first.rank, 2, "Следующий ключ");
    });
    tests.run("Итераторы на глубоких копиях и перемещённых деревьях", "Clone, copy, move", [] {
        const auto original = makeTree({8, 4, 12, 2, 6, 10, 14});
        auto cloned = original.Clone();
        auto copied = original;
        auto assigned = makeTree({99});
        assigned = original;
        for (auto* copy : {&cloned, &copied, &assigned}) {
            expect(copy->find(6) != original.find(6), true, "У копии свой узел");
            expect(copy->erase(2), true, "Изменение копии");
            expectIteratorOrder(copy->beginPostorder(), copy->endPostorder(), {6, 4, 10, 14, 12, 8});
        }
        expectIteratorOrder(original.beginInorder(), original.endInorder(), {2, 4, 6, 8, 10, 12, 14});

        auto moved = std::move(cloned);
        auto moveAssigned = makeTree({99});
        moveAssigned = std::move(moved);
        expect(cloned.beginPreorder() == cloned.endPreorder(), true, "Источник конструктора перемещения пуст");
        expect(moved.beginPreorder() == moved.endPreorder(), true, "Источник присваивания перемещением пуст");
        expectIteratorOrder(moveAssigned.beginPostorder(), moveAssigned.endPostorder(), {6, 4, 10, 14, 12, 8});
    });
    tests.run("Пустые функции обхода и преобразования", "traverse, traverseThread, map, where, reduce", [] {
        auto tree = makeTree({1});
        tree.thread();
        using Action = void (*)(const int&, const int&);
        const Action noAction = nullptr;
        const std::function<void(const int&, const int&)> emptyAction;
        expectInvalid([&] { tree.traverse("LKR", noAction); });
        expectInvalid([&] { tree.traverse(emptyAction); });
        expectInvalid([&] { tree.traverseThread(noAction); });
        expectInvalid([&] { tree.traverseThread(emptyAction); });
        expectInvalid([&] { tree.map(std::function<int(const int&)>{}); });
        expectInvalid([&] { tree.where(static_cast<bool (*)(const int&, const int&)>(nullptr)); });
        expectInvalid([&] { tree.reduce(0, std::function<int(int&, const int&, const int&)>{}); });
    });
}

inline void runAdditionalTests(Runner& tests) {
    tests.run("Вставка, find и неизменность значения дубликата", "insert, find", [] {
        BinarySearchTree<int, std::string> tree;
        expect(tree.find(4) == nullptr, true, "Поиск в пустом дереве");
        expect(tree.insert(4, "четыре"), true, "Первая вставка");
        tree.insert(2, "два"); tree.insert(6, "шесть");
        expect(tree.insert(4, "другое"), false, "Дубликат");
        expect(valueAt(tree, 4), std::string("четыре"), "Значение дубликата");
        const auto& constTree = tree;
        expect(valueAt(constTree, 2), std::string("два"), "Константный поиск");
        expect(constTree.find(5) == nullptr, true, "Отсутствующий ключ");
        *tree.find(6) = "изменено";
        expect(valueAt(constTree, 6), std::string("изменено"), "Изменение значения");
        expect(tree.size(), std::size_t(3), "Размер");
    });
    tests.run("Возрастающая и убывающая вставка", "insert, traverse", [] {
        auto ascending = makeTree({1, 2, 3, 4});
        auto descending = makeTree({4, 3, 2, 1});
        expect(keyOrder(ascending), std::string("1,2,3,4,"), "Возрастание");
        expect(keyOrder(descending), std::string("4,3,2,1,"), "Убывание");
        expect(keyOrder(descending, "LKR"), std::string("1,2,3,4,"), "Порядок ключей");
    });
    tests.run("Удаление: корень с двумя детьми и глубоким преемником", "erase", [] {
        BinarySearchTree<int, std::string> tree;
        for (int k : {8, 3, 14, 10, 12, 20}) tree.insert(k, "v" + show(k));
        expect(tree.erase(8), true, "Удаление корня");
        expect(tree.size(), std::size_t(5), "Размер");
        expect(tree.contains(8), false, "Удалённый ключ");
        expect(tree.find(8) == nullptr, true, "Поиск удалённого ключа");
        expect(keyOrder(tree), std::string("10,3,14,12,20,"), "Структура после удаления");
        for (int k : {3, 10, 12, 14, 20}) expect(valueAt(tree, k), "v" + show(k), "Пара ключ–значение");
        expect(tree.erase(14), true, "Удаление после переноса");
        expect(keyOrder(tree), std::string("10,3,20,12,"), "Связи родителя");
        tree.insert(8, "новое");
        expect(valueAt(tree, 8), std::string("новое"), "Повторная вставка");
    });
    tests.run("Удаление листа и узлов с одним потомком", "erase", [] {
        auto tree = makeTree({8, 4, 12, 2, 6, 10, 14, 1, 7});
        expect(tree.erase(10), true, "Лист");
        expect(tree.erase(2), true, "Левый потомок");
        expect(tree.erase(6), true, "Правый потомок");
        expect(tree.size(), std::size_t(6), "Размер");
        expect(keyOrder(tree), std::string("8,4,1,7,12,14,"), "Порядок после удаления");
        for (int k : {1, 4, 7, 8, 12, 14}) expect(valueAt(tree, k), k, "Значение");
        for (int k : {2, 6, 10}) expect(tree.find(k) == nullptr, true, "Удалённый ключ");
    });
    tests.run("Student: поиск и удаление", "find, erase", [] {
        BinarySearchTree<int, Student> students;
        students.insert(42, {"Иванова", 20, 4.5});
        students.insert(15, {"Петров", 19, 3.5});
        students.insert(60, {"Сидоров", 21, 5.0});
        const auto& student = valueAt(students, 42);
        expect(student.surname, std::string("Иванова"), "Фамилия");
        expect(student.age, 20, "Возраст");
        expect(student.averageGrade, 4.5, "Средний балл");
        expect(students.erase(42), true, "Удаление");
        expect(students.find(42) == nullptr, true, "Поиск после удаления");
        expect(valueAt(students, 60).surname, std::string("Сидоров"), "Сохранённая пара");
        expect(students.size(), std::size_t(2), "Размер");
    });
    tests.run("Student: map, where, reduce", "map, where, reduce", [] {
        BinarySearchTree<int, Student> students;
        students.insert(42, {"Иванова", 20, 4.5});
        students.insert(15, {"Петров", 19, 3.5});
        students.insert(60, {"Сидоров", 21, 5.0});
        auto mapped = students.map([](Student s) { ++s.age; s.averageGrade += 0.5; return s; });
        expect(valueAt(mapped, 42).age, 21, "Изменённый возраст");
        expect(valueAt(mapped, 15).averageGrade, 4.0, "Изменённый балл");
        expect(valueAt(students, 42).age, 20, "Исходное значение");
        auto byKey = students.where([](int key, const Student&) { return key < 50; });
        auto byValue = students.where([](int, const Student& s) { return s.averageGrade >= 4.5; });
        auto byBoth = students.where([](int key, const Student& s) { return key > 20 && s.averageGrade < 5.0; });
        expect(keyOrder(byKey), std::string("42,15,"), "Фильтр по ключу");
        expect(keyOrder(byValue), std::string("42,60,"), "Фильтр по значению");
        expect(keyOrder(byBoth), std::string("42,"), "Фильтр по обоим полям");
        expect(students.size(), std::size_t(3), "Исходное дерево");
        auto total = students.reduce(0.0, [](double sum, int, const Student& s) { return sum + s.averageGrade; });
        expect(total, 13.0, "Сумма баллов");
        auto ids = students.reduce(std::string{}, [](std::string text, int key, const Student& s) {
            return text + show(key) + ":" + s.surname + ";";
        });
        expect(ids, std::string("42:Иванова;15:Петров;60:Сидоров;"), "Ключи, значения и порядок");
    });
    tests.run("Строковый ключ и обратный компаратор", "Compare", [] {
        BinarySearchTree<std::string, int, std::greater<std::string>> tree;
        tree.insert("b", 20); tree.insert("a", 10); tree.insert("c", 30);
        expect(keyOrder(tree, "LKR"), std::string("c,b,a,"), "Обратный порядок");
        expect(valueAt(tree, std::string("a")), 10, "Значение");
        expect(tree.erase("b"), true, "Удаление корня");
        expect(valueAt(tree, std::string("c")), 30, "Пара после удаления");
    });
    tests.run("Копирование пустого дерева и самоприсваивание", "copy", [] {
        BinarySearchTree<int, int> empty;
        auto copy = empty.Clone();
        expect(copy.empty(), true, "Clone пустого дерева");
        auto tree = makeTree({4, 2, 6, 1, 3});
        auto original = tree.serialize();
        auto* same = &tree;
        tree = *same;
        expect(tree.serialize(), original, "Самоприсваивание");
        tree = empty;
        expect(tree.empty(), true, "Присваивание пустого дерева");
        expect(copy.empty(), true, "Независимость пустой копии");
    });
    tests.run("Копии сохраняют компаратор и структуру", "Clone, copy", [] {
        BinarySearchTree<int, int, Order> original(Order{true});
        for (int k : {4, 2, 6, 1, 3, 5}) original.insert(k, k * 10);
        auto text = original.serialize();
        auto cloned = original.Clone();
        auto constructed(original);
        BinarySearchTree<int, int, Order> assigned(Order{false});
        assigned.insert(100, 1);
        assigned = original;
        original.clear();
        for (auto* copy : {&cloned, &constructed, &assigned}) {
            expect(copy->serialize(), text, "Структура копии");
            expect(valueAt(*copy, 3), 30, "Значение копии");
            copy->insert(7, 70);
            expect(keyOrder(*copy, "LKR"), std::string("7,6,5,4,3,2,1,"), "Компаратор копии");
        }
    });
    tests.run("Прошивка при копировании, очистке и перемещении", "thread", [] {
        auto tree = makeTree({4, 2, 6});
        tree.thread("LKR");
        auto copy = tree;
        expect(threadOrder(copy), std::string(), "Копия без прошивки");
        expect(threadOrder(tree), std::string("2,4,6,"), "Прошивка оригинала");
        copy.thread();
        expect(threadOrder(copy), std::string("4,2,6,"), "Новая прошивка копии");
        BinarySearchTree<int, int> moved;
        moved = std::move(tree);
        expect(threadOrder(moved), std::string("2,4,6,"), "Прошивка после перемещающего присваивания");
        expect(threadOrder(tree), std::string(), "Перемещённый источник");
        moved.clear();
        expect(threadOrder(moved), std::string(), "Прошивка после clear");
        expect(threadOrder(copy), std::string("4,2,6,"), "Независимая прошивка копии");
        auto one = makeTree({7}); one.thread();
        expect(threadOrder(one), std::string("7,"), "Единственный узел и конец");
        BinarySearchTree<int, int> empty; empty.thread();
        expect(threadOrder(empty), std::string(), "Пустая прошивка");
    });
    tests.run("Освобождение прошитого дерева", "weak_ptr", [] {
        expect(Tracked::alive, 0, "До создания");
        {
            BinarySearchTree<int, Tracked> tree;
            tree.insert(1, Tracked{1}); tree.insert(2, Tracked{2}); tree.thread();
            expect(Tracked::alive, 2, "Пока дерево существует");
        }
        expect(Tracked::alive, 0, "После уничтожения");
    });
    tests.run("Документированный формат пустого и одиночного дерева", "serialize", [] {
        BinarySearchTree<int, int> tree;
        expect(tree.serialize(), std::string("#"), "Пустое дерево");
        tree.insert(1, 2);
        expect(tree.serialize(), std::string("{6:1:11:2}(1:#)[1:#]"), "Один узел");
        BinarySearchTree<int, int> left, right;
        left.insert(2, 20); left.insert(1, 10);
        right.insert(2, 20); right.insert(3, 30);
        expect(left.serialize() != right.serialize(), true, "Различие поддеревьев");
    });
    tests.run("Round-trip и связи родителей", "deserialize", [] {
        BinarySearchTree<int, std::string> original;
        for (int k : {4, 2, 6, 1, 3, 5, 7}) original.insert(k, "v" + show(k));
        BinarySearchTree<int, std::string> restored;
        restored.deserialize(original.serialize());
        expect(restored.size(), std::size_t(7), "Размер");
        expect(keyOrder(restored), std::string("4,2,1,3,6,5,7,"), "Структура");
        for (int k = 1; k <= 7; ++k) expect(valueAt(restored, k), "v" + show(k), "Пара");
        expect(restored.erase(2), true, "Удаление с двумя детьми");
        expect(restored.erase(5), true, "Удаление после восстановления");
        expect(keyOrder(restored), std::string("4,3,1,6,7,"), "Связи родителя");
        BinarySearchTree<int, int> tree;
        tree.insert(3, 3); tree.thread(); tree.deserialize("#");
        expect(tree.empty(), true, "Восстановление пустого дерева");
        expect(threadOrder(tree), std::string(), "Сброс прошивки при чтении");
        tree.deserialize("{6:1:11:2}(1:#)[1:#]");
        expect(valueAt(tree, 1), 2, "Восстановление одного узла");
    });
    tests.run("Некорректная десериализация сохраняет дерево", "deserialize", [] {
        auto tree = makeTree({4, 2, 6});
        tree.thread("LKR");
        const auto before = tree.serialize();
        // Строим текст с неверным ключом, дубликатом и нарушением границ BST.
        const auto field = [](const std::string& s) { return show(s.size()) + ':' + s; };
        const auto node = [&](const std::string& key, const std::string& left, const std::string& right) {
            return "{" + field(field(key) + field("1")) + "}(" + field(left) + ")[" + field(right) + "]";
        };
        const auto duplicate = node("4", node("4", "#", "#"), "#");
        const auto wrongOrder = node("4", node("5", "#", "#"), "#");
        const auto wrongKey = node("x", "#", "#");
        const std::vector<std::string> bad = {"", before.substr(0, before.size() - 1), before + "]", "{6:1:11:2}[1:#](1:#)", wrongKey, duplicate, wrongOrder,
                                               "{999999999999999999999999999999:foo}(1:#)[1:#]"};
        for (const auto& text : bad) {
            expectInvalid([&] { tree.deserialize(text); });
            expect(tree.serialize(), before, "Дерево после ошибки");
            expect(tree.size(), std::size_t(3), "Размер после ошибки");
            expect(threadOrder(tree), std::string("2,4,6,"), "Прошивка после ошибки");
        }
    });
    tests.run("Извлечение корня, листа и поддерева", "extractSubtree", [] {
        auto tree = makeTree({8, 3, 10, 1, 6, 4, 7});
        auto root = tree.extractSubtree(8);
        auto leaf = tree.extractSubtree(4);
        auto subtree = tree.extractSubtree(3);
        expect(keyOrder(root), std::string("8,3,1,6,4,7,10,"), "Копия корня");
        expect(keyOrder(leaf), std::string("4,"), "Лист");
        expect(leaf.size(), std::size_t(1), "Размер листа");
        expect(keyOrder(subtree), std::string("3,1,6,4,7,"), "Структура поддерева");
        expect(subtree.size(), std::size_t(5), "Размер поддерева");
        expect(tree.extractSubtree(42).empty(), true, "Отсутствующий ключ");
        tree.erase(3);
        expect(subtree.contains(3), true, "Независимость поддерева");
        subtree.erase(6);
        expect(tree.contains(6), true, "Независимость оригинала");
    });
    tests.run("Несколько тысяч вставок, поисков и удалений", "insert, find, erase", [] {
        BinarySearchTree<int, int> tree;
        // Перестановка создаёт умеренно глубокое дерево без случайности.
        constexpr int count = 4001;
        for (int i = 0; i < count; ++i) {
            int key = (i * 1543) % count;
            expect(tree.insert(key, key * 3), true, "Вставка");
        }
        expect(tree.size(), std::size_t(count), "Размер после вставки");
        for (int key = 0; key < count; ++key) expect(valueAt(tree, key), key * 3, "Поиск");
        for (int key = 0; key < count; key += 2) expect(tree.erase(key), true, "Удаление");
        expect(tree.size(), std::size_t(2000), "Размер после удаления");
        for (int key = 0; key < count; ++key) {
            expect(tree.contains(key), key % 2 != 0, "Наличие после удаления");
            if (key % 2 != 0) expect(valueAt(tree, key), key * 3, "Сохранённое значение");
        }
    });
    runIteratorTests(tests);
}

} // namespace bst_tests

#endif

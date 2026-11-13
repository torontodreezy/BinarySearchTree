#ifndef LAB1_BINARYTREE_H
#define LAB1_BINARYTREE_H

#include <cstddef>
#include <functional>
#include <iomanip>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

template <typename Key, typename Value, typename Compare = std::less<Key>>
class BinarySearchTree {
    struct Node {
        Key key;
        Value data;
        std::shared_ptr<Node> left, right;
        std::weak_ptr<Node> parent, next;
        // Создаёт узел с ключом, значением и ссылкой на родителя.
        Node(const Key& key, const Value& data, const std::shared_ptr<Node>& parent = nullptr)
            : key(key), data(data), parent(parent) {}
    };
    std::shared_ptr<Node> root;
    std::size_t size_ = 0;
    Compare compare_;
    std::weak_ptr<Node> threadStart;

    // Возвращает владеющую ссылку на узел: корень или ссылку родителя.
    std::shared_ptr<Node>& getOwner(const std::shared_ptr<Node>& node) {
        auto parent = node->parent.lock();
        if (!parent) return root;
        return parent->left == node ? parent->left : parent->right;
    }
    // Находит изменяемый узел по ключу.
    std::shared_ptr<Node> findNode(const Key& key) {
        auto node = root;
        while (node) {
            if (compare_(key, node->key)) node = node->left;
            else if (compare_(node->key, key)) node = node->right;
            else return node;
        }
        return nullptr;
    }
    // Находит узел по ключу в константном дереве.
    std::shared_ptr<const Node> findNode(const Key& key) const {
        auto node = std::shared_ptr<const Node>(root);
        while (node) {
            if (compare_(key, node->key)) node = node->left;
            else if (compare_(node->key, key)) node = node->right;
            else return node;
        }
        return nullptr;
    }
    // Рекурсивно копирует узлы поддерева и подсчитывает их.
    std::shared_ptr<Node> clone(const std::shared_ptr<const Node>& node,
                                const std::shared_ptr<Node>& parent, std::size_t& count) const {
        if (!node) return nullptr;
        auto copy = std::make_shared<Node>(node->key, node->data, parent);
        ++count;
        copy->left = clone(node->left, copy, count);
        copy->right = clone(node->right, copy, count);
        return copy;
    }
    // Рекурсивно обходит узлы в заданном порядке.
    template <typename Action>
    static void visit(const std::shared_ptr<Node>& node, const std::string& order, Action& action) {
        if (!node) return;
        for (char part : order) {
            if (part == 'K') action(node);
            else if (part == 'L') visit(node->left, order, action);
            else visit(node->right, order, action);
        }
    }
    // Проверяет, что порядок содержит K, L и R по одному разу.
    static void checkOrder(const std::string& order) {
        if (order.size() != 3 || order.find('K') == std::string::npos ||
            order.find('L') == std::string::npos || order.find('R') == std::string::npos)
            throw std::invalid_argument("Порядок должен содержать K, L, R по одному разу");
    }
    // Удаляет ссылки существующей прошивки.
    void resetThread() noexcept {
        auto node = threadStart.lock();
        threadStart.reset();
        while (node) {
            auto next = node->next.lock();
            node->next.reset();
            node = next;
        }
    }
    struct Format {
        std::vector<char> parts;
        std::vector<std::string> literals;
    };
    // Разбирает строку формата на порядок частей и разделители.
    static Format parseFormat(const std::string& format) {
        Format result;
        std::string literal;
        for (std::size_t i = 0; i < format.size();) {
            char part = 0;
            std::size_t length = 1;
            if (format.compare(i, 2, "К") == 0) { part = 'K'; length = 2; }
            else if (format.compare(i, 2, "Л") == 0) { part = 'L'; length = 2; }
            else if (format.compare(i, 2, "П") == 0) { part = 'R'; length = 2; }
            if (part) {
                result.literals.push_back(literal);
                literal.clear();
                result.parts.push_back(part);
            } else literal += format[i];
            i += length;
        }
        result.literals.push_back(literal);
        std::string order(result.parts.begin(), result.parts.end());
        checkOrder(order);
        return result;
    }
    // Записывает текст вместе с его длиной.
    static std::string field(const std::string& text) {
        return std::to_string(text.size()) + ':' + text;
    }
    // Читает поле с длиной и проверяет границы строки.
    static std::string readField(const std::string& text, std::size_t& pos) {
        if (pos == text.size() || text[pos] < '0' || text[pos] > '9')
            throw std::invalid_argument("Ожидалась длина поля");
        std::size_t length = 0;
        while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') {
            unsigned digit = static_cast<unsigned>(text[pos++] - '0');
            if (length > (std::numeric_limits<std::size_t>::max() - digit) / 10) throw std::invalid_argument("Слишком длинное поле");
            length = length * 10 + digit;
        }
        if (pos == text.size() || text[pos++] != ':' || length > text.size() - pos)
            throw std::invalid_argument("Некорректное поле");
        auto result = text.substr(pos, length);
        pos += length;
        return result;
    }
    // Преобразует значение в текст через поток.
    template <typename T>
    static std::string toText(const T& value) {
        std::ostringstream out;
        out << std::setprecision(std::numeric_limits<long double>::max_digits10) << value;
        if (!out) throw std::invalid_argument("Ошибка записи значения");
        return out.str();
    }
    // Преобразует текст обратно в значение.
    template <typename T>
    static T fromText(const std::string& text) {
        if constexpr (std::is_same_v<T, std::string>) return text;
        else {
            std::istringstream in(text);
            T value{};
            if (!(in >> value)) throw std::invalid_argument("Ошибка чтения значения");
            in >> std::ws;
            if (!in.eof()) throw std::invalid_argument("Лишние символы в значении");
            return value;
        }
    }
    // Рекурсивно записывает узел и его поддеревья.
    static std::string saveNode(const std::shared_ptr<Node>& node, const Format& format) {
        if (!node) return "#";
        std::string result;
        for (std::size_t i = 0; i < 3; ++i) {
            result += format.literals[i];
            std::string part;
            if (format.parts[i] == 'K') part = field(toText(node->key)) + field(toText(node->data));
            else part = saveNode(format.parts[i] == 'L' ? node->left : node->right, format);
            result += field(part);
        }
        return result + format.literals[3];
    }
    // Восстанавливает узел и его поддеревья из текста.
    std::shared_ptr<Node> readNode(const std::string& text, const Format& format,
                                   const std::shared_ptr<Node>& parent, std::size_t& count) const {
        if (text == "#") return nullptr;
        std::string parts[3];
        std::size_t pos = 0;
        for (std::size_t i = 0; i < 3; ++i) {
            const auto& literal = format.literals[i];
            if (text.compare(pos, literal.size(), literal) != 0) throw std::invalid_argument("Неверный разделитель");
            pos += literal.size();
            parts[i] = readField(text, pos);
        }
        if (text.substr(pos) != format.literals[3]) throw std::invalid_argument("Лишние символы или неверный разделитель");
        std::string keyData, left, right;
        for (std::size_t i = 0; i < 3; ++i) {
            if (format.parts[i] == 'K') keyData = parts[i];
            else if (format.parts[i] == 'L') left = parts[i];
            else right = parts[i];
        }
        pos = 0;
        auto keyText = readField(keyData, pos);
        auto valueText = readField(keyData, pos);
        if (pos != keyData.size()) throw std::invalid_argument("Лишние данные узла");
        auto node = std::make_shared<Node>(fromText<Key>(keyText), fromText<Value>(valueText), parent);
        ++count;
        node->left = readNode(left, format, node, count);
        node->right = readNode(right, format, node, count);
        return node;
    }
    // Проверяет порядок ключей во всём поддереве.
    bool valid(const std::shared_ptr<Node>& node, const Key* lower, const Key* upper) const {
        if (!node) return true;
        if ((lower && !compare_(*lower, node->key)) || (upper && !compare_(node->key, *upper))) return false;
        return valid(node->left, lower, &node->key) && valid(node->right, &node->key, upper);
    }
public:
    // Создаёт пустое дерево.
    BinarySearchTree() = default;
    // Создаёт пустое дерево с заданным компаратором.
    explicit BinarySearchTree(Compare compare) : compare_(std::move(compare)) {}
    // Создаёт независимую копию дерева.
    BinarySearchTree(const BinarySearchTree& other) : compare_(other.compare_) {
        root = clone(other.root, nullptr, size_);
    }
    // Присваивает независимую копию другого дерева.
    BinarySearchTree& operator=(const BinarySearchTree& other) {
        if (this != &other) {
            BinarySearchTree copy(other);
            using std::swap;
            swap(compare_, copy.compare_);
            swap(root, copy.root);
            swap(size_, copy.size_);
            swap(threadStart, copy.threadStart);
        }
        return *this;
    }
    // Переносит узлы и компаратор из другого дерева.
    BinarySearchTree(BinarySearchTree&& other) noexcept(std::is_nothrow_move_constructible_v<Compare>)
        : root(std::move(other.root)), size_(std::exchange(other.size_, 0)),
          compare_(std::move(other.compare_)), threadStart(std::move(other.threadStart)) { other.threadStart.reset(); }
    // Переносит содержимое другого дерева при присваивании.
    BinarySearchTree& operator=(BinarySearchTree&& other) noexcept(std::is_nothrow_move_assignable_v<Compare>) {
        if (this != &other) {
            compare_ = std::move(other.compare_);
            root = std::move(other.root);
            size_ = std::exchange(other.size_, 0);
            threadStart = std::move(other.threadStart);
            other.threadStart.reset();
        }
        return *this;
    }
    // Возвращает независимую копию дерева.
    BinarySearchTree Clone() const { return BinarySearchTree(*this); }
    // Проверяет, пусто ли дерево.
    bool empty() const noexcept { return !root; }
    // Возвращает количество узлов.
    std::size_t size() const noexcept { return size_; }
    // Удаляет все узлы и сбрасывает прошивку.
    void clear() noexcept { resetThread(); root.reset(); size_ = 0; }
    // Проверяет наличие ключа.
    bool contains(const Key& key) const { return static_cast<bool>(findNode(key)); }
    // Возвращает указатель на изменяемое значение по ключу.
    Value* find(const Key& key) { auto node = findNode(key); return node ? &node->data : nullptr; }
    // Возвращает указатель на константное значение по ключу.
    const Value* find(const Key& key) const { auto node = findNode(key); return node ? &node->data : nullptr; }
    // Добавляет пару, если ключ ещё отсутствует.
    bool insert(const Key& key, const Value& data) {
        auto* owner = &root;
        std::shared_ptr<Node> parent;
        while (*owner) {
            parent = *owner;
            if (compare_(key, parent->key)) owner = &parent->left;
            else if (compare_(parent->key, key)) owner = &parent->right;
            else return false;
        }
        auto node = std::make_shared<Node>(key, data, parent);
        resetThread();
        *owner = std::move(node);
        ++size_;
        return true;
    }
    // Удаляет узел по ключу и сохраняет структуру BST.
    bool erase(const Key& key) {
        auto node = findNode(key);
        if (!node) return false;
        resetThread();
        auto parent = node->parent.lock();
        auto& owner = getOwner(node);
        if (!node->left || !node->right) {
            auto child = node->left ? node->left : node->right;
            if (child) child->parent = parent;
            owner = child;
        } else {
            // Переносим следующий узел целиком: ключ и значение не присваиваются.
            auto successor = node->right;
            while (successor->left) successor = successor->left;
            if (successor != node->right) {
                auto successorParent = successor->parent.lock();
                successorParent->left = successor->right;
                if (successor->right) successor->right->parent = successorParent;
                successor->right = node->right;
                successor->right->parent = successor;
            }
            successor->left = node->left;
            successor->left->parent = successor;
            successor->parent = parent;
            owner = successor;
        }
        --size_;
        return true;
    }
    // Порядок задаётся перестановкой K (корень), L (лево), R (право).
    // Выполняет действие для каждого узла в заданном порядке.
    template <typename Action>
    void traverse(const std::string& order, Action action) const {
        checkOrder(order);
        auto call = [&](const std::shared_ptr<Node>& node) { action(static_cast<const Key&>(node->key), static_cast<const Value&>(node->data)); };
        visit(root, order, call);
    }
    // Обходит дерево в порядке КЛП.
    template <typename Action>
    void traverse(Action action) const { traverse("KLR", action); }
    // Создаёт прошивку в заданном порядке.
    void thread(const std::string& order = "KLR") {
        checkOrder(order);
        resetThread();
        std::shared_ptr<Node> previous;
        auto link = [&](const std::shared_ptr<Node>& node) {
            if (previous) previous->next = node;
            else threadStart = node;
            previous = node;
        };
        visit(root, order, link);
    }
    // Выполняет действие для узлов по готовой прошивке.
    template <typename Action>
    void traverseThread(Action action) const {
        auto node = threadStart.lock();
        while (node) {
            action(static_cast<const Key&>(node->key), static_cast<const Value&>(node->data));
            node = node->next.lock();
        }
    }
    // Создаёт дерево с преобразованными значениями.
    template <typename Func> BinarySearchTree map(Func func) const {
        BinarySearchTree result(compare_);
        traverse([&](const Key& key, const Value& value) { result.insert(key, func(value)); });
        return result;
    }
    // Создаёт дерево из пар, удовлетворяющих условию.
    template <typename Func> BinarySearchTree where(Func predicate) const {
        BinarySearchTree result(compare_);
        traverse([&](const Key& key, const Value& value) { if (predicate(key, value)) result.insert(key, value); });
        return result;
    }
    // Последовательно объединяет пары в один результат.
    template <typename Accumulator, typename Func> Accumulator reduce(Accumulator start, Func func) const {
        traverse([&](const Key& key, const Value& value) { start = func(start, key, value); });
        return start;
    }
    // Возвращает независимую копию поддерева по ключу.
    BinarySearchTree extractSubtree(const Key& key) const {
        BinarySearchTree result(compare_);
        result.root = clone(findNode(key), nullptr, result.size_);
        return result;
    }
    // Сохраняет дерево в строку по заданному формату.
    std::string serialize(const std::string& format = "{К}(Л)[П]") const {
        return saveNode(root, parseFormat(format));
    }
    // Проверяет строку и восстанавливает из неё дерево.
    void deserialize(const std::string& text, const std::string& format = "{К}(Л)[П]") {
        auto parsed = parseFormat(format);
        std::size_t count = 0;
        auto newRoot = readNode(text, parsed, nullptr, count);
        if (!valid(newRoot, nullptr, nullptr)) throw std::invalid_argument("Нарушен порядок BST");
        resetThread();
        root = std::move(newRoot);
        size_ = count;
    }
};
#endif

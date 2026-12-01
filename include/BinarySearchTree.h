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
    // Компаратор должен задавать строгий слабый порядок; проверяется только сигнатура.
    static_assert(std::is_invocable_r_v<bool, const Compare&, const Key&, const Key&>,
                  "Compare must compare keys");

    struct Node {
        Key key;
        Value data;
        std::shared_ptr<Node> left;
        std::shared_ptr<Node> right;
        
        std::weak_ptr<Node> parent;
        std::weak_ptr<Node> next;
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
    static const Node* firstChild(const Node* node, bool rightFirst) noexcept {
        return rightFirst ? node->right.get() : node->left.get();
    }
    static const Node* secondChild(const Node* node, bool rightFirst) noexcept {
        return rightFirst ? node->left.get() : node->right.get();
    }

    // Сначала идём к ребёнку. Если детей нет, поднимаемся до ещё не посещённой второй ветви.
    static const Node* nextPreorder(const Node* current, bool rightFirst) noexcept {
        if (const auto* child = firstChild(current, rightFirst)) return child;
        if (const auto* child = secondChild(current, rightFirst)) return child;

        while (auto parent = current->parent.lock()) {
            const auto* next = secondChild(parent.get(), rightFirst);
            if (firstChild(parent.get(), rightFirst) == current && next) return next;
            current = parent.get();
        }
        return nullptr;
    }
    // Первый узел симметричного обхода лежит в конце цепочки первых детей.
    static const Node* firstInorder(const Node* current, bool rightFirst) noexcept {
        if (!current) return nullptr;
        while (const auto* child = firstChild(current, rightFirst)) current = child;
        return current;
    }
    // Ищем начало второй ветви или поднимаемся к родителю, чей узел ещё не посещён.
    static const Node* nextInorder(const Node* current, bool rightFirst) noexcept {
        if (const auto* child = secondChild(current, rightFirst)) return firstInorder(child, rightFirst);

        while (auto parent = current->parent.lock()) {
            if (firstChild(parent.get(), rightFirst) == current) return parent.get();
            current = parent.get();
        }
        return nullptr;
    }
    // Спускаемся к листу, предпочитая первого ребёнка, когда он есть.
    static const Node* firstPostorder(const Node* current, bool rightFirst) noexcept {
        while (current) {
            const auto* child = firstChild(current, rightFirst);
            if (!child) child = secondChild(current, rightFirst);
            if (!child) break;
            current = child;
        }
        return current;
    }
    // После первой ветви начинаем вторую. Когда обе закончены, посещаем родителя.
    static const Node* nextPostorder(const Node* current, bool rightFirst) noexcept {
        auto parent = current->parent.lock();
        if (!parent) return nullptr;
        const auto* next = secondChild(parent.get(), rightFirst);
        if (firstChild(parent.get(), rightFirst) == current && next) return firstPostorder(next, rightFirst);
        return parent.get();
    }

    // Получает владеющую ссылку из дерева, пока итератор хранит только указатель.
    std::shared_ptr<Node> shareNode(const Node* node) const noexcept {
        auto parent = node->parent.lock();
        if (!parent) return root;
        return parent->left.get() == node ? parent->left : parent->right;
    }
    template <typename Func>
    static void checkCallable(const Func& func) {
        if constexpr (std::is_pointer_v<Func> || std::is_member_pointer_v<Func>) {
            if (!func) throw std::invalid_argument("Пустая функция");
        }
    }
    template <typename Result, typename... Args>
    static void checkCallable(const std::function<Result(Args...)>& func) {
        if (!func) throw std::invalid_argument("Пустая функция");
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
    using EntryReference = std::pair<const Key&, const Value&>;

    // Итераторы не владеют узлами. Структурное изменение или уничтожение дерева
    // делает ранее созданные итераторы недействительными. end нельзя разыменовывать или увеличивать.
    class PreorderIterator {
        friend class BinarySearchTree;
        const Node* current = nullptr;

        explicit PreorderIterator(const Node* node) noexcept : current(node) {}
    public:
        PreorderIterator() = default;
        EntryReference operator*() const noexcept { return {current->key, current->data}; }
        PreorderIterator& operator++() noexcept {
            current = nextPreorder(current, false);
            return *this;
        }
        PreorderIterator operator++(int) noexcept {
            auto previous = *this;
            ++*this;
            return previous;
        }
        bool operator==(const PreorderIterator& other) const noexcept { return current == other.current; }
        bool operator!=(const PreorderIterator& other) const noexcept { return !(*this == other); }
    };

    class ReversePreorderIterator {
        friend class BinarySearchTree;
        const Node* current = nullptr;

        explicit ReversePreorderIterator(const Node* node) noexcept : current(node) {}
    public:
        ReversePreorderIterator() = default;
        EntryReference operator*() const noexcept { return {current->key, current->data}; }
        ReversePreorderIterator& operator++() noexcept {
            current = nextPreorder(current, true);
            return *this;
        }
        ReversePreorderIterator operator++(int) noexcept {
            auto previous = *this;
            ++*this;
            return previous;
        }
        bool operator==(const ReversePreorderIterator& other) const noexcept { return current == other.current; }
        bool operator!=(const ReversePreorderIterator& other) const noexcept { return !(*this == other); }
    };

    class InorderIterator {
        friend class BinarySearchTree;
        const Node* current = nullptr;

        explicit InorderIterator(const Node* node) noexcept : current(node) {}
    public:
        InorderIterator() = default;
        EntryReference operator*() const noexcept { return {current->key, current->data}; }
        InorderIterator& operator++() noexcept {
            current = nextInorder(current, false);
            return *this;
        }
        InorderIterator operator++(int) noexcept {
            auto previous = *this;
            ++*this;
            return previous;
        }
        bool operator==(const InorderIterator& other) const noexcept { return current == other.current; }
        bool operator!=(const InorderIterator& other) const noexcept { return !(*this == other); }
    };

    class ReverseInorderIterator {
        friend class BinarySearchTree;
        const Node* current = nullptr;

        explicit ReverseInorderIterator(const Node* node) noexcept : current(node) {}
    public:
        ReverseInorderIterator() = default;
        EntryReference operator*() const noexcept { return {current->key, current->data}; }
        ReverseInorderIterator& operator++() noexcept {
            current = nextInorder(current, true);
            return *this;
        }
        ReverseInorderIterator operator++(int) noexcept {
            auto previous = *this;
            ++*this;
            return previous;
        }
        bool operator==(const ReverseInorderIterator& other) const noexcept { return current == other.current; }
        bool operator!=(const ReverseInorderIterator& other) const noexcept { return !(*this == other); }
    };

    class PostorderIterator {
        friend class BinarySearchTree;
        const Node* current = nullptr;

        explicit PostorderIterator(const Node* node) noexcept : current(node) {}
    public:
        PostorderIterator() = default;
        EntryReference operator*() const noexcept { return {current->key, current->data}; }
        PostorderIterator& operator++() noexcept {
            current = nextPostorder(current, false);
            return *this;
        }
        PostorderIterator operator++(int) noexcept {
            auto previous = *this;
            ++*this;
            return previous;
        }
        bool operator==(const PostorderIterator& other) const noexcept { return current == other.current; }
        bool operator!=(const PostorderIterator& other) const noexcept { return !(*this == other); }
    };

    class ReversePostorderIterator {
        friend class BinarySearchTree;
        const Node* current = nullptr;

        explicit ReversePostorderIterator(const Node* node) noexcept : current(node) {}
    public:
        ReversePostorderIterator() = default;
        EntryReference operator*() const noexcept { return {current->key, current->data}; }
        ReversePostorderIterator& operator++() noexcept {
            current = nextPostorder(current, true);
            return *this;
        }
        ReversePostorderIterator operator++(int) noexcept {
            auto previous = *this;
            ++*this;
            return previous;
        }
        bool operator==(const ReversePostorderIterator& other) const noexcept { return current == other.current; }
        bool operator!=(const ReversePostorderIterator& other) const noexcept { return !(*this == other); }
    };

    PreorderIterator beginPreorder() const noexcept { return PreorderIterator(root.get()); }
    PreorderIterator endPreorder() const noexcept { return {}; }
    ReversePreorderIterator beginReversePreorder() const noexcept { return ReversePreorderIterator(root.get()); }
    ReversePreorderIterator endReversePreorder() const noexcept { return {}; }

    InorderIterator beginInorder() const noexcept { return InorderIterator(firstInorder(root.get(), false)); }
    InorderIterator endInorder() const noexcept { return {}; }
    ReverseInorderIterator beginReverseInorder() const noexcept {
        return ReverseInorderIterator(firstInorder(root.get(), true));
    }
    ReverseInorderIterator endReverseInorder() const noexcept { return {}; }

    PostorderIterator beginPostorder() const noexcept { return PostorderIterator(firstPostorder(root.get(), false)); }
    PostorderIterator endPostorder() const noexcept { return {}; }
    ReversePostorderIterator beginReversePostorder() const noexcept {
        return ReversePostorderIterator(firstPostorder(root.get(), true));
    }
    ReversePostorderIterator endReversePostorder() const noexcept { return {}; }

private:
    template <typename Iterator, typename Action>
    static void forEachNode(Iterator iterator, Iterator end, Action& action) {
        for (; iterator != end; ++iterator) action(iterator.current);
    }
    // Выбирает итератор после проверки строки порядка.
    template <typename Action>
    void forEachNode(const std::string& order, Action action) const {
        if (order == "KLR") forEachNode(beginPreorder(), endPreorder(), action);
        else if (order == "KRL") forEachNode(beginReversePreorder(), endReversePreorder(), action);
        else if (order == "LKR") forEachNode(beginInorder(), endInorder(), action);
        else if (order == "RKL") forEachNode(beginReverseInorder(), endReverseInorder(), action);
        else if (order == "LRK") forEachNode(beginPostorder(), endPostorder(), action);
        else forEachNode(beginReversePostorder(), endReversePostorder(), action);
    }
    template <typename Action>
    void traverseWithOrder(const std::string& order, Action& action) const {
        static_assert(std::is_invocable_v<Action&, const Key&, const Value&>,
                      "traverse: incompatible function signature");
        checkOrder(order);
        checkCallable(action);
        forEachNode(order, [&](const Node* node) { std::invoke(action, node->key, node->data); });
    }

public:
    // Создаёт пустое дерево.
    BinarySearchTree() = default;
    // Создаёт пустое дерево с заданным компаратором.
    explicit BinarySearchTree(Compare compare) : compare_(std::move(compare)) {}
    // Создаёт независимую копию дерева.
    BinarySearchTree(const BinarySearchTree& other) : compare_(other.compare_) {
        root = clone(other.root,nullptr,  size_);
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
    // Выполняет действие для каждого узла; действие не должно менять структуру дерева.
    template <typename Action>
    void traverse(const std::string& order, Action action) const {
        traverseWithOrder(order, action);
    }
    // Обходит дерево в порядке КЛП.
    template <typename Action>
    void traverse(Action action) const { traverseWithOrder("KLR", action); }
    // Создаёт прошивку в заданном порядке.
    void thread(const std::string& order = "KLR") {
        checkOrder(order);
        resetThread();
        std::shared_ptr<Node> previous;
        forEachNode(order, [&](const Node* current) {
            auto node = shareNode(current);
            if (previous) previous->next = node;
            else threadStart = node;
            previous = std::move(node);
        });
        if (previous) previous->next.reset();
    }
    // Выполняет действие для узлов по готовой прошивке.
    template <typename Action>
    void traverseThread(Action action) const {
        static_assert(std::is_invocable_v<Action&, const Key&, const Value&>,
                      "traverseThread: incompatible function signature");
        checkCallable(action);
        auto node = threadStart.lock();
        while (node) {
            const Node& current = *node;
            std::invoke(action, current.key, current.data);
            node = node->next.lock();
        }
    }
    // Создаёт дерево с преобразованными значениями.
    template <typename Func> BinarySearchTree map(Func func) const {
        static_assert(std::is_invocable_r_v<Value, Func&, const Value&>,
                      "map: incompatible function signature");
        checkCallable(func);
        BinarySearchTree result(compare_);
        traverse([&](const Key& key, const Value& value) { result.insert(key, std::invoke(func, value)); });
        return result;
    }
    // Создаёт дерево из пар, удовлетворяющих условию.
    template <typename Func> BinarySearchTree where(Func predicate) const {
        static_assert(std::is_invocable_r_v<bool, Func&, const Key&, const Value&>,
                      "where: incompatible function signature");
        checkCallable(predicate);
        BinarySearchTree result(compare_);
        traverse([&](const Key& key, const Value& value) {
            if (std::invoke(predicate, key, value)) result.insert(key, value);
        });
        return result;
    }
    // Последовательно объединяет пары в один результат.
    template <typename Accumulator, typename Func> Accumulator reduce(Accumulator start, Func func) const {
        static_assert(std::is_invocable_r_v<Accumulator, Func&, Accumulator&, const Key&, const Value&>,
                      "reduce: incompatible function signature");
        checkCallable(func);
        traverse([&](const Key& key, const Value& value) { start = std::invoke(func, start, key, value); });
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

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
        Node(const Key& key, const Value& data, const std::shared_ptr<Node>& parent = nullptr)
            : key(key), data(data), parent(parent) {}
    };

    std::shared_ptr<Node> root_;
    std::size_t size_ = 0;
    Compare compare_;
    std::weak_ptr<Node> threadStart_;

    // Возвращает владеющую ссылку на узел: корень или ссылку родителя.
    std::shared_ptr<Node>& getOwner(const std::shared_ptr<Node>& node) {
        auto parent = node->parent.lock();
        if (!parent) return root_;
        if (parent->left == node) {
            return parent->left;
        } else {
            return parent->right;
        }
    }

    std::shared_ptr<Node> findNode(const Key& key) {
        auto node = root_;
        while (node) {
            if (compare_(key, node->key)) node = node->left;
            else if (compare_(node->key, key)) node = node->right;
            else return node;
        }
        return nullptr;
    }

    std::shared_ptr<const Node> findNode(const Key& key) const {
        auto node = std::shared_ptr<const Node>(root_);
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
//вспомогательные методы для обходов
    // первый потомок для всех обходов
    static const Node* firstChild(const Node* node, bool rightFirst) noexcept {
        if (rightFirst) {
            return node->right.get();
        } else {
            return node->left.get();
        }
    }

    // второй потомок для всех обходов
    static const Node* secondChild(const Node* node, bool rightFirst) noexcept {
        if (rightFirst) {
            return node->left.get();
        } else {
            return node->right.get();
        }
    }

    // след нода КЛП КПЛ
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

    // первая нода ЛКП ПКЛ
    static const Node* firstInorder(const Node* current, bool rightFirst) noexcept {
        if (!current) return nullptr;
        while (const auto* child = firstChild(current, rightFirst)) current = child;
        return current;
    }

    // след нода ЛКП ПКЛ
    static const Node* nextInorder(const Node* current, bool rightFirst) noexcept {
        if (const auto* child = secondChild(current, rightFirst)) return firstInorder(child, rightFirst);

        while (auto parent = current->parent.lock()) {
            if (firstChild(parent.get(), rightFirst) == current) return parent.get();
            current = parent.get();
        }
        return nullptr;
    }

    // первая нода ЛПК ПЛК
    static const Node* firstPostorder(const Node* current, bool rightFirst) noexcept {
        while (current) {
            const auto* child = firstChild(current, rightFirst);
            if (!child) child = secondChild(current, rightFirst);
            if (!child) break;
            current = child;
        }
        return current;
    }

    // след нода ЛПК ПЛК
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
        if (!parent) return root_;
        if (parent->left.get() == node) {
            return parent->left;
        } else {
            return parent->right;
        }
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

    static void checkOrder(const std::string& order) {
        if (order.size() != 3 || order.find('K') == std::string::npos ||
            order.find('L') == std::string::npos || order.find('R') == std::string::npos)
            throw std::invalid_argument("Порядок должен содержать K, L, R по одному разу");
    }

    // Удаляет ссылки существующей прошивки.
    void resetThread() noexcept {
        auto node = threadStart_.lock();
        threadStart_.reset();
        while (node) {
            auto next = node->next.lock();
            node->next.reset();
            node = next;
        }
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
            if (length > (std::numeric_limits<std::size_t>::max() - digit) / 10) throw std::invalid_argument(
                "Слишком длинное поле");
            length = length * 10 + digit;
        }
        if (pos == text.size() || text[pos++] != ':' || length > text.size() - pos)
            throw std::invalid_argument("Некорректное поле");
        auto result = text.substr(pos, length);
        pos += length;
        return result;
    }

    template <typename T>
    static std::string toText(const T& value) {
        std::ostringstream out;
        out << std::setprecision(std::numeric_limits<long double>::max_digits10) << value;
        if (!out) throw std::invalid_argument("Ошибка записи значения");
        return out.str();
    }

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

    // {К}(Л)[П]
    static std::string saveNode(const std::shared_ptr<Node>& node) {
        if (!node) return "#";
        auto keyData = field(toText(node->key)) + field(toText(node->data));
        return "{" + field(keyData) + "}(" + field(saveNode(node->left)) +
               ")[" + field(saveNode(node->right)) + "]";
    }

    std::shared_ptr<Node> readNode(const std::string& text, const std::shared_ptr<Node>& parent,
                                   std::size_t& count) const {
        if (text == "#") return nullptr;
        std::size_t pos = 0;
        auto readPart = [&](char open, char close) {
            if (pos == text.size() || text[pos++] != open)
                throw std::invalid_argument("Неверная открывающая скобка");
            auto part = readField(text, pos);
            if (pos == text.size() || text[pos++] != close)
                throw std::invalid_argument("Неверная закрывающая скобка");
            return part;
        };
        auto keyData = readPart('{', '}');
        auto left = readPart('(', ')');
        auto right = readPart('[', ']');
        if (pos != text.size()) throw std::invalid_argument("Лишние символы после дерева");

        pos = 0;
        auto keyText = readField(keyData, pos);
        auto valueText = readField(keyData, pos);
        if (pos != keyData.size()) throw std::invalid_argument("Лишние данные узла");
        auto node = std::make_shared<Node>(fromText<Key>(keyText), fromText<Value>(valueText), parent);
        ++count;
        node->left = readNode(left, node, count);
        node->right = readNode(right, node, count);
        return node;
    }

    bool valid(const std::shared_ptr<Node>& node, const Key* lower, const Key* upper) const {
        if (!node) return true;
        if ((lower && !compare_(*lower, node->key)) || (upper && !compare_(node->key, *upper))) return false;
        return valid(node->left, lower, &node->key) && valid(node->right, &node->key, upper);
    }

    template <auto Next, bool RightFirst>
    class Iterator;

public:
    using EntryReference = std::pair<const Key&, const Value&>;

    //КЛП
    using PreorderIterator = Iterator<nextPreorder, false>;
    //КПЛ
    using ReversePreorderIterator = Iterator<nextPreorder, true>;
    //ЛКП
    using InorderIterator = Iterator<nextInorder, false>;
    //ПКЛ
    using ReverseInorderIterator = Iterator<nextInorder, true>;
    //ЛПК
    using PostorderIterator = Iterator<nextPostorder, false>;
    //ПЛК
    using ReversePostorderIterator = Iterator<nextPostorder, true>;

    PreorderIterator beginPreorder() const noexcept;
    PreorderIterator endPreorder() const noexcept;
    ReversePreorderIterator beginReversePreorder() const noexcept;
    ReversePreorderIterator endReversePreorder() const noexcept;

    InorderIterator beginInorder() const noexcept;
    InorderIterator endInorder() const noexcept;
    ReverseInorderIterator beginReverseInorder() const noexcept;
    ReverseInorderIterator endReverseInorder() const noexcept;

    PostorderIterator beginPostorder() const noexcept;
    PostorderIterator endPostorder() const noexcept;
    ReversePostorderIterator beginReversePostorder() const noexcept;
    ReversePostorderIterator endReversePostorder() const noexcept;

private:
    template <typename Iterator, typename Action>
    static void forEachNode(Iterator iterator, Iterator end, Action& action) {
        for (; iterator != end; ++iterator) action(iterator.current_);
    }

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
        forEachNode(order, [&](const Node* node) {
            std::invoke(action, node->key, node->data);
        });
    }

public:
    BinarySearchTree() = default;
    explicit BinarySearchTree(Compare compare) : compare_(std::move(compare)) {}
    BinarySearchTree(const BinarySearchTree& other) : compare_(other.compare_) {
        root_ = clone(other.root_, nullptr, size_);
    }

    BinarySearchTree& operator=(const BinarySearchTree& other) {
        if (this != &other) {
            BinarySearchTree copy(other);
            using std::swap;
            swap(compare_, copy.compare_);
            swap(root_, copy.root_);
            swap(size_, copy.size_);
            swap(threadStart_, copy.threadStart_);
        }
        return *this;
    }

    BinarySearchTree(BinarySearchTree&& other) noexcept(std::is_nothrow_move_constructible_v<Compare>)
        : root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)),
          compare_(std::move(other.compare_)), threadStart_(std::move(other.threadStart_)) {
        other.threadStart_.reset();
    }

    BinarySearchTree& operator=(BinarySearchTree&& other) noexcept(std::is_nothrow_move_assignable_v<Compare>) {
        if (this != &other) {
            compare_ = std::move(other.compare_);
            root_ = std::move(other.root_);
            size_ = std::exchange(other.size_, 0);
            threadStart_ = std::move(other.threadStart_);
            other.threadStart_.reset();
        }
        return *this;
    }

    BinarySearchTree Clone() const {
        return BinarySearchTree(*this);
    }

    bool empty() const noexcept {
        return !root_;
    }

    std::size_t size() const noexcept {
        return size_;
    }

    void clear() noexcept {
        resetThread();
        root_.reset();
        size_ = 0;
    }

    bool contains(const Key& key) const {
        return static_cast<bool>(findNode(key));
    }

    Value* find(const Key& key) {
        auto node = findNode(key);
        if (node) {
            return &node->data;
        } else {
            return nullptr;
        }
    }

    const Value* find(const Key& key) const {
        auto node = findNode(key);
        if (node) {
            return &node->data;
        } else {
            return nullptr;
        }
    }

    // Добавляет пару, если ключ ещё отсутствует.
    bool insert(const Key& key, const Value& data) {
        auto* owner = &root_;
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

    bool erase(const Key& key) {
        auto node = findNode(key);
        if (!node) return false;
        resetThread();
        auto parent = node->parent.lock();
        auto& owner = getOwner(node);
        if (!node->left || !node->right) {
            std::shared_ptr<Node> child;
            if (node->left) {
                child = node->left;
            } else {
                child = node->right;
            }
            if (child) child->parent = parent;
            owner = child;
        }
        else {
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

    template <typename Action>
    void traverse(Action action) const {
        traverseWithOrder("KLR", action);
    }

    void thread(const std::string& order = "KLR") {
        checkOrder(order);
        resetThread();
        std::shared_ptr<Node> previous;
        forEachNode(order, [&](const Node* current) {
            auto node = shareNode(current);
            if (previous) previous->next = node;
            else threadStart_ = node;
            previous = std::move(node);
        });
        if (previous) previous->next.reset();
    }

    template <typename Action>
    void traverseThread(Action action) const {
        static_assert(std::is_invocable_v<Action&, const Key&, const Value&>,
                      "traverseThread: incompatible function signature");
        checkCallable(action);
        auto node = threadStart_.lock();
        while (node) {
            const Node& current = *node;
            std::invoke(action, current.key, current.data);
            node = node->next.lock();
        }
    }

    template <typename Func>
    BinarySearchTree map(Func func) const {
        static_assert(std::is_invocable_r_v<Value, Func&, const Value&>,
                      "map: incompatible function signature");
        checkCallable(func);
        BinarySearchTree result(compare_);
        traverse([&](const Key& key, const Value& value) {
            result.insert(key, std::invoke(func, value));
        });
        return result;
    }

    template <typename Func>
    BinarySearchTree where(Func predicate) const {
        static_assert(std::is_invocable_r_v<bool, Func&, const Key&, const Value&>,
                      "where: incompatible function signature");
        checkCallable(predicate);
        BinarySearchTree result(compare_);
        traverse([&](const Key& key, const Value& value) {
            if (std::invoke(predicate, key, value)) result.insert(key, value);
        });
        return result;
    }

    template <typename Accumulator, typename Func>
    Accumulator reduce(Accumulator start, Func func) const {
        static_assert(std::is_invocable_r_v<Accumulator, Func&, Accumulator&, const Key&, const Value&>,
                      "reduce: incompatible function signature");
        checkCallable(func);
        traverse([&](const Key& key, const Value& value) {
            start = std::invoke(func, start, key, value);
        });
        return start;
    }

    // Возвращает независимую копию поддерева по ключу.
    BinarySearchTree extractSubtree(const Key& key) const {
        BinarySearchTree result(compare_);
        result.root_ = clone(findNode(key), nullptr, result.size_);
        return result;
    }

    std::string serialize() const {
        return saveNode(root_);
    }

    void deserialize(const std::string& text) {
        std::size_t count = 0;
        auto newRoot = readNode(text, nullptr, count);
        if (!valid(newRoot, nullptr, nullptr)) throw std::invalid_argument("Нарушен порядок BST");
        resetThread();
        root_ = std::move(newRoot);
        size_ = count;
    }
};

#include "BST_iterators.h"

#endif

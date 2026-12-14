#ifndef LAB1_BINARYTREE_H
#define LAB1_BINARYTREE_H

#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

template <typename Key, typename Value, typename Compare = std::less<Key>>
class BinarySearchTree {
private:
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

    // Поиск и работа с узлами.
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

    bool valid(const std::shared_ptr<Node>& node, const Key* lower, const Key* upper) const {
        if (!node) return true;
        if ((lower && !compare_(*lower, node->key)) || (upper && !compare_(node->key, *upper))) return false;
        return valid(node->left, lower, &node->key) && valid(node->right, &node->key, upper);
    }

    // Удаляет ссылки существующей прошивки.
    void resetThread() noexcept;

    // Итераторы и обходы.
    template <auto Next, bool RightFirst>
    class Iterator;

    template <typename Iterator, typename Action>
    static void forEachNode(Iterator iterator, Iterator end, Action& action);

    template <typename Action>
    void forEachNode(const std::string& order, Action action) const;

    template <typename Action>
    void traverseWithOrder(const std::string& order, Action& action) const;

    // Получает владеющую ссылку из дерева, пока итератор хранит только указатель.
    std::shared_ptr<Node> shareNode(const Node* node) const noexcept;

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

    static void checkOrder(const std::string& order);

    static const Node* firstChild(const Node* node, bool rightFirst) noexcept {
        if (rightFirst) {
            return node->right.get();
        } else {
            return node->left.get();
        }
    }

    static const Node* secondChild(const Node* node, bool rightFirst) noexcept {
        if (rightFirst) {
            return node->left.get();
        } else {
            return node->right.get();
        }
    }

    // КЛП и КПЛ. После листа ищем непосещённое поддерево у предков.
    static const Node* nextPreorder(const Node* current, bool rightFirst) noexcept {
        const Node* child = firstChild(current, rightFirst);
        if (child == nullptr) {
            child = secondChild(current, rightFirst);
        }
        if (child != nullptr) {
            return child;
        }

        auto parent = current->parent.lock();
        while (parent != nullptr) {
            const Node* sibling = secondChild(parent.get(), rightFirst);
            if (firstChild(parent.get(), rightFirst) == current && sibling != nullptr) {
                return sibling;
            }
            current = parent.get();
            parent = current->parent.lock();
        }
        return nullptr;
    }

    // ЛКП и ПКЛ начинаются с крайнего узла.
    static const Node* firstInorder(const Node* current, bool rightFirst) noexcept {
        while (current != nullptr) {
            const Node* child = firstChild(current, rightFirst);
            if (child == nullptr) {
                break;
            }
            current = child;
        }
        return current;
    }

    // ЛКП и ПКЛ. Переходим в следующее поддерево или поднимаемся к предку.
    static const Node* nextInorder(const Node* current, bool rightFirst) noexcept {
        const Node* child = secondChild(current, rightFirst);
        if (child != nullptr) {
            return firstInorder(child, rightFirst);
        }

        auto parent = current->parent.lock();
        while (parent != nullptr) {
            if (firstChild(parent.get(), rightFirst) == current) {
                return parent.get();
            }
            current = parent.get();
            parent = current->parent.lock();
        }
        return nullptr;
    }

    // ЛПК и ПЛК начинаются с первого листа.
    static const Node* firstPostorder(const Node* current, bool rightFirst) noexcept {
        while (current != nullptr) {
            const Node* child = firstChild(current, rightFirst);
            if (child == nullptr) {
                child = secondChild(current, rightFirst);
            }
            if (child == nullptr) {
                break;
            }
            current = child;
        }
        return current;
    }

    // ЛПК и ПЛК. Переходим к первому листу соседнего поддерева или к родителю.
    static const Node* nextPostorder(const Node* current, bool rightFirst) noexcept {
        const auto parent = current->parent.lock();
        if (parent == nullptr) {
            return nullptr;
        }
        const Node* sibling = secondChild(parent.get(), rightFirst);
        if (firstChild(parent.get(), rightFirst) == current && sibling != nullptr) {
            return firstPostorder(sibling, rightFirst);
        }
        return parent.get();
    }

    // Сериализация и восстановление дерева.
    // {К}(Л)[П]
    static std::string saveNode(const std::shared_ptr<Node>& node);

    std::shared_ptr<Node> readNode(const std::string& text, const std::shared_ptr<Node>& parent,
                                   std::size_t& count) const;

    // Записывает текст вместе с его длиной.
    static std::string field(const std::string& text);

    // Читает поле с длиной и проверяет границы строки.
    static std::string readField(const std::string& text, std::size_t& pos);

    template <typename T>
    static std::string toText(const T& value);

    template <typename T>
    static T fromText(const std::string& text);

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

    // Возвращает независимую копию поддерева по ключу.
    BinarySearchTree extractSubtree(const Key& key) const {
        BinarySearchTree result(compare_);
        result.root_ = clone(findNode(key), nullptr, result.size_);
        return result;
    }

    // Основные операции с деревом.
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

    // Итераторы.
    using EntryReference = std::pair<const Key&, const Value&>;

    // КЛП
    using PreorderIterator = Iterator<nextPreorder, false>;
    // КПЛ
    using ReversePreorderIterator = Iterator<nextPreorder, true>;
    // ЛКП
    using InorderIterator = Iterator<nextInorder, false>;
    // ПКЛ
    using ReverseInorderIterator = Iterator<nextInorder, true>;
    // ЛПК
    using PostorderIterator = Iterator<nextPostorder, false>;
    // ПЛК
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

    // Порядок задаётся перестановкой K (корень), L (лево), R (право).
    // Выполняет действие для каждого узла; действие не должно менять структуру дерева.
    template <typename Action>
    void traverse(const std::string& order, Action action) const;

    template <typename Action>
    void traverse(Action action) const;

    void thread(const std::string& order = "KLR");

    template <typename Action>
    void traverseThread(Action action) const;

    template <typename Func>
    BinarySearchTree map(Func func) const;

    template <typename Func>
    BinarySearchTree where(Func predicate) const;

    template <typename Accumulator, typename Func>
    Accumulator reduce(Accumulator start, Func func) const;

    std::string serialize() const;

    void deserialize(const std::string& text);
};

#include "BST_iterators.h"
#include "BST_traversal.h"
#include "BST_algorithms.h"
#include "BST_serialization.h"

#endif

#ifndef LAB1_BST_ITERATORS_H
#define LAB1_BST_ITERATORS_H

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::firstChild(const Node* node, bool rightFirst) noexcept
    -> const Node* {
    if (rightFirst) {
        return node->right.get();
    } else {
        return node->left.get();
    }
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::secondChild(const Node* node, bool rightFirst) noexcept
    -> const Node* {
    if (rightFirst) {
        return node->left.get();
    } else {
        return node->right.get();
    }
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::nextPreorder(const Node* current, bool rightFirst) noexcept
    -> const Node* {
    if (const auto* child = firstChild(current, rightFirst)) return child;
    if (const auto* child = secondChild(current, rightFirst)) return child;

    while (auto parent = current->parent.lock()) {
        const auto* next = secondChild(parent.get(), rightFirst);
        if (firstChild(parent.get(), rightFirst) == current && next) return next;
        current = parent.get();
    }
    return nullptr;
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::firstInorder(const Node* current, bool rightFirst) noexcept
    -> const Node* {
    if (!current) return nullptr;
    while (const auto* child = firstChild(current, rightFirst)) current = child;
    return current;
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::nextInorder(const Node* current, bool rightFirst) noexcept
    -> const Node* {
    if (const auto* child = secondChild(current, rightFirst)) return firstInorder(child, rightFirst);

    while (auto parent = current->parent.lock()) {
        if (firstChild(parent.get(), rightFirst) == current) return parent.get();
        current = parent.get();
    }
    return nullptr;
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::firstPostorder(const Node* current, bool rightFirst) noexcept
    -> const Node* {
    while (current) {
        const auto* child = firstChild(current, rightFirst);
        if (!child) child = secondChild(current, rightFirst);
        if (!child) break;
        current = child;
    }
    return current;
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::nextPostorder(const Node* current, bool rightFirst) noexcept
    -> const Node* {
    auto parent = current->parent.lock();
    if (!parent) return nullptr;
    const auto* next = secondChild(parent.get(), rightFirst);
    if (firstChild(parent.get(), rightFirst) == current && next) return firstPostorder(next, rightFirst);
    return parent.get();
}

template <typename Key, typename Value, typename Compare>
template <auto Next, bool RightFirst>
class BinarySearchTree<Key, Value, Compare>::Iterator {
    friend class BinarySearchTree;
    const Node* current_ = nullptr;

    explicit Iterator(const Node* node) noexcept : current_(node) {}
public:
    Iterator() = default;
    EntryReference operator*() const noexcept { return {current_->key, current_->data}; }
    Iterator& operator++() noexcept {
        current_ = Next(current_, RightFirst);
        return *this;
    }
    Iterator operator++(int) noexcept {
        auto previous = *this;
        ++*this;
        return previous;
    }
    bool operator==(const Iterator& other) const noexcept { return current_ == other.current_; }
    bool operator!=(const Iterator& other) const noexcept { return !(*this == other); }
};

//КЛП
template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::beginPreorder() const noexcept -> PreorderIterator {
    return PreorderIterator(root_.get());
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::endPreorder() const noexcept -> PreorderIterator {
    return {};
}

//КПЛ
template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::beginReversePreorder() const noexcept
    -> ReversePreorderIterator {
    return ReversePreorderIterator(root_.get());
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::endReversePreorder() const noexcept
    -> ReversePreorderIterator {
    return {};
}

//ЛКП
template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::beginInorder() const noexcept -> InorderIterator {
    return InorderIterator(firstInorder(root_.get(), false));
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::endInorder() const noexcept -> InorderIterator {
    return {};
}

//ПКЛ
template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::beginReverseInorder() const noexcept
    -> ReverseInorderIterator {
    return ReverseInorderIterator(firstInorder(root_.get(), true));
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::endReverseInorder() const noexcept -> ReverseInorderIterator {
    return {};
}

//ЛПК
template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::beginPostorder() const noexcept -> PostorderIterator {
    return PostorderIterator(firstPostorder(root_.get(), false));
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::endPostorder() const noexcept -> PostorderIterator {
    return {};
}

//ПЛК
template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::beginReversePostorder() const noexcept
    -> ReversePostorderIterator {
    return ReversePostorderIterator(firstPostorder(root_.get(), true));
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::endReversePostorder() const noexcept
    -> ReversePostorderIterator {
    return {};
}

#endif // LAB1_BST_ITERATORS_H

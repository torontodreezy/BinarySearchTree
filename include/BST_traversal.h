#ifndef LAB1_BST_TRAVERSAL_H
#define LAB1_BST_TRAVERSAL_H

#include "BinarySearchTree.h"

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::shareNode(const Node* node) const noexcept
    -> std::shared_ptr<Node> {
    auto parent = node->parent.lock();
    if (!parent) return root_;
    if (parent->left.get() == node) {
        return parent->left;
    } else {
        return parent->right;
    }
}

template <typename Key, typename Value, typename Compare>
void BinarySearchTree<Key, Value, Compare>::checkOrder(const std::string& order) {
    if (order.size() != 3 || order.find('K') == std::string::npos ||
        order.find('L') == std::string::npos || order.find('R') == std::string::npos)
        throw std::invalid_argument("Порядок должен содержать K, L, R по одному разу");
}

template <typename Key, typename Value, typename Compare>
void BinarySearchTree<Key, Value, Compare>::resetThread() noexcept {
    auto node = threadStart_.lock();
    threadStart_.reset();
    while (node) {
        auto next = node->next.lock();
        node->next.reset();
        node = next;
    }
}

template <typename Key, typename Value, typename Compare>
template <typename Iter, typename Action>
void BinarySearchTree<Key, Value, Compare>::forEachNode(Iter iterator, Iter end, Action& action) {
    for (; iterator != end; ++iterator) action(iterator.current_);
}

template <typename Key, typename Value, typename Compare>
template <typename Action>
void BinarySearchTree<Key, Value, Compare>::forEachNode(const std::string& order, Action action) const {
    if (order == "KLR") forEachNode(beginPreorder(), endPreorder(), action);
    else if (order == "KRL") forEachNode(beginReversePreorder(), endReversePreorder(), action);
    else if (order == "LKR") forEachNode(beginInorder(), endInorder(), action);
    else if (order == "RKL") forEachNode(beginReverseInorder(), endReverseInorder(), action);
    else if (order == "LRK") forEachNode(beginPostorder(), endPostorder(), action);
    else forEachNode(beginReversePostorder(), endReversePostorder(), action);
}

template <typename Key, typename Value, typename Compare>
template <typename Action>
void BinarySearchTree<Key, Value, Compare>::traverseWithOrder(const std::string& order, Action& action) const {
    static_assert(std::is_invocable_v<Action&, const Key&, const Value&>,
                  "traverse: incompatible function signature");
    checkOrder(order);
    checkCallable(action);
    forEachNode(order, [&](const Node* node) {
        std::invoke(action, node->key, node->data);
    });
}

template <typename Key, typename Value, typename Compare>
template <typename Action>
void BinarySearchTree<Key, Value, Compare>::traverse(const std::string& order, Action action) const {
    traverseWithOrder(order, action);
}

template <typename Key, typename Value, typename Compare>
template <typename Action>
void BinarySearchTree<Key, Value, Compare>::traverse(Action action) const {
    traverseWithOrder("KLR", action);
}

template <typename Key, typename Value, typename Compare>
void BinarySearchTree<Key, Value, Compare>::thread(const std::string& order) {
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

template <typename Key, typename Value, typename Compare>
template <typename Action>
void BinarySearchTree<Key, Value, Compare>::traverseThread(Action action) const {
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

#endif // LAB1_BST_TRAVERSAL_H

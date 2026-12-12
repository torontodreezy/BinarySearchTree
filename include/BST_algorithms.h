#ifndef LAB1_BST_ALGORITHMS_H
#define LAB1_BST_ALGORITHMS_H

#include "BinarySearchTree.h"

template <typename Key, typename Value, typename Compare>
template <typename Func>
auto BinarySearchTree<Key, Value, Compare>::map(Func func) const
    -> BinarySearchTree {
    static_assert(std::is_invocable_r_v<Value, Func&, const Value&>,
                  "map: incompatible function signature");
    checkCallable(func);
    BinarySearchTree result(compare_);
    traverse([&](const Key& key, const Value& value) {
        result.insert(key, std::invoke(func, value));
    });
    return result;
}

template <typename Key, typename Value, typename Compare>
template <typename Func>
auto BinarySearchTree<Key, Value, Compare>::where(Func predicate) const
    -> BinarySearchTree {
    static_assert(std::is_invocable_r_v<bool, Func&, const Key&, const Value&>,
                  "where: incompatible function signature");
    checkCallable(predicate);
    BinarySearchTree result(compare_);
    traverse([&](const Key& key, const Value& value) {
        if (std::invoke(predicate, key, value)) result.insert(key, value);
    });
    return result;
}

template <typename Key, typename Value, typename Compare>
template <typename Accumulator, typename Func>
Accumulator BinarySearchTree<Key, Value, Compare>::reduce(Accumulator start, Func func) const {
    static_assert(std::is_invocable_r_v<Accumulator, Func&, Accumulator&, const Key&, const Value&>,
                  "reduce: incompatible function signature");
    checkCallable(func);
    traverse([&](const Key& key, const Value& value) {
        start = std::invoke(func, start, key, value);
    });
    return start;
}

#endif // LAB1_BST_ALGORITHMS_H

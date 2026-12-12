#ifndef LAB1_BST_SERIALIZATION_H
#define LAB1_BST_SERIALIZATION_H

#include "BinarySearchTree.h"

#include <iomanip>
#include <limits>
#include <sstream>

// Записывает текст вместе с его длиной.
template <typename Key, typename Value, typename Compare>
std::string BinarySearchTree<Key, Value, Compare>::field(const std::string& text) {
    return std::to_string(text.size()) + ':' + text;
}

// Читает поле с длиной и проверяет границы строки.
template <typename Key, typename Value, typename Compare>
std::string BinarySearchTree<Key, Value, Compare>::readField(const std::string& text, std::size_t& pos) {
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

template <typename Key, typename Value, typename Compare>
template <typename T>
std::string BinarySearchTree<Key, Value, Compare>::toText(const T& value) {
    std::ostringstream out;
    out << std::setprecision(std::numeric_limits<long double>::max_digits10) << value;
    if (!out) throw std::invalid_argument("Ошибка записи значения");
    return out.str();
}

template <typename Key, typename Value, typename Compare>
template <typename T>
T BinarySearchTree<Key, Value, Compare>::fromText(const std::string& text) {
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
template <typename Key, typename Value, typename Compare>
std::string BinarySearchTree<Key, Value, Compare>::saveNode(const std::shared_ptr<Node>& node) {
    if (!node) return "#";
    auto keyData = field(toText(node->key)) + field(toText(node->data));
    return "{" + field(keyData) + "}(" + field(saveNode(node->left)) +
           ")[" + field(saveNode(node->right)) + "]";
}

template <typename Key, typename Value, typename Compare>
auto BinarySearchTree<Key, Value, Compare>::readNode(
    const std::string& text, const std::shared_ptr<Node>& parent, std::size_t& count) const
    -> std::shared_ptr<Node> {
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

template <typename Key, typename Value, typename Compare>
std::string BinarySearchTree<Key, Value, Compare>::serialize() const {
    return saveNode(root_);
}

template <typename Key, typename Value, typename Compare>
void BinarySearchTree<Key, Value, Compare>::deserialize(const std::string& text) {
    std::size_t count = 0;
    auto newRoot = readNode(text, nullptr, count);
    if (!valid(newRoot, nullptr, nullptr)) throw std::invalid_argument("Нарушен порядок BST");
    resetThread();
    root_ = std::move(newRoot);
    size_ = count;
}

#endif

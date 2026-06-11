#pragma once

/*
 * Project:
 *      CxxDojo (https://github.com/wo3kie/cpp-dojo)
 *
 * Author:
 *      Lukasz Czerwinski (https://www.lukaszczerwinski.pl/)
 */

#include <algorithm>
#include <memory>

#include <algorithm>
#include <concepts>
#include <functional>
#include <variant>

template<typename TKey, typename TValue = std::monostate, typename TCompare = std::less<TKey>>
struct AvlTree {
  struct _Node {
    TKey _key;
    TValue _value;
    
    int32_t _height;
    _Node* _parent;
    _Node* _left;
    _Node* _right;
  };

public:
  AvlTree() = default;

  AvlTree(TCompare comp)
      : _less(comp)
  {
  }

  ~AvlTree() {
    _destroy(_root);
  }

  AvlTree(AvlTree&& other) = delete;
  AvlTree(const AvlTree& other) = delete;
  AvlTree& operator=(AvlTree&& other) = delete;
  AvlTree& operator=(const AvlTree& other) = delete;

public:
  bool empty() const {
    return _root == nullptr;
  }

  bool insert(const TKey& key) requires(std::same_as<TValue, std::monostate>) {
    return insert(key, TValue{});
  }

  bool insert(const TKey& key, const TValue& value) {
    _Node* inserted = nullptr;
    _root = _insert(_root, key, value, inserted);
    return inserted != nullptr;
  }

  bool erase(const TKey& key) {
    bool erased = false;
    _root = _erase(_root, key, erased);
    return erased;
  }

  TValue* find(const TKey& key) {
    return const_cast<TValue*>(_find_value(_root, key));
  }

  const TValue* find(const TKey& key) const {
    return _find_value(_root, key);
  }

  bool contains(const TKey& key) const {
    return find(key) != nullptr;
  }

  TValue& operator[](const TKey& key) {
    _Node* inserted = nullptr;
    _root = _insert(_root, key, TValue{}, inserted);
    return inserted->_value;
  }

public:
  bool _check_validity(const _Node* node) const {
      if(node == nullptr) {
          return true;
      }

      if(node->_left != nullptr) {
          if(node->_left->_parent != node) {
              return false;
          }
          if(! _check_validity(node->_left)) {
              return false;
          }
      }

      if(node->_right != nullptr) {
          if(node->_right->_parent != node) {
              return false;
          }
          if(! _check_validity(node->_right)) {
              return false;
          }
      }

      return true;
  }

  bool check_validity() const {
      return _check_validity(_root);
  }

private:
  void _destroy(_Node* node) {
    if(node != nullptr) {
      _destroy(node->_left);
      _destroy(node->_right);
      delete node;
    }
  }

private:
  static int _height(_Node* node) {
    return (node == nullptr) ? (0) : (node->_height);
  }

  static void _update_height(_Node* node) {
    int hl = _height(node->_left);
    int hr = _height(node->_right);
    node->_height = (hl > hr ? hl : hr) + 1;
  }

  static int _balance_factor(_Node* node) {
    return _height(node->_left) - _height(node->_right);
  }

  static _Node* _rotate_right(_Node* node) {
    _Node* left = node->_left;
    _Node* leftRight = left->_right;

    left->_right = node;
    node->_left = leftRight;

    if(leftRight != nullptr) {
      leftRight->_parent = node;
    }

    left->_parent = node->_parent;
    node->_parent = left;

    _update_height(node);
    _update_height(left);

    return left;
  }

  static _Node* _rotate_left(_Node* node) {
    _Node* right = node->_right;
    _Node* rightLeft = right->_left;

    right->_left = node;
    node->_right = rightLeft;

    if(rightLeft != nullptr) {
      rightLeft->_parent = node;
    }

    right->_parent = node->_parent;
    node->_parent = right;

    _update_height(node);
    _update_height(right);

    return right;
  }

  static _Node* _rebalance(_Node* node) {
    if(node == nullptr) {
      return nullptr;
    }

    _update_height(node);
    int balance_factor = _balance_factor(node);

    if(balance_factor > 1) {
      if(_balance_factor(node->_left) < 0) {
        node->_left = _rotate_left(node->_left);
      }

      return _rotate_right(node);
    }

    if(balance_factor < -1) {
      if(_balance_factor(node->_right) > 0) {
        node->_right = _rotate_right(node->_right);
      }

      return _rotate_left(node);
    }

    return node;
  }

  static _Node* _min_node(_Node* node) {
    while(node->_left != nullptr) {
      node = node->_left;
    }

    return node;
  }

private:
  _Node* _insert(_Node* node, const TKey& key, const TValue& value, _Node*& inserted) {
    if(node == nullptr) {
      return (inserted = new _Node{key, value, 1, nullptr, nullptr, nullptr});
    }

    if(_less(key, node->_key)) {
      node->_left = _insert(node->_left, key, value, inserted);

      if(node->_left != nullptr) {
        node->_left->_parent = node;
      }
    } else if(_less(node->_key, key)) {
      node->_right = _insert(node->_right, key, value, inserted);

      if(node->_right != nullptr) {
        node->_right->_parent = node;
      }
    } else {
      return node;
    }

    return _rebalance(node);
  }

  _Node* _erase(_Node* node, const TKey& key, bool& erased) {
    if(node == nullptr) {
      return nullptr;
    }

    if(_less(key, node->_key)) {
      node->_left = _erase(node->_left, key, erased);
    } else if(_less(node->_key, key)) {
      node->_right = _erase(node->_right, key, erased);
    } else {
      if(node->_left == nullptr || node->_right == nullptr) {
        erased = true;
        _Node* child = (node->_left != nullptr) ? node->_left : node->_right;

        if(child != nullptr) {
          child->_parent = node->_parent;
        }

        delete node;
        return child;
      } else {
        _Node* minNode = _min_node(node->_right);
        node->_key = minNode->_key;
        node->_right = _erase(node->_right, minNode->_key, erased);
      }
    }

    return _rebalance(node);
  }

  const TValue* _find_value(const _Node* node, const TKey& key) const {
    while(node != nullptr) {
      if(_less(key, node->_key)) {
        node = node->_left;
      } else if(_less(node->_key, key)) {
        node = node->_right;
      } else {
        return &node->_value;
      }
    }

    return nullptr;
  }

private:
  _Node* _root = nullptr;
  TCompare _less;
};
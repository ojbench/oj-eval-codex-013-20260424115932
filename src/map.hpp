/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
   class Key,
   class T,
   class Compare = std::less <Key>
   > class map {
  public:
   /**
  * the internal type of data.
  * it should have a default constructor, a copy constructor.
  * You can use sjtu::map as value_type by typedef.
    */
   typedef pair<const Key, T> value_type;
   /**
  * see BidirectionalIterator at CppReference for help.
  *
  * if there is anything wrong throw invalid_iterator.
  *     like it = map.begin(); --it;
  *       or it = map.end(); ++end();
    */
   // Forward declaration for iterators
   class const_iterator;
  private:
   struct Node {
       value_type val;
       bool red; // true=red, false=black
       Node *p, *l, *r;
       explicit Node(const value_type &v) : val(v), red(true), p(nullptr), l(nullptr), r(nullptr) {}
   };
   Node *root = nullptr;
   size_t sz = 0;
   Compare comp;

   // Helper navigation
   static Node *min_node(Node *x) {
       if (!x) return nullptr;
       while (x->l) x = x->l;
       return x;
   }
   static Node *max_node(Node *x) {
       if (!x) return nullptr;
       while (x->r) x = x->r;
       return x;
   }
   static Node *successor(Node *x) {
       if (!x) return nullptr;
       if (x->r) return min_node(x->r);
       Node *y = x->p;
       while (y && x == y->r) { x = y; y = y->p; }
       return y;
   }
   static Node *predecessor(Node *x) {
       if (!x) return nullptr;
       if (x->l) return max_node(x->l);
       Node *y = x->p;
       while (y && x == y->l) { x = y; y = y->p; }
       return y;
   }

   // Rotations
   void rotate_left(Node *x) {
       Node *y = x->r;
       x->r = y->l;
       if (y->l) y->l->p = x;
       y->p = x->p;
       if (!x->p) root = y;
       else if (x == x->p->l) x->p->l = y; else x->p->r = y;
       y->l = x;
       x->p = y;
   }
   void rotate_right(Node *x) {
       Node *y = x->l;
       x->l = y->r;
       if (y->r) y->r->p = x;
       y->p = x->p;
       if (!x->p) root = y;
       else if (x == x->p->r) x->p->r = y; else x->p->l = y;
       y->r = x;
       x->p = y;
   }

   static bool is_red(Node *x) { return x && x->red; }
   static bool is_black(Node *x) { return !x || !x->red; }

   void insert_fix(Node *z) {
       while (is_red(z->p)) {
           Node *p = z->p;
           Node *g = p->p;
           if (!g) break;
           if (p == g->l) {
               Node *u = g->r;
               if (is_red(u)) { p->red = false; u->red = false; g->red = true; z = g; }
               else {
                   if (z == p->r) { z = p; rotate_left(z); p = z->p; g = p ? p->p : nullptr; if (!g) break; }
                   p->red = false; g->red = true; rotate_right(g);
               }
           } else {
               Node *u = g->l;
               if (is_red(u)) { p->red = false; u->red = false; g->red = true; z = g; }
               else {
                   if (z == p->l) { z = p; rotate_right(z); p = z->p; g = p ? p->p : nullptr; if (!g) break; }
                   p->red = false; g->red = true; rotate_left(g);
               }
           }
       }
       if (root) root->red = false;
   }

   void transplant(Node *u, Node *v) {
       if (!u->p) root = v;
       else if (u == u->p->l) u->p->l = v; else u->p->r = v;
       if (v) v->p = u->p;
   }

   void erase_fix(Node *x, Node *x_parent) {
       // x may be nullptr; use x_parent to navigate when needed
       while ((x != root) && is_black(x)) {
           if (x == (x_parent ? x_parent->l : nullptr)) {
               Node *w = x_parent ? x_parent->r : nullptr;
               if (is_red(w)) { w->red = false; if (x_parent) x_parent->red = true; rotate_left(x_parent); w = x_parent ? x_parent->r : nullptr; }
               if (is_black(w ? w->l : nullptr) && is_black(w ? w->r : nullptr)) {
                   if (w) w->red = true; x = x_parent; x_parent = x ? x->p : nullptr;
               } else {
                   if (is_black(w ? w->r : nullptr)) { if (w && w->l) w->l->red = false; if (w) w->red = true; rotate_right(w); w = x_parent ? x_parent->r : nullptr; }
                   if (w) w->red = x_parent ? x_parent->red : false;
                   if (x_parent) x_parent->red = false;
                   if (w && w->r) w->r->red = false;
                   rotate_left(x_parent);
                   x = root; x_parent = nullptr;
               }
           } else {
               Node *w = x_parent ? x_parent->l : nullptr;
               if (is_red(w)) { w->red = false; if (x_parent) x_parent->red = true; rotate_right(x_parent); w = x_parent ? x_parent->l : nullptr; }
               if (is_black(w ? w->r : nullptr) && is_black(w ? w->l : nullptr)) {
                   if (w) w->red = true; x = x_parent; x_parent = x ? x->p : nullptr;
               } else {
                   if (is_black(w ? w->l : nullptr)) { if (w && w->r) w->r->red = false; if (w) w->red = true; rotate_left(w); w = x_parent ? x_parent->l : nullptr; }
                   if (w) w->red = x_parent ? x_parent->red : false;
                   if (x_parent) x_parent->red = false;
                   if (w && w->l) w->l->red = false;
                   rotate_right(x_parent);
                   x = root; x_parent = nullptr;
               }
           }
       }
       if (x) x->red = false;
   }

   Node *find_node(const Key &key) const {
       Node *cur = root;
       while (cur) {
           if (comp(key, cur->val.first)) cur = cur->l;
           else if (comp(cur->val.first, key)) cur = cur->r;
           else return cur;
       }
       return nullptr;
   }

   void destroy(Node *x) {
        if (!x) return;
        destroy(x->l);
        destroy(x->r);
        delete x;
   }

  public:
   class iterator {
      private:
       const map *owner = nullptr;
       Node *ptr = nullptr;
       friend class map;
       friend class const_iterator;
      public:
       iterator() = default;
       iterator(const iterator &) = default;
       iterator operator++(int) { iterator t = *this; ++(*this); return t; }
       iterator &operator++() {
           if (!owner) throw invalid_iterator();
           if (ptr == nullptr) throw invalid_iterator();
           Node *n = successor(ptr);
           if (!n) { ptr = nullptr; return *this; }
           ptr = n; return *this;
       }
       iterator operator--(int) { iterator t = *this; --(*this); return t; }
       iterator &operator--() {
           if (!owner) throw invalid_iterator();
           if (owner->sz == 0) throw invalid_iterator();
           if (ptr == nullptr) { ptr = max_node(owner->root); return *this; }
           Node *n = predecessor(ptr);
           if (!n) throw invalid_iterator();
           ptr = n; return *this;
       }
       value_type &operator*() const { if (!ptr) throw invalid_iterator(); return ptr->val; }
       value_type *operator->() const noexcept { return &(**this); }
       bool operator==(const iterator &rhs) const { return owner == rhs.owner && ptr == rhs.ptr; }
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
       bool operator==(const const_iterator &rhs) const { return owner == rhs.owner && ptr == rhs.ptr; }
       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
   };

   class const_iterator {
      private:
       const map *owner = nullptr;
       const Node *ptr = nullptr;
       friend class map;
       friend class iterator;
      public:
       const_iterator() = default;
       const_iterator(const const_iterator &) = default;
       const_iterator(const iterator &it) { owner = it.owner; ptr = it.ptr; }
       const_iterator operator++(int) { const_iterator t = *this; ++(*this); return t; }
       const_iterator &operator++() {
           if (!owner) throw invalid_iterator();
           if (ptr == nullptr) throw invalid_iterator();
           const Node *n = successor(const_cast<Node*>(ptr));
           if (!n) { ptr = nullptr; return *this; }
           ptr = n; return *this;
       }
       const_iterator operator--(int) { const_iterator t = *this; --(*this); return t; }
       const_iterator &operator--() {
           if (!owner) throw invalid_iterator();
           if (owner->sz == 0) throw invalid_iterator();
           if (ptr == nullptr) { ptr = max_node(owner->root); return *this; }
           const Node *n = predecessor(const_cast<Node*>(ptr));
           if (!n) throw invalid_iterator();
           ptr = n; return *this;
       }
       const value_type &operator*() const { if (!ptr) throw invalid_iterator(); return ptr->val; }
       const value_type *operator->() const noexcept { return &(**this); }
       bool operator==(const const_iterator &rhs) const { return owner == rhs.owner && ptr == rhs.ptr; }
       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
       bool operator==(const iterator &rhs) const { return owner == rhs.owner && ptr == rhs.ptr; }
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
   };

   

   /**
  * TODO two constructors
    */
   map() : root(nullptr), sz(0), comp(Compare()) {}

   map(const map &other) : root(nullptr), sz(0), comp(other.comp) {
       // Copy by in-order insertion to preserve order and levels rebuilt
       for (const_iterator it = other.cbegin(); it != other.cend(); ++it) {
           insert(*it);
       }
   }

   /**
  * TODO assignment operator
    */
   map &operator=(const map &other) {
       if (this == &other) return *this;
       clear();
       comp = other.comp;
       for (const_iterator it = other.cbegin(); it != other.cend(); ++it) insert(*it);
       return *this;
   }

   /**
  * TODO Destructors
    */
   ~map() { clear(); }

   /**
  * TODO
  * access specified element with bounds checking
  * Returns a reference to the mapped value of the element with key equivalent to key.
  * If no such element exists, an exception of type `index_out_of_bound'
    */
   T &at(const Key &key) {
       Node *n = find_node(key);
       if (!n) throw index_out_of_bound();
       return n->val.second;
   }

   const T &at(const Key &key) const {
       Node *n = find_node(key);
       if (!n) throw index_out_of_bound();
       return n->val.second;
   }

   /**
  * TODO
  * access specified element
  * Returns a reference to the value that is mapped to a key equivalent to key,
  *   performing an insertion if such key does not already exist.
    */
   T &operator[](const Key &key) {
       auto res = insert(value_type(key, T()));
       return (*res.first).second;
   }

   /**
  * behave like at() throw index_out_of_bound if such key does not exist.
    */
   const T &operator[](const Key &key) const {
       Node *n = find_node(key);
       if (!n) throw index_out_of_bound();
       return n->val.second;
   }

   /**
  * return a iterator to the beginning
    */
   iterator begin() { iterator it; it.owner = this; it.ptr = min_node(root); return it; }
   const_iterator cbegin() const { const_iterator it; it.owner = this; it.ptr = min_node(root); return it; }

   /**
  * return a iterator to the end
  * in fact, it returns past-the-end.
    */
   iterator end() { iterator it; it.owner = this; it.ptr = nullptr; return it; }
   const_iterator cend() const { const_iterator it; it.owner = this; it.ptr = nullptr; return it; }

   /**
  * checks whether the container is empty
  * return true if empty, otherwise false.
    */
   bool empty() const { return sz == 0; }

   /**
  * returns the number of elements.
    */
   size_t size() const { return sz; }

   /**
  * clears the contents
    */
   void clear() {
       destroy(root);
       root = nullptr;
       sz = 0;
   }

   /**
  * insert an element.
  * return a pair, the first of the pair is
  *   the iterator to the new element (or the element that prevented the insertion),
  *   the second one is true if insert successfully, or false.
    */
   pair<iterator, bool> insert(const value_type &value) {
       Node *y = nullptr;
       Node *x = root;
       while (x) {
           y = x;
           if (comp(value.first, x->val.first)) x = x->l;
           else if (comp(x->val.first, value.first)) x = x->r;
           else { iterator it; it.owner = this; it.ptr = x; return pair<iterator, bool>(it, false); }
       }
       Node *z = new Node(value);
       z->p = y;
       if (!y) root = z;
       else if (comp(z->val.first, y->val.first)) y->l = z; else y->r = z;
       insert_fix(z);
       sz++;
       iterator it; it.owner = this; it.ptr = z; return pair<iterator, bool>(it, true);
   }

   /**
  * erase the element at pos.
  *
  * throw if pos pointed to a bad element (pos == this->end() || pos points an element out of this)
    */
   void erase(iterator pos) {
       if (pos.owner != this || pos.ptr == nullptr) throw invalid_iterator();
       Node *z = pos.ptr;
       Node *y = z;
       Node *x = nullptr;
       Node *x_parent = nullptr;
       bool y_original_red = y->red;
       if (!z->l) { x = z->r; x_parent = z->p; transplant(z, z->r); }
       else if (!z->r) { x = z->l; x_parent = z->p; transplant(z, z->l); }
       else {
           y = min_node(z->r);
           y_original_red = y->red;
           x = y->r;
           if (y->p == z) { if (x) x->p = y; x_parent = y; }
           else {
               transplant(y, y->r);
               y->r = z->r; if (y->r) y->r->p = y;
               x_parent = y->p; // after transplant, x's parent was y->p
           }
           transplant(z, y);
           y->l = z->l; if (y->l) y->l->p = y;
           y->red = z->red;
       }
       delete z;
       sz--;
       if (!y_original_red) erase_fix(x, x_parent);
   }

   /**
  * Returns the number of elements with key
  *   that compares equivalent to the specified argument,
  *   which is either 1 or 0
  *     since this container does not allow duplicates.
  * The default method of check the equivalence is !(a < b || b > a)
    */
   size_t count(const Key &key) const { return find_node(key) ? 1 : 0; }

   /**
  * Finds an element with key equivalent to key.
  * key value of the element to search for.
  * Iterator to an element with key equivalent to key.
  *   If no such element is found, past-the-end (see end()) iterator is returned.
    */
   iterator find(const Key &key) { iterator it; it.owner = this; it.ptr = find_node(key); return it; }
   const_iterator find(const Key &key) const { const_iterator it; it.owner = this; it.ptr = find_node(key); return it; }
};

}

#endif

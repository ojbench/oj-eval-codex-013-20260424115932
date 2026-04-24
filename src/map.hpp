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
   class const_iterator;
   class iterator {
      private:
       /**
    * TODO add data members
    *   just add whatever you want.
        */
       const map *owner = nullptr;
       struct Node *ptr = nullptr;
       friend class map;
       friend class const_iterator;
      public:
       iterator() = default;

       iterator(const iterator &other) = default;

       /**
    * TODO iter++
        */
       iterator operator++(int) {
           iterator tmp = *this;
           ++(*this);
           return tmp;
       }

       /**
    * TODO ++iter
        */
       iterator &operator++() {
           if (owner == nullptr) throw invalid_iterator();
           if (ptr == nullptr) throw invalid_iterator();
           ptr = ptr->next;
           return *this;
       }

       /**
    * TODO iter--
        */
       iterator operator--(int) {
           iterator tmp = *this;
           --(*this);
           return tmp;
       }

       /**
    * TODO --iter
        */
        iterator &operator--() {
            if (owner == nullptr) throw invalid_iterator();
            if (owner->sz == 0) throw invalid_iterator();
            if (ptr == nullptr) {
                // end() -- should go to last element if not empty
                ptr = owner->max_node();
                return *this;
            }
            if (ptr->prev == nullptr) throw invalid_iterator();
            ptr = ptr->prev;
            return *this;
        }

       /**
    * a operator to check whether two iterators are same (pointing to the same memory).
        */
       value_type &operator*() const {
           if (ptr == nullptr) throw invalid_iterator();
           return ptr->val;
       }

       bool operator==(const iterator &rhs) const {
           return owner == rhs.owner && ptr == rhs.ptr;
       }

       bool operator==(const const_iterator &rhs) const;

       /**
    * some other operator for iterator.
        */
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }

       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }

       /**
    * for the support of it->first.
    * See <http://kelvinh.github.io/blog/2013/11/20/overloading-of-member-access-operator-dash-greater-than-symbol-in-cpp/> for help.
        */
       value_type *operator->() const noexcept { return &(**this); }
   };
   class const_iterator {
       // it should has similar member method as iterator.
       //  and it should be able to construct from an iterator.
      private:
       // data members.
       const map *owner = nullptr;
       const struct Node *ptr = nullptr;
       friend class map;
      public:
       const_iterator() = default;

       const_iterator(const const_iterator &other) = default;

       const_iterator(const iterator &other) {
           owner = other.owner;
           ptr = other.ptr;
       }
       // And other methods in iterator.
       // And other methods in iterator.
       // And other methods in iterator.
       const_iterator operator++(int) { const_iterator t = *this; ++(*this); return t; }
       const_iterator &operator++() {
           if (owner == nullptr) throw invalid_iterator();
           if (ptr == nullptr) throw invalid_iterator();
           ptr = ptr->next;
           return *this;
       }
       const_iterator operator--(int) { const_iterator t = *this; --(*this); return t; }
       const_iterator &operator--() {
           if (owner == nullptr) throw invalid_iterator();
           if (owner->sz == 0) throw invalid_iterator();
           if (ptr == nullptr) { ptr = owner->max_node(); return *this; }
           if (ptr->prev == nullptr) throw invalid_iterator();
           ptr = ptr->prev;
           return *this;
       }
       const value_type &operator*() const { if (ptr == nullptr) throw invalid_iterator(); return ptr->val; }
       const value_type *operator->() const noexcept { return &(**this); }
       bool operator==(const const_iterator &rhs) const { return owner == rhs.owner && ptr == rhs.ptr; }
       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
       bool operator==(const iterator &rhs) const { return owner == rhs.owner && ptr == rhs.ptr; }
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
   };

   inline bool iterator::operator==(const const_iterator &rhs) const {
       return owner == rhs.owner && ptr == rhs.ptr;
   }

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
       const Node *n = find_node_const(key);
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
       return res.first.ptr->val.second;
   }

   /**
  * behave like at() throw index_out_of_bound if such key does not exist.
    */
   const T &operator[](const Key &key) const {
       const Node *n = find_node_const(key);
       if (!n) throw index_out_of_bound();
       return n->val.second;
   }

   /**
  * return a iterator to the beginning
    */
   iterator begin() {
       iterator it; it.owner = this; it.ptr = min_node(); return it;
   }

   const_iterator cbegin() const {
       const_iterator it; it.owner = this; it.ptr = min_node(); return it;
   }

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
       // Post-order delete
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
       // Check existing
       Node *parent = nullptr;
       Node *cur = root;
       while (cur) {
           parent = cur;
           if (comp(value.first, cur->val.first)) cur = cur->l;
           else if (comp(cur->val.first, value.first)) cur = cur->r;
           else {
               iterator it; it.owner = this; it.ptr = cur; return pair<iterator, bool>(it, false);
           }
       }
       Node *n = new Node(value);
       n->parent = parent;
       if (!parent) root = n;
       else if (comp(value.first, parent->val.first)) parent->l = n;
       else parent->r = n;
       // link prev/next
       Node *pred = predecessor_from(value.first);
       Node *succ = successor_from(value.first);
       n->prev = pred; n->next = succ;
       if (pred) pred->next = n; else head = n;
       if (succ) succ->prev = n; else tail = n;
       // AA-tree fixup upwards from n
       root = insert_fixup(root, n);
       sz++;
       iterator it; it.owner = this; it.ptr = n; return pair<iterator, bool>(it, true);
   }

   /**
  * erase the element at pos.
  *
  * throw if pos pointed to a bad element (pos == this->end() || pos points an element out of this)
    */
   void erase(iterator pos) {
       if (pos.owner != this || pos.ptr == nullptr) throw invalid_iterator();
       Node *target = pos.ptr;
       // unlink from iteration chain
       if (target->prev) target->prev->next = target->next; else head = target->next;
       if (target->next) target->next->prev = target->prev; else tail = target->prev;
       // remove from AA-tree
       root = erase_node(root, target->val.first);
       // target memory freed inside erase_node
       sz--;
   }

   /**
  * Returns the number of elements with key
  *   that compares equivalent to the specified argument,
  *   which is either 1 or 0
  *     since this container does not allow duplicates.
  * The default method of check the equivalence is !(a < b || b > a)
    */
   size_t count(const Key &key) const { return find_node_const(key) ? 1 : 0; }

   /**
  * Finds an element with key equivalent to key.
  * key value of the element to search for.
  * Iterator to an element with key equivalent to key.
  *   If no such element is found, past-the-end (see end()) iterator is returned.
    */
   iterator find(const Key &key) {
       iterator it; it.owner = this; it.ptr = find_node(key); return it;
   }

   const_iterator find(const Key &key) const {
       const_iterator it; it.owner = this; it.ptr = find_node_const(key); return it;
   }
  private:
   struct Node {
       value_type val;
       int level;
       Node *l, *r, *parent;
       Node *prev, *next;
       Node(const value_type &v) : val(v), level(1), l(nullptr), r(nullptr), parent(nullptr), prev(nullptr), next(nullptr) {}
   };
   Node *root = nullptr;
   size_t sz = 0;
   Compare comp;
   Node *head = nullptr; // smallest
   Node *tail = nullptr; // largest

   Node *min_node() const { return head; }
   Node *max_node() const { return tail; }

   static int level(Node *x) { return x ? x->level : 0; }

   Node *rotate_left(Node *x) {
       Node *y = x->r;
       x->r = y->l;
       if (y->l) y->l->parent = x;
       y->l = x;
       y->parent = x->parent;
       x->parent = y;
       // fix parent child link externally by caller
       return y;
   }

   Node *rotate_right(Node *x) {
       Node *y = x->l;
       x->l = y->r;
       if (y->r) y->r->parent = x;
       y->r = x;
       y->parent = x->parent;
       x->parent = y;
       return y;
   }

   Node *skew(Node *x) {
       if (!x || !x->l) return x;
       if (level(x->l) == x->level) {
           Node *y = rotate_right(x);
           // connect y to its parent in tree rebuild path by caller
           // levels unchanged
           return y;
       }
       return x;
   }

   Node *split(Node *x) {
       if (!x || !x->r || !x->r->r) return x;
       if (level(x->r->r) == x->level) {
           Node *y = rotate_left(x);
           y->level++;
           return y;
       }
       return x;
   }

   Node *insert_fixup(Node *cur_root, Node *n) {
       // Rebuild path from root recursively applying skew/split
       // We'll implement recursive insert returning new subtree root
       // But we already linked n in place; to apply balancing, reconstruct via rebuilding function
       return rebuild(cur_root);
   }

   Node *rebuild(Node *x) {
       if (!x) return x;
       // Recurse
       x->l = rebuild(x->l);
       if (x->l) x->l->parent = x;
       x->r = rebuild(x->r);
       if (x->r) x->r->parent = x;
       x = skew(x);
       if (x->r) x->r = skew(x->r);
       if (x->r && x->r->r) x->r->r = skew(x->r->r);
       x = split(x);
       if (x->r) x->r = split(x->r);
       return x;
   }

   Node *erase_node(Node *x, const Key &key) {
       if (!x) return x;
       if (comp(key, x->val.first)) x->l = erase_node(x->l, key);
       else if (comp(x->val.first, key)) x->r = erase_node(x->r, key);
       else {
           // Found node x to delete
           if (!x->l && !x->r) {
               delete x; return nullptr;
           } else if (!x->l) {
               Node *rt = x->r; rt->parent = x->parent; delete x; x = rt;
           } else if (!x->r) {
               Node *rt = x->l; rt->parent = x->parent; delete x; x = rt;
           } else {
               // Replace with successor
               Node *s = x->r;
               while (s->l) s = s->l;
               x->val.second = s->val.second; // keep key constant, move value only
               // Need to actually remove successor node and also fix linkage already removed earlier by caller
               x->r = erase_node(x->r, s->val.first);
           }
       }
       // Decrease level if necessary
       int should = std::min(level(x->l), level(x->r)) + 1;
       if (should < x->level) {
           x->level = should;
           if (level(x->r) > should) x->r->level = should;
       }
       x = skew(x);
       if (x->r) x->r = skew(x->r);
       if (x->r && x->r->r) x->r->r = skew(x->r->r);
       x = split(x);
       if (x->r) x->r = split(x->r);
       if (x->l) x->l->parent = x;
       if (x->r) x->r->parent = x;
       return x;
   }

   Node *find_node(const Key &key) {
       Node *cur = root;
       while (cur) {
           if (comp(key, cur->val.first)) cur = cur->l;
           else if (comp(cur->val.first, key)) cur = cur->r;
           else return cur;
       }
       return nullptr;
   }
   const Node *find_node_const(const Key &key) const {
       const Node *cur = root;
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

   Node *predecessor_from(const Key &key) const {
       Node *cur = root;
       Node *res = nullptr;
       while (cur) {
           if (comp(cur->val.first, key)) { res = cur; cur = cur->r; }
           else cur = cur->l;
       }
       return res;
   }
   Node *successor_from(const Key &key) const {
       Node *cur = root;
       Node *res = nullptr;
       while (cur) {
           if (comp(key, cur->val.first)) { res = cur; cur = cur->l; }
           else cur = cur->r;
       }
       return res;
   }
};

}

#endif

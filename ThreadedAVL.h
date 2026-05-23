#ifndef THREADED_AVL_H
#define THREADED_AVL_H

#include "AVL.h"



// =======================
// ThreadedAVL (SKELETON - BONUS)
// =======================
// TODO (bonus):
// - Add inorder threading (prev/next) to support O(1) next/previous navigation.
// - ThreadedAVL inherits AVL and uses hooks to maintain threads.
// - Rotation does NOT change inorder order, so threading is updated mainly in insert/erase hooks.

template <typename K, typename V>
class ThreadedAVL : public AVL<K, V> {
private:
    using Base = AVL<K, V>;
    using AVLNode = typename Base::Node;

    struct TNode : public AVLNode {
        TNode* prev;
        TNode* next;

        TNode(const K& k, const V& v)
            : AVLNode(k, v), prev(nullptr), next(nullptr) {}
    };

    TNode* head_; // smallest
    TNode* tail_; // largest

public:
    class Iterator {
        friend class ThreadedAVL<K, V>;
        TNode* p_;
        explicit Iterator(TNode* p) : p_(p) {}
    public:
        Iterator() : p_(nullptr) {}

        bool operator==(const Iterator& other) const { return p_ == other.p_; }
        bool operator!=(const Iterator& other) const { return p_ != other.p_; }

        // TODO: O(1) move using next/prev
        Iterator& operator++() { if (p_) p_ = p_->next; return *this; }
        Iterator& operator--() { if (p_) p_ = p_->prev; return *this; }

        const K& key() const { return p_->key; }
        V& value() { return p_->value; }
        const V& value() const { return p_->value; }
        bool isNull() const { return p_ == nullptr; }
    };

public:
    ThreadedAVL() : Base(), head_(nullptr), tail_(nullptr) {}
    ~ThreadedAVL() override { this->clear(); }

    std::list<K> ascendingList() const override {
        std::list<K> res;
        TNode* curr = head_;
        while (curr) {
            res.push_back(curr->key);
            curr = curr->next;
        }
        return res;
    }

    std::list<K> descendingList() const override {
        std::list<K> res;
        TNode* curr = tail_;
        while (curr) {
            res.push_back(curr->key);
            curr = curr->prev;
        }
        return res;
    }

    void clear() override {
        Base::clear();
        head_ = tail_ = nullptr;
    }

    TNode* getHead() const { return head_; }
    TNode* getTail() const { return tail_; }

    Iterator beginIt() { return Iterator(head_); }
    Iterator endIt() { return Iterator(nullptr); }
    Iterator rbeginIt() { return Iterator(tail_); }

    Iterator findIt(const K& key) {
        AVLNode* curr = this->pRoot;
        while (curr) {
            if (key < curr->key) curr = curr->pLeft;
            else if (key > curr->key) curr = curr->pRight;
            else return Iterator(static_cast<TNode*>(curr));
        }
        return Iterator(nullptr);
    }

protected:
    AVLNode* createNode(const K& key, const V& value) override {
        return new TNode(key, value);
    }

    void onInserted(AVLNode* newNode,
                    AVLNode* pred,
                    AVLNode* succ) override {
        TNode* tNew = static_cast<TNode*>(newNode);
        TNode* tPred = static_cast<TNode*>(pred);
        TNode* tSucc = static_cast<TNode*>(succ);

        tNew->prev = tPred;
        tNew->next = tSucc;

        if (tPred) tPred->next = tNew;
        else head_ = tNew;

        if (tSucc) tSucc->prev = tNew;
        else tail_ = tNew;
    }

    void onErasing(AVLNode* delNode,
                   AVLNode* pred,
                   AVLNode* succ) override {
        TNode* tDel = static_cast<TNode*>(delNode);
        TNode* tPred = static_cast<TNode*>(pred);
        TNode* tSucc = static_cast<TNode*>(succ);

        if (tPred) tPred->next = tSucc;
        else head_ = tSucc;

        if (tSucc) tSucc->prev = tPred;
        else tail_ = tPred;

        tDel->prev = tDel->next = nullptr;
    }

    void onReplaceBySuccessor(AVLNode* target,
                              AVLNode* successor,
                              AVLNode* successorNext) override {
        TNode* tSucc = static_cast<TNode*>(successor);
        TNode* tTarget = static_cast<TNode*>(target);
        
        TNode* tPred = tSucc->prev; // This is actually tTarget physically
        TNode* tNext = tSucc->next; // This is actually successorNext physically

        if (tPred) tPred->next = tNext;
        else head_ = tNext;

        if (tNext) tNext->prev = tPred;
        else tail_ = tPred;
        
        tSucc->prev = tSucc->next = nullptr;
    }
};

#endif /* THREADED_AVL_H */

#ifndef AVL_H
#define AVL_H

#include "IBST.h"


template <typename K, typename V>
class AVL : public IBST<K, V> {
public:
    struct Node {
        K key;
        V value;

        int bfactor; 
        int height; // Thêm chiều cao để tính toán O(1)

        Node* pLeft;
        Node* pRight;

        Node(const K& k, const V& v)
            : key(k), value(v), bfactor(0), height(1),
              pLeft(nullptr), pRight(nullptr) {}

        virtual ~Node() = default;

        int balance() const { return bfactor; }

        // Default formatter must compile for any K,V.
        static std::string defaultEntry2Str(const K& /*k*/, const V& /*v*/) {
            // Do not use operator<< to avoid compilation errors on std::pair etc.
            return "<entry>";
        }

        std::string toString(std::string (*entry2str)(const K&, const V&) = nullptr) const {
            auto entryStr = [&](const K& kk, const V& vv) -> std::string {
                return entry2str ? entry2str(kk, vv) : defaultEntry2Str(kk, vv);
            };

            std::ostringstream out;
            // AVL luôn in kèm balance cho debug
            if (!pLeft && !pRight) {
                out << "[" << entryStr(key, value) << ":" << balance() << "]";
            }
            else if (!pLeft && pRight) {
                out << " (" << entryStr(key, value) << ":" << balance()
                    << "[.]" << pRight->toString(entry2str) << ")";
            }
            else if (pLeft && !pRight) {
                out << " (" << entryStr(key, value) << ":" << balance()
                    << pLeft->toString(entry2str) << "[.]" << ")";
            }
            else {
                out << " (" << entryStr(key, value) << ":" << balance()
                    << pLeft->toString(entry2str)
                    << pRight->toString(entry2str)
                    << ") ";
            }
            return out.str();
        }
    };

protected:
    Node* pRoot;
    int _size = 0;

    int getHeight(Node* node) const {
        return node ? node->height : 0;
    }

    void updateBalance(Node* node) {
        if (!node) return;
        node->height = 1 + std::max(getHeight(node->pLeft), getHeight(node->pRight));
        node->bfactor = getHeight(node->pLeft) - getHeight(node->pRight);
    }

    Node* rotateRight(Node* y) {
        Node* x = y->pLeft;
        Node* T2 = x->pRight;
        x->pRight = y;
        y->pLeft = T2;
        updateBalance(y);
        updateBalance(x);
        return x;
    }

    Node* rotateLeft(Node* x) {
        Node* y = x->pRight;
        Node* T2 = y->pLeft;
        y->pLeft = x;
        x->pRight = T2;
        updateBalance(x);
        updateBalance(y);
        return y;
    }

    Node* balanceNode(Node* node) {
        updateBalance(node);
        
        // Left heavy
        if (node->bfactor > 1) {
            // LL Case
            if (node->pLeft && node->pLeft->bfactor >= 0) {
                return rotateRight(node);
            } 
            // LR Case
            else {
                node->pLeft = rotateLeft(node->pLeft);
                return rotateRight(node);
            }
        }
        
        // Right heavy
        if (node->bfactor < -1) {
            // RR Case
            if (node->pRight && node->pRight->bfactor <= 0) {
                return rotateLeft(node);
            } 
            // RL Case
            else {
                node->pRight = rotateRight(node->pRight);
                return rotateLeft(node);
            }
        }
        return node;
    }

    Node* insertHelper(Node* node, const K& key, const V& value, Node* pred, Node* succ, bool& added) {
        if (!node) {
            Node* newNode = createNode(key, value);
            onInserted(newNode, pred, succ);
            added = true;
            _size++;
            return newNode;
        }

        if (key < node->key) {
            node->pLeft = insertHelper(node->pLeft, key, value, pred, node, added);
        } else if (key > node->key) {
            node->pRight = insertHelper(node->pRight, key, value, node, succ, added);
        } else {
            added = false;
            return node;
        }

        if (added) {
            return balanceNode(node);
        }
        return node;
    }

    Node* getMinNode(Node* node) const {
        Node* current = node;
        while (current && current->pLeft)
            current = current->pLeft;
        return current;
    }

    Node* getMaxNode(Node* node) const {
        Node* current = node;
        while (current && current->pRight)
            current = current->pRight;
        return current;
    }

    void findPredSucc(Node* root, const K& targetKey, Node*& pred, Node*& succ) const {
        pred = nullptr;
        succ = nullptr;
        Node* curr = root;
        while (curr) {
            if (curr->key == targetKey) {
                if (curr->pLeft) pred = getMaxNode(curr->pLeft);
                if (curr->pRight) succ = getMinNode(curr->pRight);
                break;
            } else if (targetKey < curr->key) {
                succ = curr;
                curr = curr->pLeft;
            } else {
                pred = curr;
                curr = curr->pRight;
            }
        }
    }

    Node* eraseHelper(Node* node, const K& key, bool& removed, bool isRecursiveCall = false) {
        if (!node) return node;

        if (key < node->key) {
            node->pLeft = eraseHelper(node->pLeft, key, removed, isRecursiveCall);
        } else if (key > node->key) {
            node->pRight = eraseHelper(node->pRight, key, removed, isRecursiveCall);
        } else {
            if (!removed) removed = true;

            if (!node->pLeft || !node->pRight) {
                if (!isRecursiveCall) {
                    Node* pred = nullptr;
                    Node* succ = nullptr;
                    findPredSucc(this->pRoot, node->key, pred, succ);
                    onErasing(node, pred, succ);
                }
                
                Node* temp = node->pLeft ? node->pLeft : node->pRight;
                if (!temp) {
                    delete node;
                    node = nullptr;
                } else {
                    Node* delNode = node;
                    node = temp;
                    delete delNode;
                }
            } else {
                Node* succNode = getMinNode(node->pRight);
                Node* succPred = nullptr;
                Node* succNext = nullptr;
                findPredSucc(this->pRoot, succNode->key, succPred, succNext);
                
                if (!isRecursiveCall) {
                    onReplaceBySuccessor(node, succNode, succNext);
                }
                
                K holdKey = succNode->key;
                V holdVal = succNode->value;

                node->pRight = eraseHelper(node->pRight, succNode->key, removed, true);

                node->key = holdKey;
                node->value = holdVal;
            }
        }

        if (!node) return node;
        return balanceNode(node);
    }

    void clearHelper(Node* node) {
        if (!node) return;
        clearHelper(node->pLeft);
        clearHelper(node->pRight);
        delete node;
    }

    void ascendingHelper(Node* node, std::list<K>& list) const {
        if (!node) return;
        ascendingHelper(node->pLeft, list);
        list.push_back(node->key);
        ascendingHelper(node->pRight, list);
    }

    void descendingHelper(Node* node, std::list<K>& list) const {
        if (!node) return;
        descendingHelper(node->pRight, list);
        list.push_back(node->key);
        descendingHelper(node->pLeft, list);
    }

protected:
    // =======================
    // Hooks for ThreadedAVL
    // =======================
    virtual void onInserted(Node* /*newNode*/, Node* /*pred*/, Node* /*succ*/) {}
    virtual void onErasing(Node* /*delNode*/, Node* /*pred*/, Node* /*succ*/) {}
    virtual void onReplaceBySuccessor(Node* /*target*/, Node* /*successor*/, Node* /*successorNext*/) {}

    // Factory for subclasses to create extended node types
    virtual Node* createNode(const K& key, const V& value) { return new Node(key, value); }

public:
    AVL() : pRoot(nullptr), _size(0) {}
    virtual ~AVL() { clear(); }

    bool insert(const K& key, const V& value) override {
        bool added = false;
        pRoot = insertHelper(pRoot, key, value, nullptr, nullptr, added);
        return added;
    }

    bool erase(const K& key) override {
        bool removed = false;
        pRoot = eraseHelper(pRoot, key, removed, false);
        if (removed) _size--;
        return removed;
    }

    V* find(const K& key) override {
        Node* curr = pRoot;
        while (curr) {
            if (key < curr->key) curr = curr->pLeft;
            else if (key > curr->key) curr = curr->pRight;
            else return &(curr->value);
        }
        return nullptr;
    }

    bool contains(const K& key) const override {
        Node* curr = pRoot;
        while (curr) {
            if (key < curr->key) curr = curr->pLeft;
            else if (key > curr->key) curr = curr->pRight;
            else return true;
        }
        return false;
    }

    int size() const override {
        return _size;
    }

    bool empty() const override {
        return _size == 0;
    }

    void clear() override {
        clearHelper(pRoot);
        pRoot = nullptr;
        _size = 0;
    }

    int height() const override {
        return getHeight(pRoot);
    }

    std::list<K> ascendingList() const override {
        std::list<K> res;
        ascendingHelper(pRoot, res);
        return res;
    }

    std::list<K> descendingList() const override {
        std::list<K> res;
        descendingHelper(pRoot, res);
        return res;
    }

    std::string toString(std::string (*entry2str)(const K&, const V&) = nullptr) const override {
        if (!pRoot) return "(NULL)";
        return pRoot->toString(entry2str);
    }
};

#endif /* AVL_H */

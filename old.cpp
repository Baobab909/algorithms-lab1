#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <filesystem>

using namespace std;
struct Node {
    string key;
    uint64_t value;
    bool red;
    Node* left;
    Node* right;
    Node* parent;
    Node(const string& k, uint64_t v) {
        key = k;
        value = v;
        red = true;
        left = nullptr;
        right = nullptr;
        parent = nullptr;
    }
};

bool isRed(Node* p) {
    return p != nullptr && p->red;
}

void rotateLeft(Node*& root, Node* p) {
    Node* q = p->right;
    p->right = q->left;
    if (q->left != nullptr)
        q->left->parent = p;
    q->parent = p->parent;
    if (p->parent == nullptr)
        root = q;
    else if (p == p->parent->left)
        p->parent->left = q;
    else
        p->parent->right = q;
    q->left = p;
    p->parent = q;
}

void rotateRight(Node*& root, Node* p) {
    Node* q = p->left;
    p->left = q->right;
    if (q->right != nullptr)
        q->right->parent = p;
    q->parent = p->parent;
    if (p->parent == nullptr)
        root = q;
    else if (p == p->parent->left)
        p->parent->left = q;
    else
        p->parent->right = q;
    q->right = p;
    p->parent = q;
}

Node* findNode(Node* p, const string& key) {
    while (p != nullptr) {
        if (key == p->key)
            return p;
        if (key < p->key)
            p = p->left;
        else
            p = p->right;
    }
    return nullptr;
}

void fixInsert(Node*& root, Node* p) {
    while (p != root && isRed(p->parent)) {
        Node* parent = p->parent;
        Node* grandparent = parent->parent;
        if (parent == grandparent->left) {
            Node* uncle = grandparent->right;
            if (isRed(uncle)) {
                parent->red = false;
                uncle->red = false;
                grandparent->red = true;
                p = grandparent;
            } else {
                if (p == parent->right) {
                    p = parent;
                    rotateLeft(root, p);
                    parent = p->parent;
                    grandparent = parent->parent;
                }
                parent->red = false;
                grandparent->red = true;
                rotateRight(root, grandparent);
            }
        } else {
            Node* uncle = grandparent->left;
            if (isRed(uncle)) {
                parent->red = false;
                uncle->red = false;
                grandparent->red = true;
                p = grandparent;
            } else {
                if (p == parent->left) {
                    p = parent;
                    rotateRight(root, p);
                    parent = p->parent;
                    grandparent = parent->parent;
                }
                parent->red = false;
                grandparent->red = true;
                rotateLeft(root, grandparent);
            }
        }
    }
    root->red = false;
}

void insertNode(Node*& root, const string& key, uint64_t value) {
    Node* parent = nullptr;
    Node* current = root;
    while (current != nullptr) {
        parent = current;
        if (key < current->key)
            current = current->left;
        else if (key > current->key)
            current = current->right;
        else
            return;
    }
    Node* p = new Node(key, value);
    p->parent = parent;
    if (parent == nullptr)
        root = p;
    else if (key < parent->key)
        parent->left = p;
    else
        parent->right = p;
    fixInsert(root, p);
}

Node* findMin(Node* p) {
    while (p->left != nullptr)
        p = p->left;
    return p;
}

void transplant(Node*& root, Node* p, Node* q) {
    if (p->parent == nullptr)
        root = q;
    else if (p == p->parent->left)
        p->parent->left = q;
    else
        p->parent->right = q;
    if (q != nullptr)
        q->parent = p->parent;
}

void fixRemove(Node*& root, Node* p, Node* parent) {
    while (p != root && !isRed(p)) {
        if (p == parent->left) {
            Node* brother = parent->right;
            if (isRed(brother)) {
                brother->red = false;
                parent->red = true;
                rotateLeft(root, parent);
                brother = parent->right;
            }
            if (brother == nullptr ||
                (!isRed(brother->left) &&
                 !isRed(brother->right))) {
                if (brother != nullptr)
                    brother->red = true;
                p = parent;
                parent = p->parent;
            } else {
                if (!isRed(brother->right)) {
                    if (brother->left != nullptr)
                        brother->left->red = false;
                    brother->red = true;
                    rotateRight(root, brother);
                    brother = parent->right;
                }
                brother->red = parent->red;
                parent->red = false;
                if (brother->right != nullptr)
                    brother->right->red = false;
                rotateLeft(root, parent);
                p = root;
            }
        } else {
            Node* brother = parent->left;
            if (isRed(brother)) {
                brother->red = false;
                parent->red = true;
                rotateRight(root, parent);
                brother = parent->left;
            }
            if (brother == nullptr ||
                (!isRed(brother->left) &&
                 !isRed(brother->right))) {
                if (brother != nullptr)
                    brother->red = true;
                p = parent;
                parent = p->parent;
            } else {
                if (!isRed(brother->left)) {
                    if (brother->right != nullptr)
                        brother->right->red = false;
                    brother->red = true;
                    rotateLeft(root, brother);
                    brother = parent->left;
                }
                brother->red = parent->red;
                parent->red = false;
                if (brother->left != nullptr)
                    brother->left->red = false;
                rotateRight(root, parent);
                p = root;
            }
        }
    }
    if (p != nullptr)
        p->red = false;
}

void removeNode(Node*& root, Node* p) {
    if (p->left != nullptr && p->right != nullptr) {
        Node* q = findMin(p->right);
        p->key.swap(q->key);
        p->value = q->value;
        p = q;
    }
    Node* child;
    if (p->left != nullptr)
        child = p->left;
    else
        child = p->right;
    Node* parent = p->parent;
    bool wasRed = p->red;
    transplant(root, p, child);
    delete p;
    if (!wasRed)
        fixRemove(root, child, parent);
}
void clearTree(Node* p) {
    if (p == nullptr)
        return;
    clearTree(p->left);
    clearTree(p->right);
    delete p;
}
void toLowerCase(string& s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z')
            c = c - 'A' + 'a';
    }
}

uint64_t countNodes(Node* p) {
    if (p == nullptr)
        return 0;
    return 1 + countNodes(p->left) + countNodes(p->right);
}

void saveNodes(Node* p, ofstream& file) {
    if (p == nullptr)
        return;
    uint16_t len = p->key.size();
    file.write((char*)&len, sizeof(len));
    file.write(p->key.data(), len);
    file.write((char*)&p->value, sizeof(p->value));
    if (!file)
        throw runtime_error("Cannot write file");
    saveNodes(p->left, file);
    saveNodes(p->right, file);
}

void saveTree(Node* root, const string& path) {
    ofstream file(path, ios::binary);
    if (!file)
        throw runtime_error("Cannot open file");
    file.write("RBT1", 4);
    uint64_t count = countNodes(root);
    file.write((char*)&count, sizeof(count));
    if (!file)
        throw runtime_error("Cannot write file");
    saveNodes(root, file);
    file.close();
    if (!file)
        throw runtime_error("Cannot finish writing file");
}

Node* loadTree(const string& path) {
    error_code ec;
    bool exists = filesystem::exists(path, ec);
    if (ec)
        throw runtime_error(ec.message());
    if (!exists)
        return nullptr;
    ifstream file(path, ios::binary);
    if (!file)
        throw runtime_error("Cannot open file");
    if (file.peek() == EOF) {
        if (file.bad())
            throw runtime_error("Cannot read file");
        return nullptr;
    }
    char magic[4];
    if (!file.read(magic, 4))
        throw runtime_error("Invalid file");
    if (string(magic, 4) != "RBT1")
        throw runtime_error("Invalid file");
    uint64_t count;
    if (!file.read((char*)&count, sizeof(count)))
        throw runtime_error("Invalid file");
    Node* root = nullptr;
    try {
        for (uint64_t i = 0; i < count; i++) {
            uint16_t len;
            if (!file.read((char*)&len, sizeof(len)))
                throw runtime_error("Invalid file");
            if (len == 0 || len > 256)
                throw runtime_error("Invalid file");
            string key(len, '\0');
            if (!file.read(&key[0], len))
                throw runtime_error("Invalid file");
            for (char c : key) {
                if (c < 'a' || c > 'z')
                    throw runtime_error("Invalid file");
            }
            uint64_t value;
            if (!file.read((char*)&value, sizeof(value)))
                throw runtime_error("Invalid file");
            if (findNode(root, key))
                throw runtime_error("Invalid file");
            insertNode(root, key, value);
        }
        if (file.peek() != EOF || file.bad())
            throw runtime_error("Invalid file");
    } catch (...) {
        clearTree(root);
        throw;
    }
    return root;
}
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    Node* root = nullptr;
    string command;
    while (cin >> command) {
        try {
            if (command == "+") {
                string key;
                uint64_t value;
                if (!(cin >> key >> value))
                    break;
                toLowerCase(key);
                if (findNode(root, key)) {
                    cout << "Exist\n";
                } else {
                    insertNode(root, key, value);
                    cout << "OK\n";
                }
            } else if (command == "-") {
                string key;
                if (!(cin >> key))
                    break;
                toLowerCase(key);
                Node* p = findNode(root, key);
                if (p == nullptr) {
                    cout << "NoSuchWord\n";
                } else {
                    removeNode(root, p);
                    cout << "OK\n";
                }
            } else if (command == "!") {
                string action, path;
                if (!(cin >> action >> path))
                    break;
                if (action == "Save") {
                    saveTree(root, path);
                    cout << "OK\n";
                } else if (action == "Load") {
                    Node* temp = loadTree(path);
                    clearTree(root);
                    root = temp;
                    cout << "OK\n";
                }
            } else {
                toLowerCase(command);
                Node* p = findNode(root, command);
                if (p)
                    cout << "OK: " << p->value << '\n';
                else
                    cout << "NoSuchWord\n";
            }
        } catch (const bad_alloc&) {
            cout << "ERROR: Not enough memory\n";
        } catch (const exception& e) {
            cout << "ERROR: " << e.what() << '\n';
        }
    }
    clearTree(root);
    return 0;
}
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
    if (q->left) q->left->parent = p;
    q->parent = p->parent;
    if (!p->parent) root = q;
    else if (p == p->parent->left) p->parent->left = q;
    else p->parent->right = q;
    q->left = p;
    p->parent = q;
}

void rotateRight(Node*& root, Node* p) {
    Node* q = p->left;
    p->left = q->right;
    if (q->right) q->right->parent = p;
    q->parent = p->parent;
    if (!p->parent) root = q;
    else if (p == p->parent->left) p->parent->left = q;
    else p->parent->right = q;
    q->right = p;
    p->parent = q;
}

Node* findNode(Node* p, const string& key) {
    while (p != nullptr) {
        if (key == p->key) return p;
        if (key < p->key) p = p->left;
        else p = p->right;
    }
    return nullptr;
}

void fixInsert(Node*& root, Node* p) {
    while (isRed(p->parent)) {
        Node* par = p->parent;
        Node* grand = par->parent;
        bool left = (par == grand->left);
        Node* uncle = left ? grand->right : grand->left;
        if (isRed(uncle)) {
            par->red = false;
            uncle->red = false;
            grand->red = true;
            p = grand;
        } else {
            if (left && p == par->right) {
                p = par;
                rotateLeft(root, p);
            } else if (!left && p == par->left) {
                p = par;
                rotateRight(root, p);
            }
            par = p->parent;
            grand = par->parent;
            par->red = false;
            grand->red = true;
            if (left) rotateRight(root, grand);
            else rotateLeft(root, grand);
        }
    }
    root->red = false;
}

bool insertNode(Node*& root, const string& key, uint64_t value) {
    Node* par = nullptr;
    Node* cur = root;
    while (cur) {
        par = cur;
        if (key == cur->key) return false;
        if (key < cur->key) cur = cur->left;
        else cur = cur->right;
    }
    Node* p = new Node(key, value);
    p->parent = par;
    if (!par) root = p;
    else if (key < par->key) par->left = p;
    else par->right = p;
    fixInsert(root, p);
    return true;
}

Node* findMin(Node* p) {
    while (p->left) p = p->left;
    return p;
}

void fixRemove(Node*& root, Node* p, Node* par) {
    while (p != root && !isRed(p)) {
        bool left = (p == par->left);
        Node* brother = left ? par->right : par->left;
        if (isRed(brother)) {
            brother->red = false;
            par->red = true;
            if (left) rotateLeft(root, par);
            else rotateRight(root, par);
            brother = left ? par->right : par->left;
        }
        Node* near = nullptr;
        Node* far = nullptr;
        if (brother) {
            near = left ? brother->left : brother->right;
            far = left ? brother->right : brother->left;
        }
        if (!isRed(near) && !isRed(far)) {
            if (brother) brother->red = true;
            p = par;
            par = p->parent;
        } else {
            if (!isRed(far)) {
                near->red = false;
                brother->red = true;
                if (left) rotateRight(root, brother);
                else rotateLeft(root, brother);
                brother = left ? par->right : par->left;
                far = left ? brother->right : brother->left;
            }
            brother->red = par->red;
            par->red = false;
            if (far) far->red = false;
            if (left) rotateLeft(root, par);
            else rotateRight(root, par);
            p = root;
        }
    }
    if (p) p->red = false;
}

bool removeNode(Node*& root, const string& key) {
    Node* p = findNode(root, key);
    if (!p) return false;
    if (p->left && p->right) {
        Node* q = findMin(p->right);
        p->key.swap(q->key);
        p->value = q->value;
        p = q;
    }
    Node* child = p->left ? p->left : p->right;
    Node* par = p->parent;
    bool wasRed = p->red;
    if (!par) root = child;
    else if (p == par->left) par->left = child;
    else par->right = child;
    if (child) child->parent = par;
    delete p;
    if (!wasRed) fixRemove(root, child, par);
    return true;
}

void clearTree(Node* p) {
    if (!p) return;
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
    if (!p) return 0;
    return 1 + countNodes(p->left) + countNodes(p->right);
}

void saveNodes(Node* p, ofstream& file) {
    if (!p) return;
    uint16_t len = p->key.size();
    file.write((char*)&len, sizeof(len));
    file.write(p->key.data(), len);
    file.write((char*)&p->value, sizeof(p->value));
    if (!file) throw runtime_error("Cannot write file");
    saveNodes(p->left, file);
    saveNodes(p->right, file);
}

void saveTree(Node* root, const string& path) {
    ofstream file(path, ios::binary);
    if (!file) throw runtime_error("Cannot open file");
    file.write("RBT1", 4);
    uint64_t count = countNodes(root);
    file.write((char*)&count, sizeof(count));
    if (!file) throw runtime_error("Cannot write file");
    saveNodes(root, file);
    file.close();
    if (!file) throw runtime_error("Cannot finish writing file");
}

Node* loadTree(const string& path) {
    error_code ec;
    bool exists = filesystem::exists(path, ec);
    if (ec) throw runtime_error(ec.message());
    if (!exists) return nullptr;
    ifstream file(path, ios::binary);
    if (!file) throw runtime_error("Cannot open file");
    if (file.peek() == EOF) {
        if (file.bad()) throw runtime_error("Cannot read file");
        return nullptr;
    }
    char magic[4];
    if (!file.read(magic, 4) || string(magic, 4) != "RBT1")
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
            if (!insertNode(root, key, value))
                throw runtime_error("Invalid file");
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
                if (!(cin >> key >> value)) break;
                toLowerCase(key);
                if (insertNode(root, key, value))
                    cout << "OK\n";
                else
                    cout << "Exist\n";
            } else if (command == "-") {
                string key;
                if (!(cin >> key)) break;
                toLowerCase(key);
                if (removeNode(root, key))
                    cout << "OK\n";
                else
                    cout << "NoSuchWord\n";
            } else if (command == "!") {
                string action, path;
                if (!(cin >> action >> path)) break;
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
                if (p) cout << "OK: " << p->value << '\n';
                else cout << "NoSuchWord\n";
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
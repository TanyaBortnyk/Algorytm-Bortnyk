#include <iostream>
#include <vector>
#include <memory>
#include <queue>
#include <set>
#include <random>
#include <algorithm>
#include <limits>

using namespace std;

struct Record {
    int number; // номер запису
    int key;    // ключ 1..100
    int x, y;   // координати точки
};

// ------------------------- B-tree, t = 2 -------------------------
struct BTreeNode {
    bool leaf;
    vector<Record> records; // записи впорядковані за ключем
    vector<unique_ptr<BTreeNode>> children;

    explicit BTreeNode(bool isLeaf) : leaf(isLeaf) {}
};

class BTree {
private:
    static constexpr int T = 2; // мінімальний ступінь
    unique_ptr<BTreeNode> root;

    void splitChild(BTreeNode* parent, int childIndex) {
        BTreeNode* full = parent->children[childIndex].get();
        auto right = make_unique<BTreeNode>(full->leaf);
        Record middle = full->records[1];
        right->records.push_back(full->records[2]);
        full->records.resize(1);

        if (!full->leaf) {
            right->children.push_back(move(full->children[2]));
            right->children.push_back(move(full->children[3]));
            full->children.resize(2);
        }

        parent->records.insert(parent->records.begin() + childIndex, middle);
        parent->children.insert(parent->children.begin() + childIndex + 1, move(right));
    }

    void insertNonFull(BTreeNode* node, const Record& record) {
        int i = static_cast<int>(node->records.size()) - 1;
        if (node->leaf) {
            node->records.push_back(record);
            while (i >= 0 && node->records[i].key > record.key) {
                node->records[i + 1] = node->records[i];
                --i;
            }
            node->records[i + 1] = record;
            return;
        }

        while (i >= 0 && record.key < node->records[i].key) --i;
        ++i;
        if (node->children[i]->records.size() == 2 * T - 1) {
            splitChild(node, i);
            if (record.key > node->records[i].key) ++i;
        }
        insertNonFull(node->children[i].get(), record);
    }

public:
    void insert(const Record& record) {
        if (!root) {
            root = make_unique<BTreeNode>(true);
            root->records.push_back(record);
            return;
        }
        if (root->records.size() == 2 * T - 1) {
            auto newRoot = make_unique<BTreeNode>(false);
            newRoot->children.push_back(move(root));
            splitChild(newRoot.get(), 0);
            root = move(newRoot);
        }
        insertNonFull(root.get(), record);
    }

    const Record* find(int key) const {
        const BTreeNode* node = root.get();
        while (node) {
            int i = 0;
            while (i < static_cast<int>(node->records.size()) && key > node->records[i].key) ++i;
            if (i < static_cast<int>(node->records.size()) && key == node->records[i].key)
                return &node->records[i];
            if (node->leaf) return nullptr;
            node = node->children[i].get();
        }
        return nullptr;
    }

    void printLevels() const {
        cout << "\nB-tree (t = 2), рівні:\n";
        if (!root) { cout << "(порожнє дерево)\n"; return; }
        queue<pair<const BTreeNode*, int>> q;
        q.push({ root.get(), 0 });
        int currentLevel = -1;
        while (!q.empty()) {
            auto [node, level] = q.front(); q.pop();
            if (level != currentLevel) {
                currentLevel = level;
                cout << "Рівень " << level << ": ";
            }
            else cout << " | ";
            cout << "[";
            for (size_t i = 0; i < node->records.size(); ++i) {
                if (i) cout << ", ";
                const auto& r = node->records[i];
                cout << "K=" << r.key << " (" << r.x << "," << r.y << ")";
            }
            cout << "]";
            if (!node->leaf)
                for (const auto& child : node->children) q.push({ child.get(), level + 1 });
            if (q.empty() || q.front().second != currentLevel) cout << '\n';
        }
    }
};

// ----------------------------- k-d tree -----------------------------
struct KDNode {
    Record record;
    int axis; // 0: розбиття за x, 1: за y
    unique_ptr<KDNode> left, right;
    KDNode(const Record& r, int a) : record(r), axis(a) {}
};

class KDTree {
private:
    unique_ptr<KDNode> root;

    unique_ptr<KDNode> build(vector<Record>& points, int begin, int end, int depth) {
        if (begin >= end) return nullptr;
        int axis = depth % 2;
        int middle = begin + (end - begin) / 2;
        auto cmp = [axis](const Record& a, const Record& b) {
            if (axis == 0) return a.x == b.x ? a.y < b.y : a.x < b.x;
            return a.y == b.y ? a.x < b.x : a.y < b.y;
            };
        nth_element(points.begin() + begin, points.begin() + middle, points.begin() + end, cmp);
        auto node = make_unique<KDNode>(points[middle], axis);
        node->left = build(points, begin, middle, depth + 1);
        node->right = build(points, middle + 1, end, depth + 1);
        return node;
    }

    void printLevels() const {
        cout << "\nk-d tree, рівні (область вузла):\n";
        if (!root) { cout << "(порожнє дерево)\n"; return; }
        struct Item { const KDNode* node; int level; int xmin, xmax, ymin, ymax; };
        queue<Item> q;
        q.push({ root.get(), 0, 0, 100, 0, 100 });
        int currentLevel = -1;
        while (!q.empty()) {
            Item item = q.front(); q.pop();
            if (item.level != currentLevel) {
                currentLevel = item.level;
                cout << "Рівень " << currentLevel << ": ";
            }
            else cout << " | ";
            const Record& r = item.node->record;
            cout << "№" << r.number << " K=" << r.key << " точка(" << r.x << "," << r.y
                << ") область[x=" << item.xmin << ".." << item.xmax
                << ", y=" << item.ymin << ".." << item.ymax << "]"
                << "; розбиття за " << (item.node->axis == 0 ? 'x' : 'y');

            if (item.node->left) {
                int xmax = item.xmax, ymax = item.ymax;
                if (item.node->axis == 0) xmax = r.x; else ymax = r.y;
                q.push({ item.node->left.get(), item.level + 1, item.xmin, xmax, item.ymin, ymax });
            }
            if (item.node->right) {
                int xmin = item.xmin, ymin = item.ymin;
                if (item.node->axis == 0) xmin = r.x; else ymin = r.y;
                q.push({ item.node->right.get(), item.level + 1, xmin, item.xmax, ymin, item.ymax });
            }
            if (q.empty() || q.front().level != currentLevel) cout << '\n';
        }
    }

    void rangeSearch(const KDNode* node, int xmin, int xmax, int ymin, int ymax,
        int rxmin, int rxmax, int rymin, int rymax, vector<Record>& result) const {
        if (!node || xmax < rxmin || xmin > rxmax || ymax < rymin || ymin > rymax) return;
        const Record& r = node->record;
        if (r.x >= rxmin && r.x <= rxmax && r.y >= rymin && r.y <= rymax)
            result.push_back(r);

        if (node->left) {
            int childXmax = xmax, childYmax = ymax;
            if (node->axis == 0) childXmax = r.x; else childYmax = r.y;
            rangeSearch(node->left.get(), xmin, childXmax, ymin, childYmax,
                rxmin, rxmax, rymin, rymax, result);
        }
        if (node->right) {
            int childXmin = xmin, childYmin = ymin;
            if (node->axis == 0) childXmin = r.x; else childYmin = r.y;
            rangeSearch(node->right.get(), childXmin, xmax, childYmin, ymax,
                rxmin, rxmax, rymin, rymax, result);
        }
    }

public:
    explicit KDTree(vector<Record> points) { root = build(points, 0, static_cast<int>(points.size()), 0); }
    void show() const { printLevels(); }
    vector<Record> inRectangle(int x, int y) const {
        vector<Record> result;
        rangeSearch(root.get(), 0, 100, 0, 100, x, x + 10, y, y + 10, result);
        sort(result.begin(), result.end(), [](const Record& a, const Record& b) { return a.number < b.number; });
        return result;
    }
    const Record* findPoint(int x, int y) const {
        queue<const KDNode*> q;
        if (root) q.push(root.get());
        while (!q.empty()) {
            const KDNode* node = q.front(); q.pop();
            if (node->record.x == x && node->record.y == y) return &node->record;
            if (node->left) q.push(node->left.get());
            if (node->right) q.push(node->right.get());
        }
        return nullptr;
    }
};

void printRecord(const Record& r) {
    cout << "номер=" << r.number << ", ключ=" << r.key << ", точка=(" << r.x << "," << r.y << ")";
}

int main() {
    const int COUNT = 20;
    vector<Record> records;
    set<int> usedKeys;
    set<pair<int, int>> usedPoints;
    mt19937 generator(random_device{}());
    uniform_int_distribution<int> coordinate(0, 100);

    cout << "Введіть 1, щоб ввести записи вручну, або 2, щоб згенерувати їх: ";
    int mode;
    while (!(cin >> mode) || (mode != 1 && mode != 2)) {
        cout << "Введіть 1 або 2: ";
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }

    for (int i = 1; i <= COUNT; ++i) {
        Record r{};
        r.number = i;
        if (mode == 1) {
            cout << "Запис " << i << " (ключ x y): ";
            while (!(cin >> r.key >> r.x >> r.y) || r.key < 1 || r.key > 100 ||
                r.x < 0 || r.x > 100 || r.y < 0 || r.y > 100 ||
                usedKeys.count(r.key) || usedPoints.count({ r.x, r.y })) {
                cout << "Некоректно або значення повторюється. Введіть ключ 1..100 і унікальну точку x,y 0..100: ";
                cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
        }
        else {
            do { r.key = uniform_int_distribution<int>(1, 100)(generator); } while (usedKeys.count(r.key));
            do { r.x = coordinate(generator); r.y = coordinate(generator); } while (usedPoints.count({ r.x, r.y }));
        }
        usedKeys.insert(r.key);
        usedPoints.insert({ r.x, r.y });
        records.push_back(r);
    }

    BTree btree;
    for (const Record& r : records) btree.insert(r);
    KDTree kdtree(records);
    cout << "\nВихідні записи:\n";
    for (const auto& r : records) { printRecord(r); cout << '\n'; }
    btree.printLevels();
    kdtree.show();

    // Завдання A: пошук запису за ключем K у B-tree.
    int key;
    cout << "\nЗавдання A — введіть ключ K (1..100): ";
    while (!(cin >> key) || key < 1 || key > 100) {
        cout << "Введіть ціле число 1..100: ";
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    const Record* byKey = btree.find(key);
    if (byKey) { cout << "Знайдено: "; printRecord(*byKey); cout << '\n'; }
    else cout << "Запис із ключем " << key << " не знайдено.\n";

    // Завдання Б: точки у прямокутнику [x,x+10] x [y,y+10].
    int x, y;
    cout << "\nЗавдання Б — введіть x та y (0..100) для вікна [x,x+10] x [y,y+10]: ";
    while (!(cin >> x >> y) || x < 0 || x > 100 || y < 0 || y > 100) {
        cout << "Введіть два цілі числа 0..100: ";
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    vector<Record> found = kdtree.inRectangle(x, y);
    cout << "Знайдено записів: " << found.size() << '\n';
    for (const auto& r : found) { printRecord(r); cout << '\n'; }
    if (found.empty()) cout << "У цьому вікні точок немає.\n";

    // Завдання В: пошук запису за точною точкою q у k-d tree.
    int qx, qy;
    cout << "\nЗавдання В — введіть координати точки q (qx qy, 0..100): ";
    while (!(cin >> qx >> qy) || qx < 0 || qx > 100 || qy < 0 || qy > 100) {
        cout << "Введіть два цілі числа 0..100: ";
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    const Record* byPoint = kdtree.findPoint(qx, qy);
    if (byPoint) cout << "Знайдено: номер запису " << byPoint->number << ", ключ " << byPoint->key << ".\n";
    else cout << "Запис із точкою (" << qx << "," << qy << ") не знайдено.\n";

    return 0;
}

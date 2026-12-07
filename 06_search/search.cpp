/*
 * 数据结构实验五：查找
 *
 * 内容：
 *   1. 顺序查找
 *   2. 二分查找（前提：顺序存储 + 关键字有序）
 *   3. 二叉排序树的构建与查找
 *   4. 闭散列表（线性探测法）的查找
 *   5. 开散列表（链地址法）的查找
 *
 * 编译：g++ -std=c++17 -O2 -Wall search_experiment5.cpp -o search_experiment5.exe
 * 说明：所有查找均统计"关键字比较次数"，便于对比不同算法的效率。
 */

#include <algorithm>
#include <iostream>
#include <list>
#include <vector>
using namespace std;

/* ============================================================
 * 查找结果：统一封装 是否找到 / 位置 / 比较次数
 * ============================================================ */
struct Result {
    bool found = false;   // 是否找到
    int pos = -1;         // 下标/地址（不同结构含义不同，-1 表示未找到）
    int cmp = 0;          // 关键字比较次数
};

/* ============================================================
 * 一、顺序查找
 * 思路：从表的一端开始，逐个比较，相等即成功；扫完仍不等则失败。
 * 适用：无序表也行；顺序存储和链式存储都可以。
 * 复杂度：O(n)
 * ============================================================ */
Result sequentialSearch(const vector<int>& a, int key) {
    Result r;
    for (int i = 0; i < (int)a.size(); ++i) {
        ++r.cmp;                       // 每比较一次计数一次
        if (a[i] == key) {
            r.found = true;
            r.pos = i;
            return r;
        }
    }
    return r;
}

/* ============================================================
 * 二、二分查找（折半查找）
 * 前提条件（必须同时满足）：
 *   1) 采用顺序存储结构（数组），能按下标随机访问；
 *   2) 表中元素按关键字有序（升序或降序）。
 * 思路：取中间元素比较，相等则成功；key 更小去左半区，更大去右半区。
 * 复杂度：O(log n)
 * ============================================================ */
Result binarySearch(const vector<int>& a, int key) {
    Result r;
    int low = 0, high = (int)a.size() - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;   // 防止 low+high 溢出
        ++r.cmp;
        if (a[mid] == key) {
            r.found = true;
            r.pos = mid;
            return r;
        } else if (key < a[mid]) {
            high = mid - 1;
        } else {
            low = mid + 1;
        }
    }
    return r;
}

/* ============================================================
 * 三、二叉排序树（BST）
 * 性质：若左子树非空，左子树所有结点值 < 根；
 *       若右子树非空，右子树所有结点值 > 根；左右子树也是 BST。
 * 中序遍历 BST 得到的结果是有序序列 —— 这是验证构建是否正确的好方法。
 * 查找：key 比根小去左子树，比根大去右子树，相等即成功。
 * 复杂度：平均 O(log n)，最坏（退化成单链）O(n)
 * ============================================================ */
struct BSTNode {
    int key;
    BSTNode* left;
    BSTNode* right;
    explicit BSTNode(int k) : key(k), left(nullptr), right(nullptr) {}
};

class BinarySortTree {
private:
    BSTNode* root = nullptr;

    // 插入（递归）
    BSTNode* insert(BSTNode* p, int key) {
        if (p == nullptr) return new BSTNode(key);   // 找到空位，新建结点
        if (key < p->key) {
            p->left = insert(p->left, key);
        } else if (key > p->key) {
            p->right = insert(p->right, key);
        }
        // key == p->key：已存在，不重复插入
        return p;
    }

    // 查找（递归），r.cmp 记录比较次数，命中时 r.pos 记录所在层次
    bool searchRec(BSTNode* p, int key, Result& r) const {
        if (p == nullptr) return false;
        ++r.cmp;
        if (key == p->key) {
            r.pos = r.cmp;          // 比较次数即命中结点所处层次（根为第 1 层）
            return true;
        }
        if (key < p->key) return searchRec(p->left, key, r);
        return searchRec(p->right, key, r);
    }

    // 中序遍历：输出有序序列
    void inorder(BSTNode* p, vector<int>& out) const {
        if (p == nullptr) return;
        inorder(p->left, out);
        out.push_back(p->key);
        inorder(p->right, out);
    }

    // 释放内存
    void destroy(BSTNode* p) {
        if (p == nullptr) return;
        destroy(p->left);
        destroy(p->right);
        delete p;
    }

public:
    BinarySortTree() = default;
    ~BinarySortTree() { destroy(root); }
    BinarySortTree(const BinarySortTree&) = delete;
    BinarySortTree& operator=(const BinarySortTree&) = delete;

    void insert(int key) { root = insert(root, key); }

    // 递归查找
    Result searchRecursive(int key) const {
        Result r;
        r.found = searchRec(root, key, r);
        return r;
    }

    // 非递归查找（迭代版，避免递归栈开销）
    Result searchIterative(int key) const {
        Result r;
        BSTNode* p = root;
        while (p != nullptr) {
            ++r.cmp;
            if (key == p->key) {
                r.found = true;
                r.pos = r.cmp;      // 比较次数即层次
                return r;
            }
            p = (key < p->key) ? p->left : p->right;
        }
        return r;
    }

    // 中序序列（用于展示树的有序性）
    vector<int> inorder() const {
        vector<int> out;
        inorder(root, out);
        return out;
    }
};

/* ============================================================
 * 四、闭散列表（开放定址法 —— 线性探测）
 * 哈希函数：H(key) = key % m
 * 冲突处理：线性探测 Hi = (H(key) + i) % m，i = 1, 2, ...
 * 查找：从 H(key) 开始探测，遇到空位说明不存在（查找失败）。
 * 复杂度：平均 O(1)，最坏 O(n)
 * ============================================================ */
class ClosedHashTable {
private:
    vector<int> table;        // 存放关键字
    vector<int> state;        // 0=空 1=占用 2=已删除（ tombstone，避免断链）
    int m;                    // 表长

    int hash(int key) const { return ((key % m) + m) % m; }  // 处理负数

public:
    explicit ClosedHashTable(int size) : table(size, 0), state(size, 0), m(size) {}

    // 插入：成功 true，表满或已存在 false
    bool insert(int key) {
        int h = hash(key);
        for (int i = 0; i < m; ++i) {
            int pos = (h + i) % m;
            if (state[pos] == 0 || state[pos] == 2) {  // 空位或删除位可放
                table[pos] = key;
                state[pos] = 1;
                return true;
            }
            if (state[pos] == 1 && table[pos] == key) return false;  // 不重复
        }
        return false;  // 表满
    }

    // 查找
    Result search(int key) const {
        Result r;
        int h = hash(key);
        for (int i = 0; i < m; ++i) {
            int pos = (h + i) % m;
            ++r.cmp;
            if (state[pos] == 0) break;                    // 遇到空位：必然不存在
            if (state[pos] == 1 && table[pos] == key) {
                r.found = true;
                r.pos = pos;
                return r;
            }
        }
        return r;
    }

    void print() const {
        cout << "下标 : ";
        for (int i = 0; i < m; ++i) cout << i << '\t';
        cout << "\n关键字: ";
        for (int i = 0; i < m; ++i) {
            if (state[i] == 1) cout << table[i];
            else if (state[i] == 2) cout << "删";
            else cout << "空";
            cout << '\t';
        }
        cout << '\n';
    }
};

/* ============================================================
 * 五、开散列表（链地址法）
 * 哈希函数：H(key) = key % m
 * 冲突处理：把哈希地址相同的元素放进同一条链表。
 * 查找：只在 H(key) 对应的那条链上顺序比较。
 * 复杂度：平均 O(1 + α)，α 为装填因子；最坏 O(n)
 * ============================================================ */
class OpenHashTable {
private:
    vector<list<int>> buckets;   // 每个桶是一条链表
    int m;

    int hash(int key) const { return ((key % m) + m) % m; }

public:
    explicit OpenHashTable(int size) : buckets(size), m(size) {}

    bool insert(int key) {
        int h = hash(key);
        auto& bucket = buckets[h];
        // 用 find 避免重复关键字
        if (find(bucket.begin(), bucket.end(), key) != bucket.end()) return false;
        bucket.push_back(key);
        return true;
    }

    Result search(int key) const {
        Result r;
        int h = hash(key);
        const auto& bucket = buckets[h];
        for (int k : bucket) {
            ++r.cmp;
            if (k == key) {
                r.found = true;
                r.pos = h;      // 桶号
                return r;
            }
        }
        return r;
    }

    void print() const {
        for (int i = 0; i < m; ++i) {
            cout << i << ": ";
            for (int k : buckets[i]) cout << k << " -> ";
            cout << "NULL\n";
        }
    }
};

/* ============================================================
 * 辅助：打印查找结果
 * ============================================================ */
void printResult(const string& name, const Result& r, int key, const string& posLabel = "下标") {
    cout << "  " << name << "：";
    if (r.found) {
        cout << "找到 " << key << "，" << posLabel << " = " << r.pos;
    } else {
        cout << "未找到 " << key;
    }
    cout << "，比较次数 = " << r.cmp << '\n';
}

/* ============================================================
 * 主菜单
 * ============================================================ */
int main() {
    // 示例数据：有序，便于二分查找和 BST 构建
    const vector<int> data = {12, 23, 35, 41, 56, 67, 78, 89, 90};
    const int HSIZE = 13;   // 散列表长度，取质数减少冲突

    // 预先构建好 BST 和两种散列表
    BinarySortTree bst;
    ClosedHashTable closedTable(HSIZE);
    OpenHashTable openTable(HSIZE);
    for (int x : data) {
        bst.insert(x);
        closedTable.insert(x);
        openTable.insert(x);
    }

    cout << "================ 数据结构实验五：查找 ================\n";
    cout << "示例数据（有序）: ";
    for (int x : data) cout << x << ' ';
    cout << "\n散列表长度 m = " << HSIZE << "（哈希函数 H(key)=key%m）\n";
    cout << "二叉排序树中序序列: ";
    auto inorder = bst.inorder();
    for (int x : inorder) cout << x << ' ';
    cout << "  ← 有序，说明 BST 构建正确\n\n";

    while (true) {
        cout << "------ 菜单 ------\n";
        cout << "1. 顺序查找\n";
        cout << "2. 二分查找\n";
        cout << "3. 二叉排序树查找（递归 / 非递归）\n";
        cout << "4. 闭散列表查找（线性探测）\n";
        cout << "5. 开散列表查找（链地址法）\n";
        cout << "6. 一次性对比五种查找\n";
        cout << "0. 退出\n";
        cout << "请选择: ";

        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.sync();
            continue;
        }
        if (choice == 0) {
            cout << "再见！\n";
            break;
        }
        if (choice < 1 || choice > 6) {
            cout << "无效选择，请重新输入。\n\n";
            continue;
        }

        int key;
        cout << "请输入要查找的关键字: ";
        cin >> key;
        cout << '\n';

        switch (choice) {
        case 1: {
            cout << "[顺序查找]\n";
            printResult("结果", sequentialSearch(data, key), key);
            break;
        }
        case 2: {
            cout << "[二分查找]（前提：顺序存储 + 关键字有序，当前数据满足）\n";
            printResult("结果", binarySearch(data, key), key);
            break;
        }
        case 3: {
            cout << "[二叉排序树查找]\n";
            printResult("递归查找", bst.searchRecursive(key), key, "层次位置");
            printResult("非递归查找", bst.searchIterative(key), key, "层次位置");
            break;
        }
        case 4: {
            cout << "[闭散列表 — 线性探测]\n";
            cout << "当前散列表：\n";
            closedTable.print();
            printResult("查找结果", closedTable.search(key), key, "数组下标");
            break;
        }
        case 5: {
            cout << "[开散列表 — 链地址法]\n";
            cout << "当前散列表：\n";
            openTable.print();
            printResult("查找结果", openTable.search(key), key, "桶号");
            break;
        }
        case 6: {
            cout << "[五种查找对比] 关键字 = " << key << "\n";
            printResult("顺序查找", sequentialSearch(data, key), key);
            printResult("二分查找", binarySearch(data, key), key);
            printResult("二叉排序树(递归)", bst.searchRecursive(key), key, "层次");
            printResult("二叉排序树(迭代)", bst.searchIterative(key), key, "层次");
            printResult("闭散列表", closedTable.search(key), key, "下标");
            printResult("开散列表", openTable.search(key), key, "桶号");
            break;
        }
        }
        cout << '\n';
    }
    return 0;
}

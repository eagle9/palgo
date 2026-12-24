#include <iostream>
#include <algorithm>
#include <climits>
#include <cassert>
using namespace std;

struct TreeNode {
    int val;
    TreeNode* left;
    TreeNode* right;

    TreeNode(int x, TreeNode* l = nullptr, TreeNode* r = nullptr)
        : val(x), left(l), right(r) {}
};

class Solution {
public:
    int goodNodes(TreeNode* root) {
        int res = 0;
        helper(root, INT_MIN, res);
        return res;
    }

private:
    void helper(TreeNode* node, int maxVal, int& res) {
        if (!node)
            return;

        if (node->val >= maxVal)
            res++;

        maxVal = max(node->val, maxVal);

        helper(node->left, maxVal, res);
        helper(node->right, maxVal, res);
    }
};

// Release dynamically allocated tree nodes
void deleteTree(TreeNode* root) {
    if (!root)
        return;

    deleteTree(root->left);
    deleteTree(root->right);
    delete root;
}

void runTest(int testId, TreeNode* root, int expected) {
    Solution sol;
    int actual = sol.goodNodes(root);

    cout << "Test " << testId
         << ": expected = " << expected
         << ", actual = " << actual
         << (actual == expected ? " [PASS]" : " [FAIL]")
         << endl;

    deleteTree(root);
    assert(actual == expected);
}

int main() {
    // Test 1: Standard example
    //       3
    //      / \
    //     1   4
    //    /   / \
    //   3   1   5

    runTest(1,
        new TreeNode(3,
            new TreeNode(1, new TreeNode(3)),
            new TreeNode(4, new TreeNode(1), new TreeNode(5))),
        4);

    // Test 2: Equal values
    //       3
    //      /
    //     3
    //    / \
    //   4   2

    runTest(2,
        new TreeNode(3,
            new TreeNode(3, new TreeNode(4), new TreeNode(2))),
        3);

    // Test 3: Single node
    //       1

    runTest(3, new TreeNode(1), 1);

    // Test 4: Strictly decreasing path
    //       5
    //      /
    //     4
    //    /
    //   3

    runTest(4,
        new TreeNode(5,
            new TreeNode(4, new TreeNode(3))),
        1);

    // Test 5: Negative values
    //      -3
    //      / \
    //    -4  -2

    runTest(5,
        new TreeNode(-3, new TreeNode(-4), new TreeNode(-2)),
        2);

    // Test 6: Independent path states
    //       3
    //      / \
    //     8   5

    runTest(6,
        new TreeNode(3, new TreeNode(8), new TreeNode(5)),
        3);

    cout << "All tests passed!" << endl;

    return 0;
}

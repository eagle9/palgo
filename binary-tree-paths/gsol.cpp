class Solution {
public:
    vector<string> binaryTreePaths(TreeNode* root) {
        vector<string> result;
        dfs(root, "", result);
        return result;
    }

private:
    void dfs(TreeNode* node, string path,
             vector<string>& result) {
        if (node == nullptr) return;

        if (!path.empty()) {
            path += "->";
        }

        path += to_string(node->val);

        if (node->left == nullptr &&
            node->right == nullptr) {
            result.push_back(path);
            return;
        }

        dfs(node->left, path, result);
        dfs(node->right, path, result);
    }
};

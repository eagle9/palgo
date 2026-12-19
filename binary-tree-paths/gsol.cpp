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


    //witth backtracking
    void dfs_optimized(TreeNode* node,
         vector<int>& path,
         vector<vector<int>>& result) {

    if (node == nullptr) return;

    path.push_back(node->val);  // Choose

    if (!node->left && !node->right) {
        result.push_back(path);
    }

    dfs(node->left, path, result);   // Explore
    dfs(node->right, path, result);

    path.pop_back();            // Undo
}
};

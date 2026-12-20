class Solution {
public:
    vector<vector<int>> combinationSum(vector<int>& candidates,
                                       int target) {
        vector<int> cur;
        vector<vector<int>> res;

        helper(candidates, target, cur, 0, 0, res);

        return res;
    }

private:
    void helper(const vector<int>& a,
                const int& target,
                vector<int>& cur,
                int sum,
                int i,
                vector<vector<int>>& res) {

        // Base cases
        if (sum == target) {
            res.push_back(cur);
            return;
        }

        if (i == a.size())
            return;

        // Not include a[i]
        helper(a, target, cur, sum, i+1, res);

        int count = 0;

        // Include a[i] 1 to multiple times
        //can keep original size of cur and use cur.resize for backtracking
        while (sum + a[i] <= target) {
            sum += a[i];
            cur.push_back(a[i]);
            count++;

            helper(a, target, cur, sum, i+1, res);
        }

        // Backtracking
        while (count > 0) {
            cur.pop_back();
            count--;
        }
    }
};

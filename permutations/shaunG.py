from typing import List

class Solution:
    def permute(self, nums: List[int]) -> List[List[int]]:
        cur = []
        res = []
        used = [False] * len(nums)

        self.dfs(nums, len(nums), used, cur, res)
        return res

    def dfs(self, nums, n, used, cur, res):
        if len(cur) == n:
            res.append(cur.copy())
            return

        # Try all numbers in nums
        for i in range(len(nums)):
            if used[i]:
                continue

            used[i] = True
            cur.append(nums[i])

            self.dfs(nums, n, used, cur, res)

            cur.pop()
            used[i] = False

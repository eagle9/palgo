class TreeNode:
    def __init__(self, val=0, left=None, right=None):
        self.val = val
        self.left = left
        self.right = right


class Solution:
    def goodNodes(self, root):
        res = 0

        def helper(node, maxVal):
            nonlocal res

            if node is None:
                return

            if node.val >= maxVal:
                res += 1

            maxVal = max(node.val, maxVal)

            helper(node.left, maxVal)
            helper(node.right, maxVal)

        helper(root, float("-inf"))
        return res


def runTest(testId, root, expected):
    sol = Solution()
    actual = sol.goodNodes(root)

    status = "PASS" if actual == expected else "FAIL"

    print(f"Test {testId}: expected = {expected}, "
          f"actual = {actual} [{status}]")

    assert actual == expected


def main():
    # Test 1: Standard example
    runTest(1,
        TreeNode(3,
            TreeNode(1, TreeNode(3)),
            TreeNode(4, TreeNode(1), TreeNode(5))),
        4)

    # Test 2: Equal values
    runTest(2,
        TreeNode(3,
            TreeNode(3, TreeNode(4), TreeNode(2))),
        3)

    # Test 3: Single node
    runTest(3, TreeNode(1), 1)

    # Test 4: Decreasing path
    runTest(4,
        TreeNode(5,
            TreeNode(4, TreeNode(3))),
        1)

    # Test 5: Negative values
    runTest(5,
        TreeNode(-3, TreeNode(-4), TreeNode(-2)),
        2)

    # Test 6: Independent path states
    runTest(6,
        TreeNode(3, TreeNode(8), TreeNode(5)),
        3)

    print("All tests passed!")


if __name__ == "__main__":
    main()

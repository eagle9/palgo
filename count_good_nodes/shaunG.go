package main

import (
	"fmt"
	"math"
)

type TreeNode struct {
	Val   int
	Left  *TreeNode
	Right *TreeNode
}

func goodNodes(root *TreeNode) int {
	res := 0
	helper(root, math.MinInt, &res)
	return res
}

func helper(node *TreeNode, maxVal int, res *int) {
	if node == nil {
		return
	}

	if node.Val >= maxVal {
		(*res)++
	}

	maxVal = max(node.Val, maxVal)

	helper(node.Left, maxVal, res)
	helper(node.Right, maxVal, res)
}

func runTest(testID int, root *TreeNode, expected int) {
	actual := goodNodes(root)

	status := "PASS"
	if actual != expected {
		status = "FAIL"
	}

	fmt.Printf("Test %d: expected = %d, actual = %d [%s]\n",
		testID, expected, actual, status)

	if actual != expected {
		panic("Test failed")
	}
}

func main() {
	// Test 1: Standard example
	runTest(1, &TreeNode{
		Val: 3,
		Left: &TreeNode{
			Val:  1,
			Left: &TreeNode{Val: 3},
		},
		Right: &TreeNode{
			Val:   4,
			Left:  &TreeNode{Val: 1},
			Right: &TreeNode{Val: 5},
		},
	}, 4)

	// Test 2: Equal values
	runTest(2, &TreeNode{
		Val: 3,
		Left: &TreeNode{
			Val:   3,
			Left:  &TreeNode{Val: 4},
			Right: &TreeNode{Val: 2},
		},
	}, 3)

	// Test 3: Single node
	runTest(3, &TreeNode{Val: 1}, 1)

	// Test 4: Decreasing path
	runTest(4, &TreeNode{
		Val: 5,
		Left: &TreeNode{
			Val:  4,
			Left: &TreeNode{Val: 3},
		},
	}, 1)

	// Test 5: Negative values
	runTest(5, &TreeNode{
		Val:   -3,
		Left:  &TreeNode{Val: -4},
		Right: &TreeNode{Val: -2},
	}, 2)

	// Test 6: Independent path states
	runTest(6, &TreeNode{
		Val:   3,
		Left:  &TreeNode{Val: 8},
		Right: &TreeNode{Val: 5},
	}, 3)

	fmt.Println("All tests passed!")
}

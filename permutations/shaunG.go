func permute(nums []int) [][]int {
    cur := []int{}
    res := [][]int{}
    used := make([]bool, len(nums))

    dfs(nums, len(nums), used, cur, &res)
    return res
}

func dfs(nums []int, n int, used []bool, cur []int, res *[][]int) {
    if len(cur) == n {
        tmp := make([]int, n)
        copy(tmp, cur)
        *res = append(*res, tmp)
        return
    }

    // Try all numbers in nums
    for i := 0; i < len(nums); i++ {
        if used[i] {
            continue
        }

        used[i] = true
        cur = append(cur, nums[i])

        dfs(nums, n, used, cur, res)

        cur = cur[:len(cur)-1]
        used[i] = false
    }
}

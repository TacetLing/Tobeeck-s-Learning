### 思路：二分答案

题目要求求解所有子区间平均值中第 $K$ 小的值 $X$ 的整数部分 $\lfloor X \rfloor$。答案显然具有单调性，因此考虑二分这个整数部分，设为 $\text{mid}$。

接下来考虑如何写 `check(mid)`：我们只需要统计有多少个区间的平均值**严格小于** $\text{mid}$，再与 $K$ 比较即可。

这里需要注意，因为我们枚举的是**整数部分** $\lfloor X \rfloor$（即满足 $\text{mid} \le X$ 的**最大整数**），所以判断条件是“严格小于 $\text{mid}$ 的区间个数小于 $K$”：

- 如果 $\text{mid} \le X$，那么所有平均值严格小于 $\text{mid}$ 的区间，也必然严格小于 $X$。由于 $X$ 是第 $K$ 小的平均值，严格小于 $X$ 的区间最多只有 $K - 1$ 个，因此此时计数结果一定小于 $K$；
- 反之，如果 $\text{mid} > X$，那么排在前 $K$ 小的区间（它们的平均值均小于等于 $X$，从而也严格小于 $\text{mid}$）都会被统计进去，此时计数结果一定大于等于 $K$。

接下来考虑如何快速统计平均值严格小于 $\text{mid}$ 的区间个数。

记前缀和数组 $pre_i = \sum_{j=1}^i A_j$（其中 $pre_0 = 0$）。对于任意区间 $[l, r]$（$1 \le l \le r \le N$），其平均值严格小于 $\text{mid}$ 的条件为：

$$\frac{pre_r - pre_{l-1}}{r - (l - 1)} < \text{mid}$$

将分母乘到右侧并移项整理：

$$pre_r - \text{mid} \cdot r < pre_{l-1} - \text{mid} \cdot (l - 1)$$

令辅助数组 $b_i = pre_i - \text{mid} \cdot i$（$0 \le i \le N$，特别地 $b_0 = 0$），上述不等式转化为：

$$b_{l-1} > b_r \quad (0 \le l - 1 < r \le N)$$

因此，统计平均值严格小于 $\text{mid}$ 的区间个数，等价于求序列 $b_0, b_1, \ldots, b_N$ 中的**逆序对总数**。

接下来就是一个经典的求逆序对过程，离散化后用树状数组套板子即可。

### AC Code

```cpp
#include <bits/stdc++.h>
using namespace std;
#define int long long

constexpr int MAXN = 100005;
int pre[MAXN], arr[MAXN], n, k;
int b[MAXN];
int tree[MAXN];
vector<int> all_x;
int limit;

int get_idx(int x) {
    return lower_bound(all_x.begin(), all_x.end(), x) - all_x.begin() + 1;
}

int lowbit(int x) {
    return x & -x;
}

void add(int x, int val) {
    for (; x <= limit; x += lowbit(x)) tree[x] += val;
    return;
}

int query(int x) {
    int res = 0;
    for (; x > 0; x -= lowbit(x)) res += tree[x];
    return res;
}

bool check(int mid) {
    all_x.clear();
    for (int i = 1; i <= n; i++) {
        b[i] = pre[i] - mid * i;
        all_x.push_back(b[i]);
    }
    all_x.push_back(0);
    sort(all_x.begin(), all_x.end());
    all_x.erase(unique(all_x.begin(), all_x.end()), all_x.end());
    limit = all_x.size();

    add(get_idx(0), 1);
    int ans = 0;
    int curr = 1;
    for (int i = 1; i <= n; i++) {
        int u = curr - query(get_idx(b[i]));
        ans += u;
        curr++;
        add(get_idx(b[i]), 1);
    }

    for (int i = 1; i <= limit; i++) {
        tree[i] = 0;
    }
    return ans < k;
}

void solve() {
    cin >> n >> k;
    for (int i = 1; i <= n; i++) {
        cin >> arr[i];
        pre[i] = pre[i - 1] + arr[i];
    }
    int l = 1, r = pre[n], ans = 0;
    while (l <= r) {
        int mid = (l + r) >> 1;
        if (check(mid)) {
            ans = mid;
            l = mid + 1;
        } else {
            r = mid - 1;
        }
    }
    cout << ans << '\n';
    return;
}

signed main() {
    ios::sync_with_stdio(false);
    cin.tie(0);
    solve();
    return 0;
}
```
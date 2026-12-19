### Kruskal 重构树

#### 1. 基本思想

在 Kruskal 算法执行过程中，我们会按边权升序依次加入若干条边。

首先初始化并查集，共 $n$ 个集合，第 $i$ 个集合初始包含且仅包含第 $i$ 个点，用于维护当前的连通块情况。每一次加边到最小生成树中时，我们都会合并两个连通块（即两个集合）。为了建立重构树，在每次合并操作时新建一个点，点权为加入的这条边的边权，将合并的两个集合的根节点作为这个新建点的左右儿子，并将两个集合与新建点合并，以新建点作为新集合的根。

#### 2. 建树过程

以处理 **“只走边权 $\le x$ 的边”**（最小生成树方向）为例：

1. 初始时，原图有 $n$ 个点 $1 \sim n$，每个点各自是一个并查集集合。
2. 将所有边按边权**从小到大**排序，依次遍历每条边 $(u, v, w)$：
   - 用并查集找到 $u, v$ 当前所在集合的根 $r_u, r_v$。
   - 若 $r_u = r_v$，说明已经连通，跳过。
   - 若 $r_u \ne r_v$：
     1. **新建一个虚点** $k$（编号从 $n + 1$ 开始递增），令它的**点权** $\text{val}[k] = w$；
     2. 在重构树中连边：$k$ 作为父亲，连向两个儿子 $r_u$ 和 $r_v$；
     3. 在并查集中，把 $r_u$ 和 $r_v$ 的父亲都设为 $k$（让 $k$ 成为合并后新连通块的根）。
3. 遍历完所有边后，如果原图连通，就会得到一棵最多 $2n - 1$ 个节点的二叉树；如果原图不连通，则会得到一个森林。

#### 3. 核心性质

- **结构性质**：
  - 是一棵二叉树，最多有 $2n - 1$ 个节点；
  - **所有原图节点都是叶子节点**，所有**非叶子节点都是代表边权的虚点**。
- **大根堆性质（单调性）**：
  - 因为边权从小到大加入，越晚建的虚点位置越靠上、点权越大。
  - 从任意节点一直往上走到根，经过的点权**单调不减**。
- **路径瓶颈性质（LCA）**：
  - 原图中从 $u$ 到 $v$ 的所有路径里，“**最大边权的最小值**”恰好等于重构树中 $\text{LCA}(u, v)$ 的点权 $\text{val}[\text{LCA}(u, v)]$。
- **连通块 $\leftrightarrow$ 子树性质（最常用）**：
  - 从点 $u$ 出发，**只走边权 $\le x$ 的边能到达的所有原图点**，恰好等于：从 $u$ 沿父指针往上跳，跳到**最浅（最高）的满足 $\text{val}[p] \le x$ 的祖先 $p$**，则 **$p$ 的子树中所有叶子节点**就是全部可达点。
  - 因为点权单调不减，找 $p$ 只需用**树上倍增** $O(\log n)$ 即可完成；
  - 再对叶子节点求 **DFS 序**，整棵子树内的叶子就变成了一个**连续区间** $[L_p, R_p]$。

#### 4. 核心代码模板

```cpp
#include <bits/stdc++.h>
using namespace std;

const int MAXN = 200005; // 注意：数组要开 2 * 原图点数！
const int LOG = 20;

struct Edge {
    int u, v, w;
    bool operator<(const Edge& o) const {
        return w < o.w; // 最小生成树方向（查 <= x）；查 >= x 改为 w > o.w
    }
};

int n, m, tot;
int fa[MAXN];                      // 并查集
int val[MAXN];                     // 重构树点权（虚点存边权）
vector<int> adj[MAXN];             // 重构树邻接表
int up[MAXN][LOG];                 // 倍增祖先表
int dfnL[MAXN], dfnR[MAXN], timer; // 只给叶子编号的 DFS 序区间

int find(int x) {
    return fa[x] == x ? x : fa[x] = find(fa[x]);
}

void build(vector<Edge>& edges) {
    sort(edges.begin(), edges.end());
    tot = n;
    for (int i = 1; i <= 2 * n; i++) fa[i] = i;

    for (auto& e : edges) {
        int ru = find(e.u), rv = find(e.v);
        if (ru != rv) {
            tot++;
            val[tot] = e.w;
            fa[ru] = fa[rv] = tot;
            adj[tot].push_back(ru);
            adj[tot].push_back(rv);
        }
    }
}

void dfs(int u, int p) {
    up[u][0] = p;
    for (int j = 1; j < LOG; j++) {
        up[u][j] = up[up[u][j - 1]][j - 1];
    }
    if (u <= n) { // 原图节点（叶子）
        dfnL[u] = dfnR[u] = ++timer;
        return;
    }
    dfnL[u] = timer + 1;
    for (int v : adj[u]) {
        dfs(v, u);
    }
    dfnR[u] = timer;
}

// 从原图点 u 出发，只走边权 <= x 的边，返回能到达的最高祖先 p
int jump(int u, int x) {
    for (int j = LOG - 1; j >= 0; j--) {
        int anc = up[u][j];
        if (anc && val[anc] <= x) {
            u = anc;
        }
    }
    return u;
}
```
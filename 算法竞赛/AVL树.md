AVL树在二叉搜索树(BST)中加了一条定义：对于树中任意一个结点u，它的左子树高度和右子树高度之差，绝对值不能超过1.
定义结点u的平衡因子：BF(u)=h(左子树)−h(右子树)
- 合法状态：BF(u)∈{−1,0,1}\text{BF}(u) \in \{-1, 0, 1\}BF(u)∈{−1,0,1}。
- 失衡状态：BF(u)=2（左边太高）或 BF(u)=−2（右边太高）。
- 只要每次插入或删除后，把失衡的结点通过旋转修好，就能确保树高严格为O(logn)。最坏情况下所有操作也是稳定的O(logn).


| 失衡类型 | 特征（形状）               | 判断条件                             | 怎么修？                            |
| ---- | -------------------- | -------------------------------- | ------------------------------- |
| LL 型 | 左边高，且左儿子的左边更高（或左右等高） | `BF(u) == 2` 且 `BF(ls[u]) >= 0`  | 对 `u` 右旋一次                      |
| RR 型 | 右边高，且右儿子的右边更高（或左右等高） | `BF(u) == -2` 且 `BF(rs[u]) <= 0` | 对 `u` 左旋一次                      |
| LR 型 | 左边高，但左儿子的右边更高（折线形）   | `BF(u) == 2` 且 `BF(ls[u]) < 0`   | 先对 `ls[u]` 左旋（掰直成 LL），再对 `u` 右旋 |
| RL 型 | 右边高，但右儿子的左边更高（折线形）   | `BF(u) == -2` 且 `BF(rs[u]) > 0`  | 先对 `rs[u]` 右旋（掰直成 RR），再对 `u` 左旋 |
- **顺直的（LL / RR）直接单旋**，哪边高就往反方向旋（左边高右旋，右边高左旋）。
- **拐弯的（LR / RL）先旋儿子把它掰直**，再旋自己。

插入和删除操作：
#### **1. 插入 `insert(u, v)`**

完全按普通 BST 递归往下找位置插入：

- 遇到相同的值 `v == val[u]`，直接 `cnt[u]++`；
- 否则递归插进左子树或右子树；
- **回溯时**依次执行 `pushup(u)`（更新子树大小 `sz` 和高度 `h`）和 `rebalance(u)`。

#### **2. 删除 `erase(u, v)`**

同样按 BST 递归找到 `val[u] == v` 的节点：

- 如果 `cnt[u] > 1`，直接 `cnt[u]--`；
- 如果只有 0 个或 1 个儿子，直接让儿子顶替自己：`u = ls[u] | rs[u]`；
- 如果**左右儿子都有**：
    - 找右子树里**最小的节点 `t`**（一直往左走），它就是 `u` 的后继；
    - 把 `t` 的 `val` 和 `cnt` 复制到 `u` 上；
    - 然后去右子树里把节点 `t` 彻底删掉（注意先把 `cnt[t] = 1`，避免它有多个重复值只删掉一个）；
- **回溯时**同样依次执行 `pushup(u)` 和 `rebalance(u)`。

```
#include<bits/stdc++.h>

using namespace std;

//#define int long long

constexpr int MAXN=1100005;

int ls[MAXN],rs[MAXN],val[MAXN],cnt[MAXN],sz[MAXN],h[MAXN];

int tot,root;

inline void push_up(int u){

    sz[u]=sz[ls[u]]+sz[rs[u]]+cnt[u];

    h[u]=max(h[ls[u]],h[rs[u]])+1;

    return;

}

inline void right_rotate(int &u){

    int v=ls[u];

    ls[u]=rs[v];

    rs[v]=u;

    push_up(u);

    push_up(v);

    u=v;

    return;

}

inline void left_rotate(int &u){

    int v=rs[u];

    rs[u]=ls[v];

    ls[v]=u;

    push_up(u);

    push_up(v);

    u=v;

    return;

}

inline int get_bf(int u){

    return h[ls[u]]-h[rs[u]];

}

inline void rebalance(int &u){

    int bf=get_bf(u);

    if(bf>1){

        if(get_bf(ls[u])<0) left_rotate(ls[u]);

        right_rotate(u);

    }

    else if(bf<-1){

        if(get_bf(rs[u])>0) right_rotate(rs[u]);

        left_rotate(u);

    }

    return;

}

void insert(int &u,int v){

    if(!u){

        u=++tot;

        val[u]=v;

        cnt[u]=sz[u]=h[u]=1;

        return;

    }

    if(v==val[u]){

        cnt[u]++;

    }

    else if(v<val[u]){

        insert(ls[u],v);

    }

    else insert(rs[u],v);

    push_up(u);

    rebalance(u);

    return;

}

void erase(int &u,int v){

    if(!u) return;

    if(v<val[u]) erase(ls[u],v);

    else if(v>val[u]) erase(rs[u],v);

    else{

        if(cnt[u]>1) cnt[u]--;

        else if(!ls[u] || !rs[u]){

            u=ls[u] | rs[u];

            return;

        }

        else{

            int t=rs[u];

            while(ls[t]) t=ls[t];

            val[u]=val[t];

            cnt[u]=cnt[t];

            cnt[t]=1;

            erase(rs[u],val[t]);

        }

    }

    if(u){

        push_up(u);

        rebalance(u);

    }

    return;

}

inline int get_rank(int v){

    int u=root,ans=1;

    while(u){

        if(v<val[u]){

            u=ls[u];

        }

        else if(v==val[u]){

            return ans+sz[ls[u]];

        }

        else{

            ans+=sz[ls[u]]+cnt[u];

            u=rs[u];

        }

    }

    return ans;

}

inline int get_kth(int k){

    int u=root;

    while(u){

        if(k<=sz[ls[u]]) u=ls[u];

        else if(k<=sz[ls[u]]+cnt[u]) return val[u];

        else{

            k-=sz[ls[u]]+cnt[u];

            u=rs[u];

        }

    }

    return 0;

}

inline int get_pre(int v){

    int u=root,ans=0;

    while(u){

        if(val[u]<v){

            ans=val[u];

            u=rs[u];

        }

        else u=ls[u];

    }

    return ans;

}

inline int get_nxt(int v){

    int u=root,ans=0;

    while(u){

        if(val[u]>v){

            ans=val[u];

            u=ls[u];

        }

        else u=rs[u];

    }

    return ans;

}

signed main(){

    ios::sync_with_stdio(false);

    cin.tie(0);

    int n,m;

    cin>>n>>m;

    for(int i=1;i<=n;i++){

        int x;

        cin>>x;

        insert(root,x);

    }

    int last=0,ans=0;

    while(m--){

        int opt;

        cin>>opt;

        int x;

        cin>>x;

        x=last^x;

        if(opt==1){

            insert(root,x);

        }

        else if(opt==2){

            erase(root,x);

        }

        else{

            int res=0;

            if(opt==3) res=get_rank(x);

            else if(opt==4) res=get_kth(x);

            else if(opt==5) res=get_pre(x);

            else if(opt==6) res=get_nxt(x);

            last=res;

            ans^=res;

        }

    }

    cout<<ans<<'\n';

    return 0;

}
```
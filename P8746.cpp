#include<bits/stdc++.h>
using namespace std;
#define int long long
constexpr int MAXN=105;
constexpr int INF=1e18;
int n,m;
int w[MAXN];
int pre[MAXN];
int f[MAXN][MAXN];
int l_mn[MAXN],l_mx[MAXN];
bool check(int L,int R){
    int p1=1,p2=1;
    for(int r=1;r<=n;r++){
        while(p1<=r && pre[r]-pre[p1-1]>R) p1++;
        l_mn[r]=p1;
        if(pre[r]<L){
            l_mx[r]=0;
        }
        else{
            while(p2<=r && pre[r]-pre[p2-1]>=L) p2++;
            l_mx[r]=p2-1;
        }
    }
    for(int r=1;r<=n;r++){
        if(pre[r]>=L && pre[r]<=R) f[1][r]=0;
        else f[1][r]=INF;
    }
    for(int k=2;k<=m;k++){
        for(int r=1;r<=n;r++){
            f[k][r]=INF;
            if(l_mn[r]>l_mx[r]) continue;
            int A=max(1LL,l_mn[r]-1);
            for(int j=A;j<=r;j++){
                if(f[k-1][j]<l_mx[r]){
                    f[k][r]=j;
                    break;
                }
            }
        }
    }
    return f[m][n]<INF;
}
signed main(){
    ios::sync_with_stdio(false);
    cin.tie(0);
    cin>>n>>m;
    for(int i=1;i<=n;i++){
        cin>>w[i];
        pre[i]=pre[i-1]+w[i];
    }
    if(m<=2){
        cout<<0<<'\n';
        return 0;
    }
    vector<int> vals;
    vals.reserve(n*(n+1)/2);
    for(int i=1;i<=n;i++){
        for(int j=i;j<=n;j++){
            vals.push_back(pre[j]-pre[i-1]);
        }
    }
    sort(vals.begin(),vals.end());
    vals.erase(unique(vals.begin(),vals.end()),vals.end());
    int k=vals.size();
    int ans=INF;
    int max_L=2*pre[n]/m;
    int q=0;
    for(int p=0;p<k;p++){
        if(vals[p]>max_L || ans==0) break;
        if(q<p) q=p;
        while(q<k && vals[q]-vals[p]<ans && !check(vals[p],vals[q])){
            q++;
        }
        if(q==k) break;
        if(vals[q]-vals[p]<ans){
            ans=vals[q]-vals[p];
        }
    }
    cout<<ans<<'\n';
    return 0;
}
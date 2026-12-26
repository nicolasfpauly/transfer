#include <cstdio>
#include <cstdint>
#include <vector>
#include <cstring>
using namespace std;
vector<unsigned char> read(const char*path){auto f=fopen(path,"rb");fseek(f,0,2);int n=ftell(f);rewind(f);vector<unsigned char>b(n);fread(b.data(),1,n,f);fclose(f);return b;}
unsigned hash8(unsigned char*p){uint64_t a;memcpy(&a,p,8);return (a*11400714819323198485ull)>>39;}
int main(){
auto a=read("a.raw"),b=read("clean.raw");int A=a.size(),B=b.size();vector<int> head(1<<25,-1),next(A);
for(int i=0;i<=A-8;i++){auto &h=head[hash8(a.data()+i)];next[i]=h;h=i;}
FILE*f=fopen("delta","wb");int last=0,n=0,lits=0;
for(int i=0;i<B;){if(!b[i]){int t=i;while(i<B&&!b[i])i++;if(i-t>64)continue;i=t;}int best=0,pos=0,count=0;
if(i<=B-8)for(int p=head[hash8(b.data()+i)];p>=0&&count++<32;p=next[p]){if(memcmp(a.data()+p,b.data()+i,8))continue;int m=8;while(i+m<B&&p+m<A&&a[p+m]==b[i+m])m++;if(m>best){best=m;pos=p;}if(best>8192)break;}
if(best<16){i++;continue;}
int len=i-last;fwrite(&len,4,1,f);fwrite(b.data()+last,1,len,f);fwrite(&pos,4,1,f);fwrite(&best,4,1,f);lits+=len;n++;last=i+=best;}
int len=B-last;fwrite(&len,4,1,f);fwrite(b.data()+last,1,len,f);fprintf(stderr,"%d copies, %d inserts\n",n,lits+len);fclose(f);}

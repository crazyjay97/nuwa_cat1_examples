// Bake RGB565 sprites by ray marching rounded cubes with recessed pips.
// Build from the project root with c++ -std=c++17 -O3 tools/bake.cpp -o /tmp/bake-dice
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace std;

struct V {
    double x,y,z;
    V operator+(V b) const {return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b) const {return {x-b.x,y-b.y,z-b.z};}
    V operator*(double k) const {return {x*k,y*k,z*k};}
    double dot(V b) const {return x*b.x+y*b.y+z*b.z;}
    double len() const {return sqrt(dot(*this));}
    V unit() const {return *this * (1/len());}
};

static void rotate(double &x,double &y,double a) {
    double xx=x*cos(a)-y*sin(a);
    y=x*sin(a)+y*cos(a);
    x=xx;
}
struct View {
    double x,y,z;
    V local(V p) const {
        rotate(p.x,p.y,-z);rotate(p.x,p.z,-y);rotate(p.y,p.z,-x);
        return p;
    }
    V world(V p) const {
        rotate(p.y,p.z,x);rotate(p.x,p.z,y);rotate(p.x,p.y,z);
        return p;
    }
};

struct Die {
    int front;
    double distance(V p,int &mark) const {
        constexpr double r=.245;
        V d{abs(p.x)-1+r,abs(p.y)-1+r,abs(p.z)-1+r};
        double m=max({d.x,d.y,d.z});
        double body=m-r;
        if (m>0) body=V{max(0.,d.x),max(0.,d.y),max(0.,d.z)}.len()-r;
        mark=0;
        if(body>.14)return body;
        int right=front==1||front==6?2:front==2||front==5?3:1;
        int top=6-min(front,7-front)-right;
        if(front>3)top=7-top;
        int face;
        double u,v,h;
        if(m==d.x){face=p.x>0?right:7-right;u=p.z;v=p.y;h=abs(p.x);}
        else if(m==d.y){face=p.y<0?top:7-top;u=p.x;v=p.z;h=abs(p.y);}
        else {face=p.z>0?front:7-front;u=p.x;v=p.y;h=abs(p.z);}
        int a=int(round(u*2)),b=int(round(v*2));
        if(abs(a)>1||abs(b)>1)return body;
        static const int bits[]={0,16,257,273,325,341,365};
        if(!(bits[face]&(1<<(4+b*3+a))))return body;
        double radius=face==1?.255:.162;
        V offset{u-.5*a,v-.5*b,h-1-.49*radius};
        double hole=radius*1.09-offset.len();
        if(hole>body){mark=face;return hole;}
        return body;
    }

    V color(V p,V step,const View &view,bool &hit) const {
        int pip;
        double t=0;
        for(int n=0;n<56&&t<4.2;n++) {
            V v=p+step*t;
            double dist=distance(v,pip);
            if(dist>.00035){t+=dist;continue;}
            hit=true;
            const V a{.0004,0,0},b{0,.0004,0},c{0,0,.0004};
            int temp;
            V normal{distance(v+a,temp)-distance(v-a,temp),
                     distance(v+b,temp)-distance(v-b,temp),
                     distance(v+c,temp)-distance(v-c,temp)};
            V N=view.world(normal.unit()),pos=view.world(v);
            double key=clamp(N.dot({-.38,-.57,.73}),0.,1.);
            double rim=pow(1-clamp(N.z,0.,1.),3);
            V lobe=N*(2*N.z)-V{0,0,1};
            double soft=pow(max(0.,lobe.dot({-.46,-.58,.67})),15);
            double strip=exp(-pow((lobe.y+.72)/.10,2))*(.65+.35*abs(lobe.x));
            double side=pow(max(0.,lobe.x),9);
            if(pip) {
                V pigment=pip==1?V{16,95,213}:V{12,23,43};
                return pigment*(.40+.72*key)+V{65,87,111}*(soft*.5+strip*.33+.09);
            }
            double light=clamp(.50*key+.40*N.z+.10-.042*pos.y,.0,1.);
            V color=V{68,87,121}+V{192,171,140}*light;
            color=color+V{65,78,100}*rim+V{70,75,80}*(soft+.75*strip+side*.5);
            return color;
        }
        return {0,0,0};
    }
};
static void word(FILE *out,uint16_t v){
    fputc(v&255,out);fputc(v>>8,out);
}
static uint16_t rgb(V c){
    int a=int(clamp(c.x,0.,255.)),b=int(clamp(c.y,0.,255.)),d=int(clamp(c.z,0.,255.));
    return (a>>3)<<11|(b>>2)<<5|(d>>3);
}
// Store the first row and row count, then the left edge and pixel count for each span.
static vector<long> offsets;
static void render(FILE *out,Die die,View view,int dim,int side,int aa){
    V step=view.local({0,0,-1});
    vector<uint16_t> tile(dim*dim);
    int first=dim, last=0;
    for(int y=0;y<dim;y++) for(int x=0;x<dim;x++){
        V col{};
        bool hit=false;
        for(int dy=0;dy<aa;dy++)for(int dx=0;dx<aa;dx++){
            V p{(2*(x+(dx+.5)/aa)-dim)/side,(2*(y+(dy+.5)/aa)-dim)/side,2};
            col=col+die.color(view.local(p),step,view,hit);
        }
        if(hit&&(x==0||y==0||x==dim-1||y==dim-1))abort();
        if(hit) {
            tile[y*dim+x]=max<uint16_t>(1,rgb(col*(1./(aa*aa))));
            first=min(first,y); last=max(last,y);
        }
    }
    offsets.push_back(ftell(out)/2);
    word(out,(first-dim/2+128) | ((last-first+1)<<8));
    for(int y=first;y<=last;y++){
        int l=0,r=dim-1;
        while(l<dim && !tile[y*dim+l])l++;
        while(r>=0 && !tile[y*dim+r])r--;
        if(l>r)abort();
        word(out,(l-dim/2+128) | ((r-l+1)<<8));
        for(int x=l;x<=r;x++)word(out,tile[y*dim+x]);
    }
}
int main(){
    FILE *out=fopen("assets/porcelain.rgb565","wb");
    if(!out)return 1;
    const View angles[]={{.157,.13,-.14},{.178,-.127,.15},{.165,.08,.038}};
    for(auto [dim,size,variants]:{array<int,3>{156,120,1},{120,92,2},{100,76,3},
                                  {84,64,3},{60,45,3}})
        for(int n=0;n<variants;n++) for(int i=1;i<=6;i++)
            render(out,Die{i},angles[n],dim,size,3);
    const int start=offsets.size(), poses=36;
    for(int size:{41,58,85}) {
        long begin=ftell(out);
        for(int n=0;n<poses;n++){
            double a=n*2*3.141592653589793/poses;
            render(out,Die{5},{a-.23,2*a+.12,a},size*2,size,4);
        }
        printf("%d px / %ld bytes\n",size,ftell(out)-begin);
    }
    printf("atlas: %ld bytes\n",ftell(out));
    long end=ftell(out)/2;
    if(fclose(out))return 1;
    FILE *h=fopen("src/atlas.h","w");
    if(!h)return 1;
    fprintf(h,"// Generated by tools/bake.cpp. Offsets in RGB565 words.\n#pragma once\n#include <stdint.h>\n");
    fprintf(h,"enum { SPIN_FIRST=%d, SPIN_FRAMES=%d };\nstatic const uint32_t tile_at[] = {\n",start,poses);
    int i=0;
    for(long off:offsets)fprintf(h,"%ld,%s",off,++i%8?" ":"\n");
    fprintf(h,"%ld\n};\n",end);
    if(fclose(h))return 1;
    out=fopen("assets/night.rgb565","wb");
    if(!out)return 1;
    for(int y=0;y<360;y++) for(int x=0;x<360;x++){
        double d=hypot(x-180,y-180);
        double light=exp(-pow(hypot(x-165,(y-122)*1.3)/155,2));
        double noise=(rand()%255/255.-.5)*6;
        V col=V{4,9,18}+V{22,36,52}*light+V{1,1,1}*noise;
        col=col+V{11,40,70}*exp(-pow((d-171)/5,2));
        col=col+V{68,126,167}*(.45+.42*cos((x+y)*.035))*exp(-pow((d-173)/.88,2));
        word(out,rgb(col));
    }
    return fclose(out);
}

#pragma once
#include "market.hpp"

struct Bootstrap {
    std::map<std::string,Real> g{{"0",1}}, spot, swap;
    std::map<Real,Real> yields;

    explicit Bootstrap(const Market& m) {
        auto interpolate=[&](auto& rates,std::string a,std::string b,std::string x){
            return std::lerp(rates.at(a),rates.at(b),m.delta(a,x)/m.delta(a,b));
        };
        std::map<int,Real> futures;
        for(auto [id,i,r]:m.quotes) {
            if(id[0]=='S') {
                spot[id]=r;
                g[id]=1/(1+m.delta("0",id)*r);
            } else if(id[0]=='T') futures[i]=r;
            else swap[id]=r;
        }
        spot["T0"]=interpolate(spot,"S2","S3","T0");
        g["T0"]=1/(1+m.delta("0","T0")*spot.at("T0"));
        for(int i=1;i<=5;++i) {
            auto a=m.T(i-1), b=m.T(i);
            g[b]=g.at(a)/(1+m.delta(a,b)*futures.at(i));
            spot[b]=(1/g.at(b)-1)/m.delta("0",b);
        }
        spot["U1"]=interpolate(spot,"T3","T4","U1");
        g["U1"]=1/(1+m.delta("0","U1")*spot.at("U1"));
        swap["U1"]=(1/g.at("U1")-1)/m.fixed(1);
        Real annuity=m.fixed(1)*g.at("U1");
        int last=1;
        for(int i=2;i<=30;++i) {
            auto id=m.U(i);
            if(swap.contains(id)) last=i;
            else {
                int next=i+1;
                while(next<=30 && !swap.contains(m.U(next))) ++next;
                swap[id]=interpolate(swap,m.U(last),m.U(next),id);
            }
            Real r=swap.at(id);
            g[id]=(1-r*annuity)/(1+r*m.fixed(i));
            annuity+=m.fixed(i)*g.at(id);
        }
        for(auto [id,df]:g) if(id!="0") yields[m.time(id)]=-std::log(df)/m.time(id);
        yields[0]=yields.begin()->second;
    }

    Point operator()(Real t) const {
        auto b=yields.upper_bound(t);
        if(b==yields.end()) --b;
        auto a=std::prev(b);
        Real slope=(b->second-a->second)/(b->first-a->first);
        Real y=a->second+slope*(t-a->first);
        return {std::exp(-t*y),y,y+t*slope};
    }
};

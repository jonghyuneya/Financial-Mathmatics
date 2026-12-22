#include "Pseudo inverse/pseudoinverse.hpp"
#include <filesystem>
#include <iomanip>
#include <iostream>

std::ofstream output(std::string path) {
    std::ofstream out("results/"+path+".csv");
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out<<std::setprecision(18);
    return out;
}

void save(std::string name,const Curve& curve) {
    std::filesystem::create_directories("results/"+name);
    std::cout<<name<<" C: "<<curve.C.rows()<<" x "<<curve.C.cols()<<'\n';
    Eigen::IOFormat csv(18,0,",","\n");
    output(name+"/C")<<curve.C.format(csv)<<'\n';
    output(name+"/A")<<curve.A.format(csv)<<'\n';
    output(name+"/p")<<curve.p.format(csv)<<'\n';
    auto nodes=output(name+"/nodes");
    nodes<<"years,value,z\n";
    for (int i=0;i<curve.x.size();++i)
        nodes<<curve.x(i)<<','<<curve(curve.x(i))<<','<<curve.z(i)<<'\n';
}

int main() try {
    Market market("../../data/table3_eur_multi_curve.csv");
    auto d=discount_curve(market);
    auto f6=forward_curve(market,6,d);
    auto f3=forward_curve(market,3,d,&f6);
    auto f1=forward_curve(market,1,d,&f3);
    save("OIS",d);
    save("F6",f6);
    save("F3",f3);
    save("F1",f1);
    auto out=output("curves");
    out<<"years,ois_g,ois_yield,ois_forward,F1,F3,F6\n";
    // 30 samples per model month. Include the first overnight node.
    auto sample=[&](Real t) {
        Real g=d(t), inst=-d.derivative(t)/g;
        out<<t<<','<<g<<','<<(t==0?inst:-std::log(g)/t)<<','<<inst;
        for (const Curve* f:{&f1,&f3,&f6}) {
            out<<',';
            if (t>=f->x(0)) out<<(*f)(t);
        }
        out<<'\n';
    };
    sample(0);
    sample(d.x(1));
    for (int i=1;i<=360*30;++i) sample(i/360.L);
} catch (const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}

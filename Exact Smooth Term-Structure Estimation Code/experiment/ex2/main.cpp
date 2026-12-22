#include "traditional bootstrap/bootstrap.hpp"
#include "Pseudo inverse/pseudoinverse.hpp"
#include <iostream>
#include <filesystem>

std::ofstream output(std::string name) {
    std::ofstream out("results/"+name+".csv");
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out<<std::setprecision(18);
    return out;
}

int main() try {
    Market m("../../data/table2_usd_single_curve.csv");
    Bootstrap b(m);
    Pseudoinverse s(m);
    std::filesystem::create_directories("results");
    Eigen::IOFormat csv(18,0,",","\n");
    output("C")<<s.C.format(csv)<<'\n';
    output("A")<<s.A.format(csv)<<'\n';
    output("p")<<s.p.format(csv)<<'\n';
    auto nodes=output("nodes");
    nodes<<"id,date,years,bootstrap_g,smooth_g,z,simple_spot,par_swap\n";
    for(auto id:m.ids) {
        auto t=m.time(id);
        nodes<<id<<','<<year_month_day(m.dates.at(id))<<','<<t<<','<<b.g.at(id)<<','
             <<s(t).g<<','<<s.z(m.index.at(id))<<',';
        if(b.spot.contains(id)) nodes<<b.spot.at(id);
        nodes<<',';
        if(b.swap.contains(id)) nodes<<b.swap.at(id);
        nodes<<'\n';
    }
    auto curves=output("curves");
    curves<<"years,bootstrap_g,bootstrap_yield,bootstrap_forward,smooth_g,smooth_yield,smooth_forward\n";
    for(int day=0;day<=(m.dates.at("U30")-m.dates.at("0")).count();++day) {
        Real t=day/365.L;
        curves<<t;
        for(auto q:{b(t),s(t)}) {
            if(!(q.g>0) || !std::isfinite(q.yield+q.forward))
                throw std::runtime_error("Invalid curve");
            curves<<','<<q.g<<','<<q.yield<<','<<q.forward;
        }
        curves<<'\n';
    }
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}

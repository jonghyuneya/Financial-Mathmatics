#include <array>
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

int main() try {
    Market m("../../data/table1_uk_gilts.csv");
    std::filesystem::create_directories("results");
    std::array<std::string,4> names{"original","optimal","original_fixed","optimal_fixed"};
    auto prices=output("prices");
    prices<<"bond_id,bid,mid,ask,optimal,optimal_fixed\n";
    std::vector<Fit> fits;
    for (int i=0;i<4;++i) {
        fits.emplace_back(m,i%2,i>=2);
        const auto& f=fits.back();
        auto dir=names[i]+"/";
        std::filesystem::create_directories("results/"+dir);
        Eigen::IOFormat csv(18,0,",","\n");
        output(dir+"C")<<f.C.format(csv)<<'\n';
        output(dir+"A")<<f.A.format(csv)<<'\n';
        output(dir+"p")<<f.p.format(csv)<<'\n';
        output(dir+"z")<<f.z.format(csv)<<'\n';
        auto nodes=output(dir+"nodes");
        nodes<<"date,years,g\n";
        for (auto [d,j]:m.index)
            nodes<<year_month_day(d)<<','<<f.x(j)<<','<<f(f.x(j))[0]<<'\n';
        std::cout<<names[i]<<" C "<<f.C.rows()<<" x "<<f.C.cols()
                 <<" short rate "<<100*f(0)[2]<<"%\n";
    }
    for (int i=1;i<=9;++i) {
        Real mid=m.bonds[i-1].price;
        prices<<i<<','<<mid*(1-half_spread)<<','<<mid<<','<<mid*(1+half_spread)
              <<','<<fits[1].p(i)<<','<<fits[3].p(i)<<'\n';
    }
    auto out=output("curves");
    out<<"years";
    for (auto name:names) out<<','<<name<<"_g,"<<name<<"_yield,"<<name<<"_forward";
    out<<'\n';
    for (int day=0;day<=(m.index.rbegin()->first-m.today).count();++day) {
        Real t=day/365.L;
        out<<t;
        for (auto& f:fits) for (Real value:f(t)) out<<','<<value;
        out<<'\n';
    }
} catch (const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}

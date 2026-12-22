#include "../ex2/Pseudo inverse/pseudoinverse.hpp"
#include <filesystem>
#include <iostream>

using Matrix = Pseudoinverse::Matrix;
using Vector = Pseudoinverse::Vector;

// Cashflows on the same 40 dates as the columns of C.
Vector receiver(const Market& m, int years, Real rate) {
    Vector c = Vector::Zero(m.ids.size());
    c(0) = -1;
    for (int i=1; i<=years; ++i)
        c(m.index.at(m.U(i))) += rate*m.fixed(i);
    c(m.index.at(m.U(years))) += 1;
    return c;
}

Real V(const Vector& cashflows, const Vector& discounts) {
    return cashflows.dot(discounts);
}

// Column gradient at arbitrary t, keeping C fixed (Lemma 4.1).
struct PriceGradient {
    const Pseudoinverse& curve;
    Eigen::LLT<Matrix> factor;
    explicit PriceGradient(const Pseudoinverse& s)
        : curve(s), factor(s.C*s.A*s.C.transpose()) {
        if (factor.info()!=Eigen::Success) throw std::runtime_error("Singular system");
    }
    Vector operator()(Real t) const {
        Vector phi(curve.x.size());
        for (int k=0; k<phi.size(); ++k)
            phi(k)=curve.phi(t,curve.x(k));
        return factor.solve(curve.C*phi);
    }
};

// Integrate each linear half of a triangular shift exactly on [0,t].
Real integrated_shift(Real t, int j, int intervals, Real h) {
    Real u=std::clamp(t-(j-1)*h,0.L,h);
    Real v=std::clamp(t-j*h,0.L,h);
    return (j>0 ? u*u/(2*h) : 0) + (j<intervals ? v-v*v/(2*h) : 0);
}

std::ofstream output(std::string name) {
    std::ofstream out("results/"+name+".csv");
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out<<std::setprecision(16);
    return out;
}

int main() try {
    Market m("../../data/table2_usd_single_curve.csv");
    Pseudoinverse s(m);
    PriceGradient gradient(s);
    std::filesystem::create_directories("results");
    Vector g=s.A*s.z;
    Vector annuity=receiver(m,13,1)-receiver(m,13,0);
    Real rate=(g(0)-g(m.index.at("U13")))/V(annuity,g);
    Vector payer=-receiver(m,13,rate);
    std::cout<<std::setprecision(12)<<"13Y par rate: "<<100*rate<<"%, V: "<<V(payer,g)<<'\n';

    Matrix dg(g.size(),s.p.size());
    auto derivatives=output("dg_dp");
    derivatives<<"date_id,years,p0";
    for (auto& q:m.quotes) derivatives<<",p_"<<q.id;
    derivatives<<'\n';
    for (int k=0;k<g.size();++k) {
        dg.row(k)=gradient(s.x(k)).transpose();
        derivatives<<m.ids[k]<<','<<s.x(k);
        for (int i=0;i<dg.cols();++i) derivatives<<','<<dg(k,i);
        derivatives<<'\n';
    }
    Vector dv=dg.transpose()*payer;
    auto values=output("dV_dp");
    values<<"constraint,p,dV_dp\n";
    for (int i=0;i<dv.size();++i)
        values<<(i==0?"0":m.quotes[i-1].id)<<','<<s.p(i)<<','<<dv(i)<<'\n';

    std::vector<Quote> swaps;
    for (auto& q:m.quotes) if (q.id[0]=='U') swaps.push_back(q);
    Matrix receivers(g.size(),swaps.size());
    for (int i=0;i<receivers.cols();++i)
        receivers.col(i)=receiver(m,swaps[i].n,swaps[i].rate);

    // Section 4.1: quarter-year horizons including both endpoints.
    constexpr int intervals=120;
    Real h=m.time("U30")/intervals;
    Matrix shifts(intervals+1,g.size());
    for (int j=0;j<=intervals;++j)
        for (int k=0;k<g.size();++k)
            shifts(j,k)=-g(k)*integrated_shift(s.x(k),j,intervals,h);
    Vector risk=shifts*payer;
    Matrix H=shifts*receivers;
    Vector weights=H.colPivHouseholderQr().solve(-risk);
    Vector residual=risk+H*weights;
    auto hedge=output("hedge");
    hedge<<"years,receiver_rate,notional_ratio\n";
    for (int i=0;i<weights.size();++i)
        hedge<<swaps[i].n<<','<<swaps[i].rate<<','<<weights(i)<<'\n';
    auto exposures=output("exposures");
    exposures<<"years,payer,hedged\n";
    for (int j=0;j<=intervals;++j)
        exposures<<j*h<<','<<risk(j)<<','<<residual(j)<<'\n';
    std::cout<<"Residual / initial risk norm: "<<residual.norm()/risk.norm()<<'\n';
} catch (const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}

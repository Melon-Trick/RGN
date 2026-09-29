#include "reservation_trajectory_index.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory_resource>
#include <random>
#include <stdexcept>
#include <vector>
using namespace beyond_the_stars;
using Points=std::vector<NavigationTimedPoint>;
using Index=coordination_detail::ReservationTrajectoryIndex;
Points held(const Points& source,double delay,double horizon) {
    Points result;if(delay>0)result.push_back(source.front());
    for(auto point:source){point.seconds+=delay;result.push_back(point);}
    result.back().seconds=horizon;return result;
}
bool conflict(const Points& a,const Points& b,double radius) {
    for(std::size_t i=1;i<a.size();++i)for(std::size_t j=1;j<b.size();++j)
        if(coordination_detail::firstConflict(a[i-1],a[i],b[j-1],b[j],radius))return true;
    return false;
}
int main() {
 try {
    std::mt19937 random(0x771A9U);
    std::size_t cases{},collisions{};
    const auto scalar=[&]{return static_cast<float>(static_cast<int>(random()%2001)-1000)/1000.F;};
    for(int exponent:std::array{-30,-10,0,10,30})for(int clockMode=0;clockMode<4;++clockMode)
    for(unsigned iteration=0;iteration<1000;++iteration) {
        const double unit=std::ldexp(1.,exponent);
        const double originTicks=clockMode==0?0:clockMode==1?1024:clockMode==2?0x1p40:0x1p49;
        const double origin=originTicks*unit;
        const auto make=[&](Vec3 start) {
            Points points{{start,origin}};
            double time=origin;
            const auto count=2+random()%12;
            for(unsigned i=0;i<count;++i) {
                time+=static_cast<double>(1+random()%16)*unit;
                points.push_back({{scalar()*2,scalar()*2,scalar()},time});
            }
            points.push_back({points.back().position,time+unit});return points;
        };
        const auto a=make({-2,0,0}),b=make({2,0,0});
        const auto common=1+random()%512;
        const double da=static_cast<double>(common+random()%257)*unit;
        const double db=static_cast<double>(common+random()%257)*unit;
        const double shift=std::min(da,db);
        const double horizon=std::max(a.back().seconds,b.back().seconds)+1024*unit;
        const double radius=static_cast<double>(random()%1001)/1000.;
        const bool original=conflict(held(a,da,horizon),held(b,db,horizon),radius);
        const bool normalized=conflict(held(a,da-shift,horizon),held(b,db-shift,horizon),radius);
        std::pmr::monotonic_buffer_resource memory;const auto charge=[]{};
        Index ia(a,&memory,charge,0),ib(b,&memory,charge,1);
        const bool indexed=bool(Index::conflict({&ia,da,horizon,true},{&ib,db,horizon,true},radius,charge));
        const bool shiftedIndex=bool(Index::conflict({&ia,da-shift,horizon,true},{&ib,db-shift,horizon,true},radius,charge));
        if(original!=normalized||original!=indexed||original!=shiftedIndex) {
            std::cerr<<"mismatch exponent="<<exponent<<" clock="<<clockMode<<" iteration="<<iteration<<'\n';return 1;
        }
        ++cases;collisions+=original;
    }
    std::cout<<"PASS cases="<<cases<<" collisions="<<collisions<<" full absolute/normalized schedules and both index queries agree\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

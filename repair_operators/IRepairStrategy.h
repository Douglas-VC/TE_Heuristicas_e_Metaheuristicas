#ifndef HME_TE_IREPAIRSTRATEGY_H
#define HME_TE_IREPAIRSTRATEGY_H

#include "../mdkp.h"


class IRepairStrategy {
public:
    virtual ~IRepairStrategy() = default;

    virtual void repair(MdKPSolution& solution) const = 0;
};


#endif //HME_TE_IREPAIRSTRATEGY_H
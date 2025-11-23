#ifndef HME_TE_PARSER_H
#define HME_TE_PARSER_H

#include "../mdkp.h"

MdKPInstance parseSingleMdKPInstance(std::ifstream& infile, const std::string& filename, int problemIndex);
std::vector<MdKPInstance> parseMdKPInstancesFromFiles(const std::vector<std::string>& baseFilenames, const std::string& instanceDir);


#endif //HME_TE_PARSER_H
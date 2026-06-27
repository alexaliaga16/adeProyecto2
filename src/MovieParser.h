#pragma once
#include <vector>
#include <string>
#include "Record.h"

class MovieParser {
public:
    static std::vector<Record> parse(const std::string& moviesPath,
                                     const std::string& ratingsPatch);
};
#pragma once
#include <string>

struct Record {
    int movieId;
    std::string title;
    std::string genres;
    double avgRating;
    int ratingCount;
};
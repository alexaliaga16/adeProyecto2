#include "MovieParser.h"
#include <fstream>
#include <sstream>
#include <map>
#include <vector>
#include <string>

// Los 19 géneros de MovieLens 100K en orden
static const std::vector<std::string> GENRE_NAMES = {
    "Unknown","Action","Adventure","Animation","Children","Comedy",
    "Crime","Documentary","Drama","Fantasy","Film-Noir","Horror",
    "Musical","Mystery","Romance","Sci-Fi","Thriller","War","Western"
};

std::vector<Record> MovieParser::parse(const std::string& moviesPath,
                                        const std::string& ratingsPath) {
    std::map<int, Record> records;

    // Leer u.item
    std::ifstream moviesFile(moviesPath);
    std::string line;
    while (std::getline(moviesFile, line)) {
        if (line.empty()) continue;
        try {
            std::stringstream ss(line);
            std::string token;
            std::vector<std::string> fields;
            while (std::getline(ss, token, '|'))
                fields.push_back(token);

            if (fields.size() < 5) continue;

            int id = std::stoi(fields[0]);
            std::string title  = fields[1];
            // campos de género empiezan en índice 5
            std::string genres = "";
            for (int i = 0; i < (int)GENRE_NAMES.size(); i++) {
                int col = 5 + i;
                if (col < (int)fields.size() && fields[col] == "1") {
                    if (!genres.empty()) genres += "|";
                    genres += GENRE_NAMES[i];
                }
            }

            records[id].movieId     = id;
            records[id].title       = title;
            records[id].genres      = genres;
            records[id].avgRating   = 0.0;
            records[id].ratingCount = 0;
        } catch (...) { continue; }
    }

    // Leer u.data — formato: userId\tmovieId\trating\ttimestamp
    std::ifstream ratingsFile(ratingsPath);
    while (std::getline(ratingsFile, line)) {
        if (line.empty()) continue;
        try {
            std::stringstream ss(line);
            std::string userStr, movieStr, ratingStr, tsStr;
            std::getline(ss, userStr,   '\t');
            std::getline(ss, movieStr,  '\t');
            std::getline(ss, ratingStr, '\t');
            if (movieStr.empty() || ratingStr.empty()) continue;
            int    movieId = std::stoi(movieStr);
            double rating  = std::stod(ratingStr);
            if (records.count(movieId)) {
                records[movieId].avgRating += rating;
                records[movieId].ratingCount++;
            }
        } catch (...) { continue; }
    }

    // Calcular promedios
    std::vector<Record> result;
    for (auto& pair : records) {
        Record& r = pair.second;
        if (r.ratingCount > 0)
            r.avgRating = r.avgRating / r.ratingCount;
        result.push_back(r);
    }
    return result;
}
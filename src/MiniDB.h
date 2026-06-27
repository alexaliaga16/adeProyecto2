#pragma once
#include <vector>
#include <string>
#include <stdexcept>
#include "Record.h"
#include "HashTable.h"
#include "RBTree.h"

class MiniDB {
private:
    HashTable<int, Record> recordsById;
    RBTree scoreIndex;

public:
    MiniDB() : recordsById(20011) {}

    // ── INSERT ──────────────────────────────────────────
    void insertRecord(const Record& r) {
        recordsById.insert(r.movieId, r);
        scoreIndex.insert(r.avgRating, r.movieId);
    }

    // ── DELETE ──────────────────────────────────────────
    void deleteRecord(int id) {
        Record r = recordsById.get(id);
        scoreIndex.remove(r.avgRating, id);
        recordsById.remove(id);
    }

    // ── UPDATE RATING ───────────────────────────────────
    void updateRating(int id, double newRating) {
        Record r = recordsById.get(id);
        scoreIndex.remove(r.avgRating, id);
        r.avgRating = newRating;
        recordsById.update(id, r);
        scoreIndex.insert(newRating, id);
    }

    // ── FIND BY ID ──────────────────────────────────────
    Record findById(int id) {
        return recordsById.get(id);
    }

    bool contains(int id) {
        return recordsById.contains(id);
    }

    // ── FIND EQUAL ──────────────────────────────────────
    std::vector<Record> findEqual(double rating) {
        std::vector<int> ids = scoreIndex.search(rating);
        std::vector<Record> result;
        for (int id : ids) result.push_back(recordsById.get(id));
        return result;
    }

    // ── FIND BETWEEN ────────────────────────────────────
    std::vector<Record> findBetween(double l, double r) {
        std::vector<int> ids = scoreIndex.rangeQuery(l, r);
        std::vector<Record> result;
        for (int id : ids) result.push_back(recordsById.get(id));
        return result;
    }

    // ── COUNT BETWEEN ───────────────────────────────────
    int countBetween(double l, double r) {
        return scoreIndex.countRange(l, r);
    }

    // ── TOP K ───────────────────────────────────────────
    std::vector<Record> topK(int k) {
        std::vector<int> ids = scoreIndex.topK(k);
        std::vector<Record> result;
        for (int id : ids) result.push_back(recordsById.get(id));
        return result;
    }

    // ── MEDIAN ──────────────────────────────────────────
    double median() {
        return scoreIndex.median();
    }

    // ── PERCENTILE ──────────────────────────────────────
    double percentile(double p) {
        return scoreIndex.percentile(p);
    }

    // ── RANK ────────────────────────────────────────────
    int rank(double rating) {
        return scoreIndex.rank(rating);
    }

    // ── ESCANEO LINEAL (para comparación experimental) ──
    std::vector<Record> linearScan(double l, double r) {
        // simula búsqueda ingenua — O(n)
        // necesitamos iterar todos los records
        // usamos el RBT en inorder para obtenerlos todos
        std::vector<int> all = scoreIndex.rangeQuery(0.0, 5.0);
        std::vector<Record> result;
        for (int id : all) {
            Record rec = recordsById.get(id);
            if (rec.avgRating >= l && rec.avgRating <= r)
                result.push_back(rec);
        }
        return result;
    }

    RBTree* getIndex() { return &scoreIndex; }
    int size() { return recordsById.size(); }
};
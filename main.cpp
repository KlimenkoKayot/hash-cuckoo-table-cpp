#include <iostream>
#include <vector>
#include <random>

using namespace std;

template <typename T>
class HashCuckooTable {
private:
    struct Entry {
        T value_;
        bool used_;
        Entry() : used_(false), value_() {}
    };

    size_t size_;      // количество элементов
    size_t cap_;       // капасици таблиц
    size_t seed_;      // seed для первой хеш-функции
    size_t seed2_;     // seed для второй хеш-функции
    vector<Entry> table_;
    vector<Entry> table2_;

    size_t hashFirst(const T& value) const {
        return (hash<T>()(value) * seed_) % cap_;
    }

    size_t hashSecond(const T& value) const {
        return (hash<T>()(value) * seed2_) % cap_;
    }

    void generateSeeds() {
        random_device rd;
        mt19937_64 gen(rd());
        uniform_int_distribution<size_t> dist(1, 1000000007ULL);

        seed_ = dist(gen);
        seed2_ = dist(gen);

        while (seed2_ == seed_) {
            seed2_ = dist(gen);
        }
    }

    // возвращает true если нашлась свободная ячейка
    bool tryInsert(const T& value) {
        size_t firstHash = hashFirst(value);
        if (!table_[firstHash].used_) {
            table_[firstHash].value_ = value;
            table_[firstHash].used_ = true;
            return true;
        }

        size_t secondHash = hashSecond(value);
        if (!table2_[secondHash].used_) {
            table2_[secondHash].value_ = value;
            table2_[secondHash].used_ = true;
            return true;
        }

        return false;
    }

    void rehash() {
        vector<T> elements;

        for (size_t i = 0; i < cap_; ++i) {
            if (table_[i].used_) {
                elements.push_back(table_[i].value_);
            }
            if (table2_[i].used_) {
                elements.push_back(table2_[i].value_);
            }
        }

        table_.assign(cap_, Entry());
        table2_.assign(cap_, Entry());
        size_ = 0;

        generateSeeds();

        for (const T& elem : elements) {
            Add(elem);
        }
    }

    void resize() {
        vector<T> elements;

        for (size_t i = 0; i < cap_; ++i) {
            if (table_[i].used_) {
                elements.push_back(table_[i].value_);
            }
            if (table2_[i].used_) {
                elements.push_back(table2_[i].value_);
            }
        }

        cap_ *= 2;
        table_.assign(cap_, Entry());
        table2_.assign(cap_, Entry());
        size_ = 0;

        generateSeeds();

        for (const T& elem : elements) {
            Add(elem);
        }
    }

public:
    HashCuckooTable(size_t cap = 8) : size_(0), cap_(cap) {
        table_.resize(cap_);
        table2_.resize(cap_);
        generateSeeds();
    }

    void Add(const T& value) {
        if (Contains(value)) {
            return;
        }

        if (size_ >= cap_ / 2) {
            resize();
        }

        if (tryInsert(value)) {
            size_++;
            return;
        }

        T current = value;
        size_t maxIterations = cap_ * 2;
        bool useFirstTable = true;

        for (size_t i = 0; i < maxIterations; ++i) {
            if (useFirstTable) {
                size_t pos = hashFirst(current);

                if (!table_[pos].used_) {
                    table_[pos].value_ = current;
                    table_[pos].used_ = true;
                    size_++;
                    return;
                }

                T evicted = table_[pos].value_;
                table_[pos].value_ = current;
                current = evicted;

            } else {
                size_t pos = hashSecond(current);

                if (!table2_[pos].used_) {
                    table2_[pos].value_ = current;
                    table2_[pos].used_ = true;
                    size_++;
                    return;
                }

                T evicted = table2_[pos].value_;
                table2_[pos].value_ = current;
                current = evicted;
            }
            // чтобы таблицы были заполнены +- одинаково
            useFirstTable = !useFirstTable;
        }

        rehash();
        Add(current);
    }

    void Remove(const T& value) {
        size_t pos1 = hashFirst(value);
        if (table_[pos1].used_ && table_[pos1].value_ == value) {
            table_[pos1].used_ = false;
            size_--;
            return;
        }

        size_t pos2 = hashSecond(value);
        if (table2_[pos2].used_ && table2_[pos2].value_ == value) {
            table2_[pos2].used_ = false;
            size_--;
            return;
        }
    }

    bool Contains(const T& value) const {
        size_t pos1 = hashFirst(value);
        if (table_[pos1].used_ && table_[pos1].value_ == value) {
            return true;
        }

        size_t pos2 = hashSecond(value);
        if (table2_[pos2].used_ && table2_[pos2].value_ == value) {
            return true;
        }

        return false;
    }
};

#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

struct Book {
    int id = 0;
    std::string title;
    std::string author;
    std::string genre;
    int year = 2025;
    double rating = 4.0;
    int totalCopies = 1;
    std::string tags;
    std::string description;
    bool borrowed = false;
    bool favorite = false;

    int availableCopies() const { return totalCopies - (borrowed ? 1 : 0); }
};

enum class SortBy { Relevance, Title, Rating, Newest, Availability };

struct SearchHit {
    int id;
    double score;
};

struct Recommendation {
    int id;
    double score;
    std::string reason;
};

struct LibraryStats {
    int titles = 0;
    int copies = 0;
    int available = 0;
    int borrowed = 0;
    int favorites = 0;
    double averageRating = 0.0;
};

class LibraryEngine {
public:
    explicit LibraryEngine(std::filesystem::path dataFile);

    const std::vector<Book>& books() const { return books_; }
    const Book* get(int id) const;
    std::vector<SearchHit> search(const std::string& query,
                                  const std::string& genre,
                                  SortBy sort) const;
    std::vector<Recommendation> recommend(int selectedId, size_t limit = 6) const;
    std::vector<std::string> genres() const;
    LibraryStats stats() const;

    bool add(Book book, std::string* error = nullptr);
    bool update(Book book, std::string* error = nullptr);
    bool erase(int id);
    bool toggleBorrow(int id, std::string* error = nullptr);
    bool toggleFavorite(int id);
    bool exportCsv(const std::filesystem::path& path) const;
    void resetDemoData();
    const std::filesystem::path& dataFile() const { return dataFile_; }

private:
    std::filesystem::path dataFile_;
    std::vector<Book> books_;
    std::unordered_map<std::string, std::vector<int>> invertedIndex_;
    int nextId_ = 1;

    void rebuildIndex();
    bool load();
    bool save() const;
    static bool validate(Book& book, std::string* error);
    static std::vector<std::string> tokenize(const std::string& text);
    static std::string lowercase(const std::string& text);
    static double similarity(const Book& source, const Book& candidate);
};

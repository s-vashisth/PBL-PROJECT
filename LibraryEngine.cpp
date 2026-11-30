#include "LibraryEngine.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <queue>
#include <set>
#include <sstream>
#include <unordered_set>

namespace {
std::string flatten(std::string s) {
    for (char& c : s) {
        if (c == '\r' || c == '\n' || c == '\t') c = ' ';
    }
    return s;
}

std::string trim(std::string s) {
    const auto a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    const auto b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

std::string csvCell(const std::string& s) {
    std::string r = "\"";
    for (char c : s) {
        if (c == '"') r += "\"\"";
        else if (c == '\r' || c == '\n') r += ' ';
        else r += c;
    }
    return r + '"';
}

const std::vector<Book>& initialBooks() {
    static const std::vector<Book> sample = {
        {1,"Clean Code","Robert C. Martin","Programming",2008,4.6,4,"code,craft,refactoring,engineering","Practical principles for readable and maintainable software."},
        {2,"The Pragmatic Programmer","Andrew Hunt, David Thomas","Programming",2019,4.8,3,"code,craft,debugging,engineering","A hands-on guide to developing strong software engineering habits."},
        {3,"C++ Primer","Stanley B. Lippman","Programming",2012,4.6,4,"c++,stl,language,development","Learn modern C++ from foundational syntax to advanced language features."},
        {4,"Effective Modern C++","Scott Meyers","Programming",2014,4.8,2,"c++,stl,performance,templates","Guidelines for writing safe and expressive modern C++ code."},
        {5,"Design Patterns","Erich Gamma et al.","Programming",1994,4.5,3,"oop,architecture,design,patterns","Reusable object-oriented design patterns for robust systems."},
        {6,"Introduction to Algorithms","Cormen, Leiserson et al.","Algorithms",2022,4.9,5,"sorting,graphs,dynamic programming,complexity","A comprehensive reference for algorithms and data structures."},
        {7,"Grokking Algorithms","Aditya Bhargava","Algorithms",2016,4.7,4,"sorting,search,graphs,greedy","Illustrated introduction to searching, sorting, and graph algorithms."},
        {8,"The Algorithm Design Manual","Steven Skiena","Algorithms",2020,4.8,3,"graphs,complexity,optimization,search","Strategies and practical patterns for designing algorithms."},
        {9,"Algorithms","Robert Sedgewick, Kevin Wayne","Algorithms",2011,4.7,3,"sorting,graphs,data structures,java","Fundamental algorithms with analysis and implementation techniques."},
        {10,"Computer Organization and Design","Patterson, Hennessy","Computer Systems",2020,4.8,4,"cpu,pipeline,architecture,hardware","Processor organization, pipelining, memory, and instruction sets."},
        {11,"Structured Computer Organization","Andrew S. Tanenbaum","Computer Systems",2013,4.5,3,"cpu,digital logic,architecture,hardware","Understanding computer hardware across multiple levels."},
        {12,"Computer Architecture: A Quantitative Approach","Hennessy, Patterson","Computer Systems",2017,4.8,2,"cpu,pipeline,cache,performance","Quantitative evaluation of modern processor design."},
        {13,"Operating System Concepts","Silberschatz, Galvin, Gagne","Computer Systems",2018,4.6,5,"os,process,scheduling,memory","Processes, threads, concurrency, memory, and file systems."},
        {14,"Modern Operating Systems","Andrew S. Tanenbaum","Computer Systems",2014,4.6,3,"os,process,scheduling,security","Architecture and implementation of contemporary operating systems."},
        {15,"Computer Networks","Andrew S. Tanenbaum","Networking",2021,4.7,4,"tcp,ip,routing,protocols","Layered networking, routing, transport, and network security."},
        {16,"TCP/IP Illustrated","W. Richard Stevens","Networking",2011,4.8,2,"tcp,ip,packets,protocols","A packet-level explanation of the TCP/IP protocol family."},
        {17,"Data Communications and Networking","Behrouz A. Forouzan","Networking",2012,4.5,3,"osi,network,crc,routing","Foundations of data communication and computer networks."},
        {18,"Python Crash Course","Eric Matthes","Programming",2023,4.7,4,"python,projects,automation","Practical Python essentials with hands-on projects."},
        {19,"Hands-On Machine Learning","Aurelien Geron","Data Science",2022,4.9,3,"python,ml,neural networks,scikit-learn","Build practical machine learning systems from concept to deployment."},
        {20,"Deep Learning","Ian Goodfellow et al.","Data Science",2016,4.7,3,"ml,neural networks,mathematics","The foundations of deep neural network methods."},
        {21,"Pattern Recognition and Machine Learning","Christopher Bishop","Data Science",2006,4.7,2,"probability,statistics,ml","Mathematical treatment of statistical machine learning."},
        {22,"Introduction to Linear Algebra","Gilbert Strang","Mathematics",2016,4.8,3,"matrices,vectors,pca,mathematics","Vector spaces, eigenvalues, and core linear algebra methods."},
        {23,"Discrete Mathematics and Its Applications","Kenneth Rosen","Mathematics",2018,4.5,4,"sets,graphs,logic,combinatorics","Discrete structures used throughout computer science."},
        {24,"A Brief History of Time","Stephen Hawking","Science",1988,4.6,3,"space,cosmology,physics","An approachable exploration of the universe and fundamental physics."},
        {25,"Cosmos","Carl Sagan","Science",1980,4.8,3,"space,astronomy,cosmology","A journey through scientific discovery and the universe."},
        {26,"Sapiens","Yuval Noah Harari","History",2011,4.6,3,"humanity,civilization,society","A broad history of humankind and its institutions."},
        {27,"Atomic Habits","James Clear","Business",2018,4.8,6,"productivity,habits,goals","Small behavioral changes with a focus on lasting improvement."},
        {28,"Deep Work","Cal Newport","Business",2016,4.7,3,"focus,productivity,career","Strategies for sustained, distraction-free concentration."},
        {29,"The Lean Startup","Eric Ries","Business",2011,4.5,3,"startup,product,innovation","An iterative approach to product development and entrepreneurship."},
        {30,"Zero to One","Peter Thiel","Business",2014,4.5,4,"startup,innovation,technology","A perspective on building new products and enduring companies."},
        {31,"The Psychology of Money","Morgan Housel","Business",2020,4.7,4,"finance,decision making,behavior","Stories about financial choices and long-term thinking."},
        {32,"1984","George Orwell","Fiction",1949,4.8,4,"dystopia,society,politics","A cautionary novel about power and surveillance."},
        {33,"Dune","Frank Herbert","Fiction",1965,4.8,3,"science fiction,space,politics","An epic tale of power, ecology, and destiny on Arrakis."},
        {34,"Project Hail Mary","Andy Weir","Fiction",2021,4.9,3,"science fiction,space,science","A scientist solves an impossible problem far from Earth."},
        {35,"The Martian","Andy Weir","Fiction",2011,4.8,4,"science fiction,space,survival","A resourceful astronaut uses engineering to survive on Mars."},
        {36,"The Hobbit","J. R. R. Tolkien","Fiction",1937,4.8,5,"fantasy,adventure,journey","A reluctant hero journeys beyond his quiet homeland."}
    };
    return sample;
}
}  // namespace

std::string LibraryEngine::lowercase(const std::string& text) {
    std::string out = text;
    for (char& c : out) {
        unsigned char v = static_cast<unsigned char>(c);
        if (v >= 'A' && v <= 'Z') c = static_cast<char>(v + 32);
    }
    return out;
}

std::vector<std::string> LibraryEngine::tokenize(const std::string& text) {
    std::vector<std::string> result;
    std::string token;
    for (unsigned char c : text) {
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                            (c >= '0' && c <= '9') || c >= 128;
        if (letter) token.push_back(static_cast<char>(c));
        else if (!token.empty()) {
            result.push_back(lowercase(token));
            token.clear();
        }
    }
    if (!token.empty()) result.push_back(lowercase(token));
    return result;
}

LibraryEngine::LibraryEngine(std::filesystem::path dataFile)
    : dataFile_(std::move(dataFile)) {
    if (!load()) resetDemoData();
    else rebuildIndex();
}

const Book* LibraryEngine::get(int id) const {
    for (const auto& book : books_) if (book.id == id) return &book;
    return nullptr;
}

void LibraryEngine::rebuildIndex() {
    invertedIndex_.clear();
    for (const auto& book : books_) {
        const std::string searchable = book.title + " " + book.author + " " +
            book.genre + " " + book.tags + " " + book.description;
        std::unordered_set<std::string> unique;
        for (const auto& term : tokenize(searchable)) unique.insert(term);
        for (const auto& term : unique) invertedIndex_[term].push_back(book.id);
    }
}

bool LibraryEngine::load() {
    std::ifstream in(dataFile_, std::ios::binary);
    if (!in) return false;
    std::string header;
    if (!std::getline(in, header) || header != "DLE2") return false;
    std::vector<Book> restored;
    std::unordered_set<int> seen;
    std::string line;
    int maxId = 0;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        Book book;
        int borrowed = 0, favorite = 0;
        std::istringstream ss(line);
        if (!(ss >> book.id >> std::quoted(book.title) >> std::quoted(book.author) >>
                  std::quoted(book.genre) >> book.year >> book.rating >> book.totalCopies >>
                  std::quoted(book.tags) >> std::quoted(book.description) >> borrowed >> favorite)) {
            return false;
        }
        if (book.id <= 0 || seen.count(book.id) || (borrowed != 0 && borrowed != 1) ||
            (favorite != 0 && favorite != 1)) return false;
        book.borrowed = borrowed != 0;
        book.favorite = favorite != 0;
        if (!validate(book, nullptr)) return false;
        seen.insert(book.id);
        maxId = std::max(maxId, book.id);
        restored.push_back(std::move(book));
    }
    books_ = std::move(restored);
    nextId_ = maxId + 1;
    return true;
}

bool LibraryEngine::save() const {
    std::error_code ec;
    std::filesystem::create_directories(dataFile_.parent_path(), ec);
    if (ec) return false;
    const std::filesystem::path temp = dataFile_.wstring() + L".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out << "DLE2\n" << std::setprecision(15);
        for (const auto& b : books_) {
            out << b.id << ' ' << std::quoted(flatten(b.title)) << ' '
                << std::quoted(flatten(b.author)) << ' ' << std::quoted(flatten(b.genre)) << ' '
                << b.year << ' ' << b.rating << ' ' << b.totalCopies << ' '
                << std::quoted(flatten(b.tags)) << ' ' << std::quoted(flatten(b.description))
                << ' ' << int(b.borrowed) << ' ' << int(b.favorite) << '\n';
        }
        out.flush();
        if (!out.good()) return false;
    }
    // On Windows, rename cannot replace an existing file. Use a backup to keep the
    // original data recoverable if a replacement fails.
    std::filesystem::path backup = dataFile_.wstring() + L".bak";
    std::filesystem::remove(backup, ec);
    ec.clear();
    if (std::filesystem::exists(dataFile_)) {
        std::filesystem::rename(dataFile_, backup, ec);
        if (ec) { std::filesystem::remove(temp); return false; }
    }
    ec.clear();
    std::filesystem::rename(temp, dataFile_, ec);
    if (ec) {
        std::error_code restoreError;
        if (std::filesystem::exists(backup)) std::filesystem::rename(backup, dataFile_, restoreError);
        return false;
    }
    std::filesystem::remove(backup, ec);
    return true;
}

bool LibraryEngine::validate(Book& b, std::string* error) {
    b.title = trim(flatten(b.title));
    b.author = trim(flatten(b.author));
    b.genre = trim(flatten(b.genre));
    b.tags = trim(flatten(b.tags));
    b.description = trim(flatten(b.description));
    if (b.title.empty() || b.author.empty() || b.genre.empty()) {
        if (error) *error = "Title, author, and genre are required.";
        return false;
    }
    if (b.title.size() > 160 || b.author.size() > 160 || b.genre.size() > 80 ||
        b.tags.size() > 500 || b.description.size() > 4000) {
        if (error) *error = "Text is too long for one or more fields.";
        return false;
    }
    if (b.year < 1450 || b.year > 2100 || b.totalCopies < 1 || b.totalCopies > 9999 ||
        !std::isfinite(b.rating) || b.rating < 0 || b.rating > 5 ||
        (b.borrowed && b.totalCopies < 1)) {
        if (error) *error = "Check year (1450-2100), copies (1-9999), and rating (0-5).";
        return false;
    }
    return true;
}

bool LibraryEngine::add(Book book, std::string* error) {
    if (!validate(book, error)) return false;
    book.id = nextId_++;
    book.borrowed = false;
    book.favorite = false;
    books_.push_back(std::move(book));
    rebuildIndex();
    return save();
}

bool LibraryEngine::update(Book book, std::string* error) {
    if (!validate(book, error)) return false;
    for (auto& current : books_) {
        if (current.id == book.id) {
            // Borrow / favorite state cannot accidentally be wiped by the editor.
            book.borrowed = current.borrowed;
            book.favorite = current.favorite;
            current = std::move(book);
            rebuildIndex();
            return save();
        }
    }
    if (error) *error = "Book not found.";
    return false;
}

bool LibraryEngine::erase(int id) {
    const size_t oldSize = books_.size();
    books_.erase(std::remove_if(books_.begin(), books_.end(),
                 [id](const Book& b) { return b.id == id; }), books_.end());
    if (books_.size() == oldSize) return false;
    rebuildIndex();
    return save();
}

bool LibraryEngine::toggleBorrow(int id, std::string* error) {
    for (auto& b : books_) if (b.id == id) {
        if (!b.borrowed && b.availableCopies() == 0) {
            if (error) *error = "No available copies of this book.";
            return false;
        }
        b.borrowed = !b.borrowed;
        return save();
    }
    if (error) *error = "Book not found.";
    return false;
}

bool LibraryEngine::toggleFavorite(int id) {
    for (auto& b : books_) if (b.id == id) {
        b.favorite = !b.favorite;
        return save();
    }
    return false;
}

std::vector<SearchHit> LibraryEngine::search(const std::string& query,
                                             const std::string& genre,
                                             SortBy sort) const {
    const auto terms = tokenize(query);
    std::unordered_map<int, int> matches;
    if (!terms.empty()) {
        std::unordered_set<std::string> distinct(terms.begin(), terms.end());
        for (const auto& word : distinct) {
            auto it = invertedIndex_.find(word);
            if (it == invertedIndex_.end()) return {};
            for (int id : it->second) ++matches[id];
        }
        for (auto it = matches.begin(); it != matches.end();) {
            if (it->second != static_cast<int>(distinct.size())) it = matches.erase(it);
            else ++it;
        }
    }

    std::vector<SearchHit> result;
    for (const auto& b : books_) {
        if (genre != "All genres" && b.genre != genre) continue;
        if (!terms.empty() && !matches.count(b.id)) continue;
        double score = 0;
        const std::string title = lowercase(b.title), author = lowercase(b.author);
        const std::string tags = lowercase(b.tags), category = lowercase(b.genre);
        const std::string detail = lowercase(b.description);
        for (const std::string& term : terms) {
            if (title.find(term) != std::string::npos) score += 8;
            if (author.find(term) != std::string::npos) score += 5;
            if (tags.find(term) != std::string::npos) score += 4;
            if (category.find(term) != std::string::npos) score += 3;
            if (detail.find(term) != std::string::npos) score += 1;
        }
        if (!trim(query).empty() && title.find(lowercase(trim(query))) != std::string::npos) score += 12;
        score += b.rating * 0.04;
        result.push_back({b.id, score});
    }
    // O(1) average lookup during comparison keeps sorting O(n log n).
    std::unordered_map<int, const Book*> byId;
    byId.reserve(books_.size());
    for (const auto& book : books_) byId.emplace(book.id, &book);
    std::sort(result.begin(), result.end(), [&](const SearchHit& a, const SearchHit& c) {
        const Book* p = byId.at(a.id);
        const Book* q = byId.at(c.id);
        switch (sort) {
            case SortBy::Title:
                if (lowercase(p->title) != lowercase(q->title))
                    return lowercase(p->title) < lowercase(q->title);
                break;
            case SortBy::Rating:
                if (p->rating != q->rating) return p->rating > q->rating;
                break;
            case SortBy::Newest:
                if (p->year != q->year) return p->year > q->year;
                break;
            case SortBy::Availability:
                if (p->availableCopies() != q->availableCopies())
                    return p->availableCopies() > q->availableCopies();
                break;
            case SortBy::Relevance:
                if (a.score != c.score) return a.score > c.score;
                break;
        }
        return lowercase(p->title) < lowercase(q->title);
    });
    return result;
}

double LibraryEngine::similarity(const Book& source, const Book& target) {
    double score = 0;
    if (source.genre == target.genre) score += 5.0;
    if (lowercase(source.author) == lowercase(target.author)) score += 2.5;
    std::unordered_set<std::string> a, b;
    for (const auto& s : tokenize(source.tags)) a.insert(s);
    for (const auto& s : tokenize(target.tags)) b.insert(s);
    int shared = 0;
    for (const auto& s : a) if (b.count(s)) ++shared;
    const int total = static_cast<int>(a.size() + b.size()) - shared;
    if (total > 0) score += 6.0 * shared / total;
    return score;
}

std::vector<Recommendation> LibraryEngine::recommend(int selectedId, size_t limit) const {
    const Book* selected = get(selectedId);
    std::vector<const Book*> preferences;
    for (const auto& b : books_) if (b.favorite || b.borrowed) preferences.push_back(&b);
    struct ScoreItem {
        Recommendation rec;
        bool operator<(const ScoreItem& other) const { return rec.score < other.rec.score; }
    };
    std::priority_queue<ScoreItem> heap;
    for (const auto& candidate : books_) {
        if (selected && candidate.id == selected->id) continue;
        double score = candidate.rating * 0.28;
        std::string reason = "Highly rated";
        double strongest = 0;
        if (selected) {
            const double s = similarity(*selected, candidate) * 1.35;
            score += s;
            if (s > strongest) {
                strongest = s;
                reason = selected->genre == candidate.genre ? "Similar genre" : "Matching topics";
                if (lowercase(selected->author) == lowercase(candidate.author)) reason = "Same author";
            }
        }
        for (const auto* liked : preferences) {
            if (liked->id == candidate.id || (selected && liked->id == selected->id)) continue;
            const double s = similarity(*liked, candidate) * 0.40;
            score += s;
            if (s > strongest) {
                strongest = s;
                reason = "Based on your shelf";
            }
        }
        if (candidate.favorite) score += 0.6;
        if (candidate.availableCopies() > 0) score += 0.15;
        heap.push({{candidate.id, score, reason}});
    }
    std::vector<Recommendation> ranked;
    while (!heap.empty() && ranked.size() < limit) {
        ranked.push_back(heap.top().rec);
        heap.pop();
    }
    return ranked;
}

std::vector<std::string> LibraryEngine::genres() const {
    std::set<std::string> unique;
    for (const auto& b : books_) unique.insert(b.genre);
    return {unique.begin(), unique.end()};
}

LibraryStats LibraryEngine::stats() const {
    LibraryStats s;
    s.titles = static_cast<int>(books_.size());
    for (const auto& b : books_) {
        s.copies += b.totalCopies;
        s.available += b.availableCopies();
        s.borrowed += static_cast<int>(b.borrowed);
        s.favorites += static_cast<int>(b.favorite);
        s.averageRating += b.rating;
    }
    if (s.titles) s.averageRating /= s.titles;
    return s;
}

bool LibraryEngine::exportCsv(const std::filesystem::path& path) const {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << "ID,Title,Author,Genre,Year,Rating,Total Copies,Available Copies,Borrowed,Favorite,Tags,Description\r\n";
    for (const auto& b : books_) {
        out << b.id << ',' << csvCell(b.title) << ',' << csvCell(b.author) << ',' <<
            csvCell(b.genre) << ',' << b.year << ',' << b.rating << ',' << b.totalCopies << ',' <<
            b.availableCopies() << ',' << (b.borrowed ? "Yes" : "No") << ',' <<
            (b.favorite ? "Yes" : "No") << ',' << csvCell(b.tags) << ',' <<
            csvCell(b.description) << "\r\n";
    }
    return out.good();
}

void LibraryEngine::resetDemoData() {
    books_ = initialBooks();
    nextId_ = 1;
    for (const auto& book : books_) nextId_ = std::max(nextId_, book.id + 1);
    rebuildIndex();
    save();
}

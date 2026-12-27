#pragma once
#include <initializer_list>
#include <string>
#include <vector>

// Search keys only. Preserve the original bytes for display, IDs, paths and URLs.
class CatalogSearch {
public:
    explicit CatalogSearch(const std::string& query) {
        const auto key = Fold(query);
        for (size_t at = 0; at < key.size();) {
            const size_t end = key.find(' ', at);
            if (end != at) words_.push_back(key.substr(at, end - at));
            if (end == std::string::npos) break;
            at = end + 1;
        }
    }
    bool Matches(const std::string& name) const {
        return words_.empty() || ContainsAll(Fold(name));
    }
    bool MatchesFields(std::initializer_list<const std::string*> fields) const {
        if (words_.empty()) return true;
        std::string key;
        for (const auto* field : fields) {
            if (!key.empty()) key += ' ';
            key += Fold(*field);
        }
        return ContainsAll(key);
    }
private:
    std::vector<std::string> words_;
    bool ContainsAll(const std::string& key) const {
        for (const auto& word : words_)
            if (key.find(word) == std::string::npos) return false;
        return true;
    }
    static std::string Fold(const std::string& text) {
        std::string key;
        key.reserve(text.size());
        for (size_t i = 0; i < text.size(); ++i) {
            unsigned char c = text[i];
            const unsigned char next = i+1 < text.size() ? text[i+1] : 0;
            if (c == 0xc3 && next >= 0x80 && next <= 0xbf) {
                // Latin-1 letters with Portuguese and Spanish diacritics.
                const unsigned mark = next & 31;
                if (mark <= 5) c = 'a';
                else if (mark == 7) c = 'c';
                else if (mark >= 8 && mark <= 11) c = 'e';
                else if (mark >= 12 && mark <= 15) c = 'i';
                else if (mark == 17) c = 'n';
                else if (mark >= 18 && mark <= 22) c = 'o';
                else if (mark >= 25 && mark <= 28) c = 'u';
                if (c != 0xc3) ++i;
            } else if (c == 0xcc && ((next <= 0x83 && next >= 0x80) || next == 0x88 || next == 0xa7)) {
                ++i; // Decomposed accents, e.g. a + combining tilde.
                continue;
            }
            if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
            key += c <= ' ' ? ' ' : char(c);
        }
        return key;
    }
};

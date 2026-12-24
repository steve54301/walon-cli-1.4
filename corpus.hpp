// corpus.hpp — parallel French/Walloon/English sentences (included from walon.cpp after grammar.hpp).
//
// Used for:
//   -x / --examples   example sentences under each dictionary answer
//   --corpus          search the sentences directly (English, French or Walloon input)
//   -g                whole-sentence match against the parallel text first
//
// Data: corpus.tsv (french <TAB> walloon <TAB> english <TAB> source), compiled in as
// corpus_data.inc. A two-column file (french, walloon) still loads.

#pragma once

struct CPair {
    std::string fr, wa, en, src;
    std::string nfr, nwa, nen;   // normalised for word search: " w1 w2 ... "
    const std::string& text(int side) const { return side == 0 ? fr : side == 1 ? wa : en; }
    const std::string& norm(int side) const { return side == 0 ? nfr : side == 1 ? nwa : nen; }
};
enum { CS_FR = 0, CS_WA = 1, CS_EN = 2 };
static std::vector<CPair> gCorpus;

// lowercase, curly quotes -> ', split elision (l'homme -> l' homme), punctuation -> space
static std::string corpusNorm(const std::string& s) {
    std::u32string u = lowerU(toU32(s)), o = U" ";
    for (char32_t c : u) {
        if (c == U'\'') { o += U"' "; continue; }
        bool word = (c >= U'a' && c <= U'z') || (c >= U'0' && c <= U'9') || c == U'-' || c >= 0xC0;
        if (c == U'«' || c == U'»' || c == U'—' || c == U'–' || c == U'…' || c == 0xA0 || c == 0x202F) word = false;
        o += word ? c : U' ';
    }
    o += U' ';
    std::u32string r;
    for (char32_t c : o) if (!(c == U' ' && !r.empty() && r.back() == U' ')) r += c;
    return toU8(r);
}

static void loadCorpus(std::istream& in) {
    std::string line;
    bool first = true;
    int cFr = 0, cWa = 1, cEn = -1, cSrc = 2;    // header-less default: french, walloon, source
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto f = split(line, "\t");
        if (first) {
            first = false;
            if (!f.empty() && lower(f[0]) == "french") {
                cFr = cWa = cEn = cSrc = -1;
                for (int i = 0; i < (int)f.size(); ++i) {
                    std::string h = lower(trim(f[i]));
                    if (h == "french") cFr = i; else if (h == "walloon") cWa = i;
                    else if (h == "english") cEn = i; else if (h == "source") cSrc = i;
                }
                continue;
            }
        }
        auto col = [&](int c) { return c >= 0 && c < (int)f.size() ? f[c] : std::string(); };
        CPair p;
        p.fr = col(cFr); p.wa = col(cWa); p.en = col(cEn); p.src = col(cSrc);
        if (p.fr.empty() || p.wa.empty()) continue;
        p.nfr = corpusNorm(p.fr);
        p.nwa = corpusNorm(p.wa);
        p.nen = corpusNorm(p.en);
        gCorpus.push_back(std::move(p));
    }
}

static size_t corpusCount(const std::string& phrase, int side) {
    std::string q = corpusNorm(phrase);
    if (q.size() < 3) return 0;
    size_t n = 0;
    for (auto& p : gCorpus) if (p.norm(side).find(q) != std::string::npos) ++n;
    return n;
}

// Whole-sentence match: exact (after normalising), else the closest sentence if it is very close.
struct TMHit { const CPair* p = nullptr; int pct = 0; };
static TMHit corpusSentence(const std::string& s, int side) {
    TMHit best;
    std::string q = corpusNorm(s);
    std::u32string qu = toU32(q);
    if (qu.size() < 6) return best;
    for (auto& p : gCorpus) {
        const std::string& t = p.norm(side);
        if (t.size() < 3) continue;
        if (t == q) { best.p = &p; best.pct = 100; return best; }
        std::u32string tu = toU32(t);
        size_t L = std::max(qu.size(), tu.size());
        if (std::min(qu.size(), tu.size()) * 10 < L * 8) continue;   // lengths too different
        size_t d = levenshtein(qu, tu);
        int pct = (int)(100 - (100 * d) / L);
        if (pct > best.pct) { best.pct = pct; best.p = &p; }
    }
    if (best.pct < 85) best.p = nullptr;
    return best;
}

// Example sentences: searches[side] holds the phrases to look for on that side
// (CS_FR, CS_WA, CS_EN). Sentences that match on more sides come first, so for
// "castle" a sentence with both "castle" and "tchestea" beats one with only "castle".
static std::vector<const CPair*> collectExamples(const std::vector<std::string> searches[3], size_t maxN) {
    std::vector<std::string> q[3];
    for (int side = 0; side < 3; ++side)
        for (auto& w : searches[side]) { std::string n = corpusNorm(w); if (n.size() >= 3) q[side].push_back(n); }
    std::vector<std::pair<int, const CPair*>> found;
    for (auto& p : gCorpus) {
        int sides = 0;
        for (int side = 0; side < 3; ++side)
            for (auto& n : q[side])
                if (p.norm(side).find(n) != std::string::npos) { ++sides; break; }
        if (sides) found.push_back({sides, &p});
    }
    auto readable = [](const CPair* p) { size_t n = p->wa.size(); return (n < 30 || n > 160 ? 1000 : 0) + (int)n; };
    std::stable_sort(found.begin(), found.end(), [&](const std::pair<int, const CPair*>& a, const std::pair<int, const CPair*>& b) {
        if (a.first != b.first) return a.first > b.first;
        return readable(a.second) < readable(b.second);
    });
    std::vector<const CPair*> shown;
    for (auto& f : found) { if (shown.size() >= maxN) break; shown.push_back(f.second); }
    return shown;
}

static void printExamples(const std::vector<std::string> searches[3], size_t maxN, const std::string& indent) {
    for (auto* p : collectExamples(searches, maxN)) {
        std::cout << indent << "wa: " << p->wa << '\n';
        if (!p->en.empty()) std::cout << indent << "en: " << p->en << '\n';
        std::cout << indent << "fr: " << p->fr << '\n';
    }
}

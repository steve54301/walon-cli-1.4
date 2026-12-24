// grammar.hpp — Walloon (rifondou) morphology and simple sentence translation for walon.
// Included by walon.cpp after the dictionary code. Data: grammar.tsv (compiled in as kGrammarData).
//
// What it does
//   * conjugates verbs: irregular tables from grammar.tsv; regular classes -er, -î, -i, -e generated
//   * analyses Walloon verb forms back to the dictionary infinitive (+ tense, person)
//   * English -> Walloon for simple clauses: subject pronoun, auxiliaries (will, did, do, have, be -ing,
//     can, want, going to), negation, object pronouns, articles/possessives/demonstratives with
//     contraction (å, al, ås, do, del, des), adjectives before the noun, feminine agreement, prepositions,
//     yes/no and wh-questions, verb idioms (be hungry -> awè fwin)
//   * Walloon -> English: splits elisions (dj', t', l', n'...), recognises pronouns, clitics, negation
//     (n' ... nén), conjugated verbs, passé composé (awè + participle), aler + infinitive, idioms
//   * reference forms from Lorint Hendschel's grammar Li Croejhete Walone (croejhete.walon.org): imperfect and
//     conditional plurals -ins/-int, -î verbs in -îve, "mete" model (dji met), netyî model (dji neteye),
//     present subjunctive (ki nos tchantanxhe) and passé simple tables, object pronouns (djel voe,
//     dji m' voe, i nel voet nén, i mel dene, dji lî dene, nos lzî dnans), stressed pronouns after a
//     preposition (avou lu, po leye, a zels), c' est da mi, negation with rén / måy / pus / nolu and
//     nén d' + noun, questions with "ç' ki" (cwand ç' ki vos vnoz ?), i fåt ki + subjunctive
//   Limits: one clause at a time works best; no relative clauses or word-order changes beyond the above.

#pragma once

enum Tense { T_PRES = 0, T_IMPF = 1, T_FUT = 2, T_COND = 3, T_PP = 4, T_GER = 5, T_INF = 6, T_PAST = 7, T_SUBJ = 9 };

struct Verb {
    std::string lemma, en, cls;
    std::vector<std::string> f[4];   // pres, impf, fut, cond (6 persons each)
    std::string pp, ger;
    std::vector<std::string> subj, ps; // present subjunctive, passé simple (empty if unknown)
};

// Present subjunctive and passé simple, following the reference forms of the
// online Walloon grammar (croejhete.walon.org): ki dji tchante, ki nos tchantanxhe,
// ki vos tchantoxhe, k' i tchantèxhe; dji tchanta, nos tchantîs, i tchantît.
static void addSubjPs(Verb& v) {
    if (v.f[0].size() < 6) return;
    auto cut = [](const std::string& w, const std::string& e) { return w.size() > e.size() && w.compare(w.size() - e.size(), e.size(), e) == 0 ? w.substr(0, w.size() - e.size()) : std::string(); };
    std::string p1 = v.f[0][3], p2 = v.f[0][4], p3 = v.f[0][5];
    std::string st = cut(p1, "ans");
    if (st.empty()) return;
    std::string s2 = cut(p2, "ez"); if (s2.empty()) s2 = cut(p2, "îz"); if (s2.empty()) s2 = cut(p2, "oz");
    std::string s3 = cut(p3, "èt");
    if (s2.empty() || s3.empty()) return;
    bool iStem = !st.empty() && st.back() == 'i';                   // net-ians: singular stays net-eye
    if (iStem) v.subj = {v.f[0][0], v.f[0][1], v.f[0][2]};
    else v.subj = {st + "e", st + "es", st + "e"};
    v.subj.push_back(st + "anxhe"); v.subj.push_back(s2 + "oxhe"); v.subj.push_back(s3 + "èxhe");
    std::string ps = st;
    if (!ps.empty() && ps.back() == 'y') ps.back() = 'i';          // netyî -> ele netia
    v.ps = {ps + "a", ps + "as", ps + "a", st + "îs", st + "îz", st + "ît"};
}

struct VForm { std::string lemma; int tense; int person; };   // person 0..5, -1 = any

static std::map<std::string, Verb> gIrr;                       // irregular verbs by lemma
static std::multimap<std::string, VForm> gIrrForms;            // form -> analyses
static std::map<std::string, std::pair<std::string, std::string>> gFunc;   // wa -> (en, role) (first wins)
static std::multimap<std::string, std::pair<std::string, std::string>> gFuncAll;
static std::map<std::string, std::string> gEnFunc;             // en -> wa
static std::vector<std::pair<std::string, std::string>> gIdioms;  // wa phrase (lemma + words) -> en
static std::map<std::string, std::string> gEnPast, gEnPP, gEnBaseOf;   // base->past, base->pp, past/pp->base
static std::set<std::string> gWaVerbs;                         // dictionary words glossed "to ..."
static std::map<std::string, std::string> gWaVerbEn;           // wa infinitive -> English base
// gEnVerb, gNames, gEnWord (learned from the parallel text) are declared in walon.cpp

#ifndef WALON_NO_EMBED
#include "grammar_data.inc"   // static const unsigned char kGrammarData[]; static const size_t kGrammarDataLen;
#endif

static std::vector<std::string> csv6(const std::string& s) {
    auto v = split(s, ",");
    for (auto& x : v) x = trim(x);
    return v;
}

static void loadGrammar(std::istream& in) {
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        auto f = split(line, "\t");
        if (f[0] == "VERB" && f.size() >= 10) {
            Verb v;
            v.lemma = f[1]; v.en = f[2]; v.cls = f[3];
            for (int t = 0; t < 4; ++t) v.f[t] = csv6(f[4 + t]);
            v.pp = f[8]; v.ger = f[9];
            if (f.size() > 10 && !f[10].empty()) v.subj = csv6(f[10]);
            if (f.size() > 11 && !f[11].empty()) v.ps = csv6(f[11]);
            for (int p = 0; p < (int)v.subj.size(); ++p) gIrrForms.insert({v.subj[p], {v.lemma, T_SUBJ, p}});
            for (int p = 0; p < (int)v.ps.size(); ++p) gIrrForms.insert({v.ps[p], {v.lemma, T_PAST, p}});
            for (int t = 0; t < 4; ++t)
                for (int p = 0; p < (int)v.f[t].size(); ++p) {
                    auto alts = split(v.f[t][p], "|");
                    for (auto& a : alts) gIrrForms.insert({a, {v.lemma, t, p}});
                    v.f[t][p] = alts[0];       // the first spelling is used when generating
                }
            for (auto& ppf : split(v.pp, "|")) gIrrForms.insert({ppf, {v.lemma, T_PP, -1}});
            v.pp = split(v.pp, "|")[0];
            gIrrForms.insert({v.ger, {v.lemma, T_GER, -1}});
            gIrrForms.insert({v.lemma, {v.lemma, T_INF, -1}});
            gIrr[v.lemma] = v;
        } else if (f[0] == "FUNC" && f.size() >= 4) {
            gFunc.insert({f[1], {f[2], f[3]}});
            gFuncAll.insert({f[1], {f[2], f[3]}});
        } else if (f[0] == "ENFUNC" && f.size() >= 3) {
            gEnFunc[f[1]] = f[2];
        } else if (f[0] == "IDIOM" && f.size() >= 3) {
            gIdioms.push_back({f[1], f[2]});
        } else if (f[0] == "ENVERB" && f.size() >= 3) {
            gEnVerb[f[1]] = f[2];
        } else if (f[0] == "ENWORD" && f.size() >= 4) {
            gEnWord[f[1]] = {f[2], f[3]};
        } else if (f[0] == "NAME" && f.size() >= 3) {
            gNames[f[1]] = f[2];
        } else if (f[0] == "ENIRR" && f.size() >= 4) {
            if (!gEnPast.count(f[3])) gEnPast[f[3]] = f[1];
            if (!gEnPP.count(f[3])) gEnPP[f[3]] = f[2];
            gEnBaseOf[f[1]] = f[3];
            gEnBaseOf[f[2]] = f[3];
        }
    }
    // verbs known to the dictionary
    for (auto& r : gRows) {
        if (r.flag) continue;
        for (auto& t : split(r.en, "; ")) {
            if (t.rfind("to ", 0) != 0) continue;
            std::string base = t.substr(3);
            static const std::set<std::string> notVerb = {"which", "whom", "the", "me", "him", "her", "us", "them", "you", "a", "an", "this", "that", "my", "your", "his", "our", "their", "it", "and", "or", "at"};
            if (r.pos != "v" && notVerb.count(split(base, " ")[0])) break;
            size_t par = base.find(" (");
            if (par != std::string::npos) base = base.substr(0, par);
            if (r.wa.find(' ') == std::string::npos && r.wa.find('\'') == std::string::npos && toU32(r.wa).size() >= 3) {
                gWaVerbs.insert(lower(r.wa));
                if (!gWaVerbEn.count(lower(r.wa))) gWaVerbEn[lower(r.wa)] = base;
            }
            break;
        }
    }
    for (auto& kv : gIrr) gWaVerbs.insert(kv.first);
}

// ───────────── helpers ─────────────

static bool endsWith(const std::string& s, const std::string& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

static bool startsVowel(const std::string& w) {
    if (w.empty()) return false;
    std::string f = fold(toU8(std::u32string(1, toU32(w)[0])));
    return !f.empty() && std::strchr("aeiouy", f[0]) != nullptr;
}

static bool isVowelCp(char32_t c) {
    char32_t b = baseCp(lowerCp(c));
    return b == 'a' || b == 'e' || b == 'i' || b == 'o' || b == 'u' || b == 'y';
}

// ───────────── conjugation ─────────────

static std::string verbClass(const std::string& inf) {
    if (gIrr.count(inf)) return "irr";
    if (endsWith(inf, "er")) return "er";
    if (endsWith(inf, "î")) return "î";
    if (endsWith(inf, "i")) return "i";
    if (endsWith(inf, "e")) return "e";
    return "";
}

static std::string futStem(const std::string& stem) {
    // tchant+rè; but a stem ending in consonant + r/l takes -erè (ovr-erè)
    std::u32string s = toU32(stem);
    if (s.size() >= 2 && (s.back() == 'r' || s.back() == 'l') && !isVowelCp(s[s.size() - 2])) return stem + "e";
    return stem;
}

static Verb conjugate(const std::string& inf) {
    auto it = gIrr.find(inf);
    if (it != gIrr.end()) return it->second;
    for (const char* base : {"prinde", "vini", "vni", "mete", "drovi"}) {
        std::string b = base;
        if (inf.size() > b.size() && inf.size() <= b.size() + 3 && endsWith(inf, b)) {
            auto bi = gIrr.find(b == "vni" ? "vini" : b);
            if (bi == gIrr.end()) continue;
            std::string pre = inf.substr(0, inf.size() - b.size());
            Verb v = bi->second;
            std::string strip = b == "vni" ? "" : "";
            auto px = [&](std::string f) { return pre + f; };
            v.lemma = inf; v.en = gWaVerbEn.count(inf) ? gWaVerbEn[inf] : "";
            for (int t = 0; t < 4; ++t) for (auto& f : v.f[t]) f = px(f);
            for (auto& f : v.subj) f = px(f);
            for (auto& f : v.ps) f = px(f);
            v.pp = px(v.pp); v.ger = px(v.ger);
            (void)strip;
            return v;
        }
    }
    Verb v;
    v.lemma = inf;
    v.cls = verbClass(inf);
    v.en = gWaVerbEn.count(inf) ? gWaVerbEn[inf] : "";
    auto mk = [](const std::string& st, std::initializer_list<const char*> e) {
        std::vector<std::string> o;
        for (auto x : e) o.push_back(st + x);
        return o;
    };
    if (v.cls == "er") {
        std::string s = inf.substr(0, inf.size() - 2), fs = futStem(s);
        v.f[0] = mk(s, {"e", "es", "e", "ans", "ez", "èt"});
        v.f[1] = mk(s, {"éve", "éves", "éve", "ins", "îz", "int"});
        v.f[2] = mk(fs, {"rè", "rès", "rè", "rans", "roz", "ront"});
        v.f[3] = mk(fs, {"reu", "reus", "reut", "rins", "rîz", "rint"});
        v.pp = s + "é"; v.ger = s + "ant";
    } else if (v.cls == "î") {
        std::string s = inf.substr(0, inf.size() - std::string("î").size()), fs = futStem(s);
        if (endsWith(s, "y") && s.size() > 1) {                    // netyî: dji neteye, nos netians, vos netyîz
            std::string b = s.substr(0, s.size() - 1);
            v.f[0] = {b + "eye", b + "eyes", b + "eye", b + "ians", s + "îz", b + "ièt"};
            v.f[2] = mk(b, {"eyerè", "eyerès", "eyerè", "eyerans", "eyeroz", "eyeront"});
            v.f[3] = mk(b, {"eyereu", "eyereus", "eyereut", "eyerins", "eyerîz", "eyerint"});
            v.f[1] = {b + "îve", b + "îves", b + "îve", b + "ins", b + "îz", b + "int"};
        } else {
            v.f[0] = mk(s, {"e", "es", "e", "ans", "îz", "èt"});
            v.f[1] = mk(s, {"îve", "îves", "îve", "ins", "îz", "int"});
            v.f[2] = mk(fs, {"rè", "rès", "rè", "rans", "roz", "ront"});
            v.f[3] = mk(fs, {"reu", "reus", "reut", "rins", "rîz", "rint"});
        }
        v.pp = s + "î"; v.ger = s + "ant";
    } else if (v.cls == "i") {
        std::string s = inf.substr(0, inf.size() - 1);
        v.f[0] = mk(s, {"i", "is", "it", "ixhans", "ixhoz", "ixhèt"});
        v.f[1] = mk(s, {"ixheu", "ixheus", "ixheut", "ixhins", "ixhîz", "ixhint"});
        v.f[2] = mk(s, {"irè", "irès", "irè", "irans", "iroz", "iront"});
        v.f[3] = mk(s, {"ireu", "ireus", "ireut", "irins", "irîz", "irint"});
        v.pp = s + "i"; v.ger = s + "ixhant";
    } else if (v.cls == "e") {
        std::string s = inf.substr(0, inf.size() - 1);          // vind-, met-, kinoxh-
        // reference model "mete": dji met, ti mets, i met (bare stem after a single t/d)
        bool bare = (endsWith(s, "d") || endsWith(s, "t")) && s.size() >= 2 && isVowelCp(toU32(s)[toU32(s).size() - 2]);
        bare = bare || endsWith(s, "nd") || endsWith(s, "rd");
        std::string sg = bare ? s : inf;                          // dji vind, dji met / dji kinoxhe
        v.f[0] = {sg, sg + "s", sg, s + "ans", s + "oz", s + "èt"};
        v.f[1] = mk(s, {"eu", "eus", "eut", "ins", "îz", "int"});
        v.f[2] = mk(s, {"rè", "rès", "rè", "rans", "roz", "ront"});
        v.f[3] = mk(s, {"reu", "reus", "reut", "rins", "rîz", "rint"});
        v.pp = s + "ou"; v.ger = s + "ant";
    }
    addSubjPs(v);
    return v;
}

// analyse a (lowercase) Walloon word as a verb form
static std::vector<VForm> analyseVerb(const std::string& w) {
    std::vector<VForm> out;
    auto r = gIrrForms.equal_range(w);
    for (auto it = r.first; it != r.second; ++it) out.push_back(it->second);
    if (!out.empty()) return out;
    if (gWaVerbs.count(w)) { out.push_back({w, T_INF, -1}); return out; }
    // regular classes: try every ending, longest first
    struct E { const char* end; const char* inf; int tense; int person; };
    static const E ends[] = {
        // -er
        {"anxhe", "er", 9, 3}, {"oxhe", "er", 9, 4}, {"èxhe", "er", 9, 5},
        {"rins", "er", 3, 3}, {"rint", "er", 3, 5},
        {"éves", "er", 1, 1}, {"éve", "er", 1, 0}, {"ins", "er", 1, 3}, {"int", "er", 1, 5}, {"éns", "er", 1, 3}, {"ént", "er", 1, 5},
        {"rans", "er", 2, 3}, {"ront", "er", 2, 5}, {"rès", "er", 2, 1}, {"roz", "er", 2, 4}, {"rè", "er", 2, 0},
        {"reus", "er", 3, 1}, {"reut", "er", 3, 2}, {"réns", "er", 3, 3}, {"rîz", "er", 3, 4}, {"rént", "er", 3, 5}, {"reu", "er", 3, 0},
        {"ans", "er", 0, 3}, {"ez", "er", 0, 4}, {"èt", "er", 0, 5}, {"nut", "er", 0, 5}, {"es", "er", 0, 1}, {"e", "er", 0, 0},
        {"îz", "er", 1, 4}, {"é", "er", 4, -1}, {"eye", "er", 4, -1}, {"ant", "er", 5, -1},
        // -î
        {"anxhe", "î", 9, 3}, {"oxhe", "î", 9, 4}, {"èxhe", "î", 9, 5},
        {"îves", "î", 1, 1}, {"îve", "î", 1, 0}, {"rins", "î", 3, 3}, {"rint", "î", 3, 5}, {"ins", "î", 1, 3}, {"int", "î", 1, 5},
        {"îz", "î", 0, 4}, {"ans", "î", 0, 3}, {"èt", "î", 0, 5}, {"es", "î", 0, 1}, {"e", "î", 0, 0},
        {"éve", "î", 1, 0}, {"éves", "î", 1, 1}, {"éns", "î", 1, 3}, {"ént", "î", 1, 5}, {"ive", "î", 1, 0},
        {"rè", "î", 2, 0}, {"rès", "î", 2, 1}, {"rans", "î", 2, 3}, {"roz", "î", 2, 4}, {"ront", "î", 2, 5},
        {"reu", "î", 3, 0}, {"reut", "î", 3, 2}, {"ant", "î", 5, -1}, {"îye", "î", 4, -1},
        {"erè", "î", 2, 0}, {"erans", "î", 2, 3},
        // -i (fini)
        {"ixhanxhe", "i", 9, 3}, {"ixhoxhe", "i", 9, 4}, {"ixhèxhe", "i", 9, 5},
        {"ixhins", "i", 1, 3}, {"ixhint", "i", 1, 5}, {"irins", "i", 3, 3}, {"irint", "i", 3, 5},
        {"ixhans", "i", 0, 3}, {"ixhoz", "i", 0, 4}, {"ixhèt", "i", 0, 5}, {"ixhnut", "i", 0, 5}, {"is", "i", 0, 1}, {"it", "i", 0, 2},
        {"ixheu", "i", 1, 0}, {"ixheus", "i", 1, 1}, {"ixheut", "i", 1, 2}, {"ixhéns", "i", 1, 3}, {"ixhîz", "i", 1, 4}, {"ixhént", "i", 1, 5},
        {"irè", "i", 2, 0}, {"irès", "i", 2, 1}, {"irans", "i", 2, 3}, {"iroz", "i", 2, 4}, {"iront", "i", 2, 5},
        {"ireu", "i", 3, 0}, {"ireut", "i", 3, 2}, {"ixhant", "i", 5, -1}, {"iye", "i", 4, -1},
        // -e (vinde, mete)
        {"anxhe", "e", 9, 3}, {"oxhe", "e", 9, 4}, {"èxhe", "e", 9, 5},
        {"rins", "e", 3, 3}, {"rint", "e", 3, 5}, {"ins", "e", 1, 3}, {"int", "e", 1, 5},
        {"ans", "e", 0, 3}, {"oz", "e", 0, 4}, {"èt", "e", 0, 5}, {"s", "e", 0, 1}, {"", "e", 0, 0},
        {"eu", "e", 1, 0}, {"eut", "e", 1, 2}, {"éns", "e", 1, 3}, {"îz", "e", 1, 4}, {"ént", "e", 1, 5},
        {"rè", "e", 2, 0}, {"rans", "e", 2, 3}, {"reu", "e", 3, 0}, {"reut", "e", 3, 2},
        {"ou", "e", 4, -1}, {"owe", "e", 4, -1}, {"ant", "e", 5, -1},
    };
    for (const E& e : ends) {
        std::string end = e.end;
        if (!endsWith(w, end) || w.size() <= end.size() + 1) continue;
        std::string stem = w.substr(0, w.size() - end.size());
        std::vector<std::string> cands;
        std::string inf = e.inf;
        if (inf == "e") { cands = {stem + "e", stem.size() > 1 && stem.back() == 'e' ? stem : stem + "e"}; }
        else cands = {stem + inf};
        if (inf == "er" || inf == "î") {   // stems that lost an -e- before -rè (ovr-erè -> ovr-er)
            if (endsWith(stem, "e")) cands.push_back(stem.substr(0, stem.size() - 1) + inf);
        }
        for (auto& c : cands)
            if (gWaVerbs.count(c)) { out.push_back({c, e.tense, e.person}); break; }
        if (!out.empty()) break;
    }
    return out;
}

// ───────────── English morphology ─────────────

static std::string enBaseOfVerb(const std::string& lemma) {
    auto it = gIrr.find(lemma);
    if (it != gIrr.end()) return it->second.en;
    auto jt = gWaVerbEn.find(lemma);
    return jt != gWaVerbEn.end() ? jt->second : lemma;
}

static std::string enPast(const std::string& base) {
    // multi-word base ("come back"): inflect the first word
    size_t sp = base.find(' ');
    if (sp != std::string::npos) return enPast(base.substr(0, sp)) + base.substr(sp);
    auto it = gEnPast.find(base);
    if (it != gEnPast.end()) return it->second;
    if (endsWith(base, "e")) return base + "d";
    if (endsWith(base, "y") && base.size() > 2 && !std::strchr("aeiou", base[base.size() - 2])) return base.substr(0, base.size() - 1) + "ied";
    return base + "ed";
}

static std::string enPPart(const std::string& base) {
    size_t sp = base.find(' ');
    if (sp != std::string::npos) return enPPart(base.substr(0, sp)) + base.substr(sp);
    auto it = gEnPP.find(base);
    return it != gEnPP.end() ? it->second : enPast(base);
}

static std::string en3sg(const std::string& base) {
    size_t sp = base.find(' ');
    if (sp != std::string::npos) return en3sg(base.substr(0, sp)) + base.substr(sp);
    if (base == "be") return "is";
    if (base == "have") return "has";
    if (base == "can") return "can";
    if (endsWith(base, "s") || endsWith(base, "sh") || endsWith(base, "ch") || endsWith(base, "x") || endsWith(base, "o")) return base + "es";
    if (endsWith(base, "y") && base.size() > 2 && !std::strchr("aeiou", base[base.size() - 2])) return base.substr(0, base.size() - 1) + "ies";
    return base + "s";
}

static std::string enIng(const std::string& base) {
    size_t sp = base.find(' ');
    if (sp != std::string::npos) return enIng(base.substr(0, sp)) + base.substr(sp);
    if (base == "be") return "being";
    if (endsWith(base, "ie")) return base.substr(0, base.size() - 2) + "ying";
    if (endsWith(base, "e") && !endsWith(base, "ee")) return base.substr(0, base.size() - 1) + "ing";
    return base + "ing";
}

static const char* kEnSubj[6] = {"I", "you", "he", "we", "you", "they"};

static std::string enBeForm(int person, int tense) {
    if (tense == T_PAST || tense == T_IMPF) return (person == 0 || person == 2) ? "was" : "were";
    if (person == 0) return "am";
    if (person == 2) return "is";
    return "are";
}

// conjugate an English verb phrase for a person / tense / negation
static std::string enVerbPhrase(std::string base, int person, int tense, bool neg) {
    if (base.empty()) base = "do";
    bool third = person == 2;
    if (base == "be") {
        if (tense == T_FUT) return neg ? "will not be" : "will be";
        if (tense == T_COND) return neg ? "would not be" : "would be";
        return enBeForm(person, tense) + (neg ? " not" : "");
    }
    if (base == "can") {
        if (tense == T_PAST || tense == T_IMPF || tense == T_COND) return neg ? "could not" : "could";
        if (tense == T_FUT) return neg ? "will not be able to" : "will be able to";
        return neg ? "cannot" : "can";
    }
    switch (tense) {
        case T_FUT: return (neg ? "will not " : "will ") + base;
        case T_COND: return (neg ? "would not " : "would ") + base;
        case T_PAST: case T_IMPF: return neg ? "did not " + base : enPast(base);
        default: return neg ? std::string(third ? "does not " : "do not ") + base : (third ? en3sg(base) : base);
    }
}

// English verb lemmatiser: returns base and detected tense (T_PRES/T_PAST/T_GER/T_PP)
static const std::map<std::string, std::string>& enVerbOverride();
static std::string enLemma(const std::string& w, int& tense) {
    tense = T_PRES;
    auto it = gEnBaseOf.find(w);
    if (it != gEnBaseOf.end()) {
        if (it->second == w) { tense = T_PRES; return w; }             // come, put, cut: the base form itself
        tense = (gEnPast.count(it->second) && gEnPast[it->second] == w) ? T_PAST : T_PP; return it->second;
    }
    static const std::map<std::string, std::string> irr3 = {{"is", "be"}, {"am", "be"}, {"are", "be"}, {"has", "have"}, {"does", "do"}, {"goes", "go"}};
    auto i3 = irr3.find(w);
    if (i3 != irr3.end()) return i3->second;
    auto known = [&](const std::string& b) {   // is b an English verb we can translate?
        for (auto& kv : gWaVerbEn) if (kv.second == b) return true;
        for (auto& kv : gIrr) if (kv.second.en == b) return true;
        return enVerbOverride().count(b) > 0 || gEnVerb.count(b) > 0;
    };
    if (known(w)) return w;
    auto tryForms = [&](std::vector<std::string> c, int t) -> std::string {
        for (auto& x : c) if (!x.empty() && known(x)) { tense = t; return x; }
        return "";
    };
    std::string r;
    if (endsWith(w, "ying") && (r = tryForms({w.substr(0, w.size() - 4) + "ie"}, T_GER)) != "") return r;   // dying -> die
    if (endsWith(w, "ing")) {
        std::string s = w.substr(0, w.size() - 3);
        if ((r = tryForms({s, s + "e", s.size() > 2 && s[s.size() - 1] == s[s.size() - 2] ? s.substr(0, s.size() - 1) : ""}, T_GER)) != "") return r;
    }
    if (endsWith(w, "ied") && (r = tryForms({w.substr(0, w.size() - 3) + "y"}, T_PAST)) != "") return r;
    if (endsWith(w, "ed")) {
        std::string s = w.substr(0, w.size() - 2);
        if ((r = tryForms({s, s + "e", w.substr(0, w.size() - 1), s.size() > 2 && s[s.size() - 1] == s[s.size() - 2] ? s.substr(0, s.size() - 1) : ""}, T_PAST)) != "") return r;
    }
    if (endsWith(w, "ies") && (r = tryForms({w.substr(0, w.size() - 3) + "y"}, T_PRES)) != "") return r;
    if (endsWith(w, "es") && (r = tryForms({w.substr(0, w.size() - 2), w.substr(0, w.size() - 1)}, T_PRES)) != "") return r;
    if (endsWith(w, "s") && (r = tryForms({w.substr(0, w.size() - 1)}, T_PRES)) != "") return r;
    return "";
}

// ───────────── dictionary helpers for the generator ─────────────

struct WaWord { std::string wa, pos; };

// best Walloon word for an English word, preferring a part of speech: "v", "n" (m/f), "a"
static WaWord bestWa(const std::string& en, const std::string& want) {
    std::string q = fold(en);
    WaWord best{"", ""};
    int bestScore = -1;
    for (const Row& r : gRows) {
        if (r.flag || (r.wa.find(' ') != std::string::npos && want != "phrase")) continue;
        bool term = false;
        for (auto& t : (want == "v" ? r.enTermsTo : r.enTerms)) if (t == q) { term = true; break; }
        if (!term) continue;
        int s = 10;
        bool isN = r.pos == "m" || r.pos == "f" || r.pos == "fpl" || r.pos == "mpl";
        if (want == "v" && r.pos == "v") s += 5;
        if (want == "n" && isN) s += 5;
        if (want == "a" && r.pos == "a") s += 5;
        if (want == "n" && r.pos == "v") s -= 8;
        if (want != "v" && r.pos == "v") s -= 3;
        if (r.src == "fr-wa") s += 2;
        if (!r.ctx.empty()) s -= 1;
        s -= (int)r.enTerms.size() / 2;
        if (s > bestScore) { bestScore = s; best = {r.wa, r.pos}; }
    }
    if (best.wa.empty() && (want == "n" || want.empty())) {          // words learned from the parallel text
        auto it = gEnWord.find(q);
        if (it != gEnWord.end()) best = {it->second.first, it->second.second == "fpl" ? "f" : it->second.second == "mpl" ? "m" : it->second.second};
    }
    return best;
}

static const std::map<std::string, std::string>& enVerbOverride() {
    static const std::map<std::string, std::string> m = {
        {"be", "esse"}, {"have", "aveur"}, {"go", "aler"}, {"do", "fé"}, {"make", "fé"}, {"say", "dire"},
        {"see", "vey"}, {"can", "poleur"}, {"want", "voleur"}, {"know", "sawè"}, {"take", "prinde"},
        {"come", "vini"}, {"put", "mete"}, {"drink", "boere"}, {"eat", "magnî"}, {"sleep", "doirmi"},
        {"read", "lére"}, {"write", "scrire"}, {"love", "inmer"}, {"like", "inmer"}, {"give", "diner"},
        {"speak", "cåzer"}, {"talk", "cåzer"}, {"understand", "comprinde"}, {"stay", "dimani"},
        {"sing", "tchanter"}, {"work", "ovrer"}, {"live", "viker"}, {"find", "trover"}, {"sell", "vinde"},
        {"finish", "fini"}, {"think", "pinser"}, {"come back", "rivni"}, {"wait", "rawårder"}, {"leave", "endaler"},
    };
    return m;
}

static std::string waVerbFor(const std::string& enBase) {
    auto lv = gEnVerb.find(enBase);                  // the translator's choice in the parallel text comes first
    if (lv != gEnVerb.end()) return lv->second;
    auto& ov = enVerbOverride();
    auto it = ov.find(enBase);
    if (it != ov.end()) return it->second;
    WaWord w = bestWa("to " + enBase, "v");
    return w.wa;
}

// ───────────── English -> Walloon ─────────────

// Object pronouns placed before the verb are passed to elide() with a leading '@'
// (@el = le/la, @mi, @ti, @nos, @vos, @les, @lî = lui, @lzî = leur) so they can be
// written the reference way: dji m' voe, djel voe, dji l' a veyou, i nel voet nén,
// i mel dene (il me le donne), dji lî dene (je le lui donne), nos lzî dnans.
static void resolveClitics(std::vector<std::string>& out) {
    // dative absorbs a following direct 3rd-person pronoun: lî/lzî cover "le lui", "le leur"
    for (size_t i = 0; i + 1 < out.size(); ++i) {
        if ((out[i] == "@lî" || out[i] == "@lzî") && (out[i + 1] == "@el" || out[i + 1] == "@les")) out.erase(out.begin() + i + 1);
        if ((out[i] == "@el" || out[i] == "@les") && i + 1 < out.size() && (out[i + 1] == "@lî" || out[i + 1] == "@lzî")) { out.erase(out.begin() + i); }
    }
    for (size_t i = 0; i + 1 < out.size(); ++i)
        if ((out[i] == "@el" || out[i] == "@les") && (out[i + 1] == "@mi" || out[i + 1] == "@ti" || out[i + 1] == "@nos" || out[i + 1] == "@vos"))
            std::swap(out[i], out[i + 1]);                                 // i mel dene (il me le donne)
    for (size_t i = 0; i + 1 < out.size(); ++i)
        if ((out[i] == "@mi" || out[i] == "@ti") && out[i + 1] == "@el" && !(i + 2 < out.size() && startsVowel(out[i + 2]))) {
            out[i] = out[i].substr(1, 1) + "el"; out.erase(out.begin() + i + 1);
        }
    for (size_t i = 0; i < out.size(); ++i) {
        if (out[i].empty() || out[i][0] != '@') continue;
        std::string c = out[i].substr(1);
        std::string prev = i ? out[i - 1] : "", next = i + 1 < out.size() ? out[i + 1] : "";
        bool nextV = startsVowel(next);
        if (c == "el") {
            // me/te + le -> mel, tel (dative before direct)
            if (prev == "@mi" || prev == "@ti") { out[i - 1] = prev.substr(1, 1) + "el"; out[i] = ""; continue; }
            if (nextV) { out[i] = "l'"; continue; }                          // dji l' a veyou
            if (prev == "dji") { out[i - 1] = "djel"; out[i] = ""; continue; } // djel voe
            if (prev == "n'") { out[i - 1] = "nel"; out[i] = ""; continue; }   // i nel voet nén
            if (prev == "ki") { out[i - 1] = "kel"; out[i] = ""; continue; }
            out[i] = "l'";                                                     // i l' voet
            continue;
        }
        if (c == "mi" || c == "ti" || c == "si") {
            // after the subject (a vowel-final word) or before a vowel: m' / t'
            bool afterVowel = !prev.empty() && isVowelCp(toU32(prev).back());
            out[i] = (nextV || afterVowel) ? c.substr(0, 1) + "'" : c;
            continue;
        }
        if (c == "les") { out[i] = nextV ? "les" : "les"; continue; }
        if (c == "vos" && nextV) { out[i] = "vos"; continue; }
        out[i] = c;                                                            // nos, vos, lî, lzî
    }
    std::vector<std::string> o;
    for (auto& x : out) if (!x.empty()) o.push_back(x);
    out.swap(o);
}

static std::string elide(std::vector<std::string>& out) {
    // join words, applying Walloon elision: dji/li/ti/ni/ki/si/mi/di before a vowel -> dj'/l'/t'/n'/k'/s'/m'/d'
    resolveClitics(out);
    static const std::map<std::string, std::string> el = {
        {"dji", "dj'"}, {"li", "l'"}, {"ti", "t'"}, {"ni", "n'"}, {"ki", "k'"}, {"si", "s'"}, {"mi", "m'"}, {"di", "d'"}, {"el", "l'"}};
    std::string s;
    for (size_t i = 0; i < out.size(); ++i) {
        std::string w = out[i];
        if (w.empty()) continue;
        if (i + 1 < out.size()) {
            auto it = el.find(w);
            if (it != el.end() && startsVowel(out[i + 1])) { s += (s.empty() ? "" : " ") + it->second; continue; }
            if (w == "ele" && startsVowel(out[i + 1])) { s += (s.empty() ? "" : " ") + std::string("elle"); continue; }
            if (w == "i" && startsVowel(out[i + 1]) && (s.empty() || s.back() != '\'')) { s += (s.empty() ? "" : " ") + std::string("il"); continue; }
            if (w == "ci" && (out[i + 1] == "est" || out[i + 1] == "esteut" || out[i + 1] == "estént" || out[i + 1] == "estint")) { s += (s.empty() ? "" : " ") + std::string("c'"); continue; }
            if (w == "ç'" && i + 2 < out.size() && out[i + 1] == "ki" && startsVowel(out[i + 2])) {}   // ç' k' i
        }
        s += (s.empty() ? "" : " ") + w;
    }
    // tidy: "l' " keeps its space in rifondou; collapse double spaces
    return s;
}

static std::string feminise(const std::string& adj) {
    if (endsWith(adj, "e")) return adj;
    if (endsWith(adj, "eus")) return adj + "e";
    if (endsWith(adj, "é")) return adj + "ye";
    if (endsWith(adj, "î") || endsWith(adj, "i")) return adj + "ye";
    if (endsWith(adj, "ea")) return adj.substr(0, adj.size() - 2) + "ele";   // bea -> bele
    return adj + "e";
}

static std::string pluralWa(const std::string& n) {
    if (endsWith(n, "s") || endsWith(n, "x") || endsWith(n, "z")) return n;
    return n + "s";
}

static const std::map<std::string, std::string>& enIrrPlural() {
    static const std::map<std::string, std::string> m = {
        {"children", "child"}, {"men", "man"}, {"women", "woman"}, {"people", "person"}, {"feet", "foot"},
        {"teeth", "tooth"}, {"mice", "mouse"}, {"geese", "goose"}, {"sheep", "sheep"}, {"fish", "fish"}};
    return m;
}

struct NP { std::string text; bool fem = false; bool plural = false; bool pronoun = false; };

// build a Walloon noun phrase from English words [i, j)
static NP buildNP(const std::vector<std::string>& w, size_t i, size_t j, const std::string& prep, std::vector<std::string>& notes, bool subject = false) {
    NP np;
    // "one of the horses" -> onk des tchvås (ene des … for a feminine noun)
    if (j > i + 2 && w[i] == "one" && w[i + 1] == "of") {
        NP rest = buildNP(w, i + 2, j, "di", notes);
        np.fem = rest.fem;
        std::vector<std::string> o;
        if (!prep.empty()) o.push_back(prep);
        o.push_back(rest.fem ? "ene" : "onk");
        o.push_back(rest.text);
        np.text = elide(o);
        return np;
    }
    // a name (marked zzn<k> by englishToWalloon): no article — Zande, a Zande, avou Monsieu
    if (j == i + 1 && w[i].rfind("zzn", 0) == 0) {
        std::vector<std::string> o;
        if (!prep.empty()) o.push_back(prep);
        o.push_back(w[i]);
        np.text = elide(o);
        return np;
    }
    std::string possessor;                       // Alex's hat -> li tchapea da Zande
    std::string det, detWord;
    std::vector<std::string> adjs;
    std::string noun;
    for (size_t k = i; k < j; ++k) {
        const std::string& x = w[k];
        if (x.size() > 2 && endsWith(x, "'s") && possessor.empty()) {
            std::string who = x.substr(0, x.size() - 2);
            possessor = who.rfind("zzn", 0) == 0 ? who : bestWa(who, "n").wa;
            if (!possessor.empty()) { det = "the"; continue; }
        }
        if (x == "the" || x == "a" || x == "an" || x == "this" || x == "that" || x == "these" || x == "those" || x == "my" ||
            x == "your" || x == "his" || x == "her" || x == "its" || x == "our" || x == "their" || x == "some" || x == "no" || x == "any") { det = x; continue; }
        if (k + 1 < j) adjs.push_back(x); else noun = x;
    }
    if (noun.empty() && !adjs.empty()) { noun = adjs.back(); adjs.pop_back(); }
    // noun
    std::string sg = noun;
    auto ip = enIrrPlural().find(noun);
    if (ip != enIrrPlural().end()) { sg = ip->second; np.plural = true; }
    WaWord nw = bestWa(sg, "n");
    if (nw.wa.empty() && endsWith(noun, "s")) {
        std::string s1 = noun.substr(0, noun.size() - 1), s2 = endsWith(noun, "ies") ? noun.substr(0, noun.size() - 3) + "y" : "",
                    s3 = endsWith(noun, "es") ? noun.substr(0, noun.size() - 2) : "";
        for (auto& c : {s1, s2, s3}) if (!c.empty() && (nw = bestWa(c, "n")).wa.size()) { np.plural = true; break; }
    }
    if (nw.wa.empty()) { nw.wa = "[" + noun + "]"; notes.push_back("no Walloon word for '" + noun + "'"); }
    np.fem = nw.pos == "f" || nw.pos == "fpl";
    if (det == "these" || det == "those") np.plural = true;
    std::string nWa = np.plural ? pluralWa(nw.wa) : nw.wa;
    // adjectives (Walloon puts them before the noun, like English)
    std::vector<std::string> aWa;
    for (auto& a : adjs) {
        WaWord aw = bestWa(a, "a");
        std::string s = aw.wa.empty() ? "[" + a + "]" : aw.wa;
        if (!aw.wa.empty() && np.fem) s = feminise(s);
        if (!aw.wa.empty() && np.plural) s = np.fem ? (endsWith(s, "e") ? s.substr(0, s.size() - 1) + "ès" : s) : pluralWa(s);
        aWa.push_back(s);
    }
    std::vector<std::string> out;
    std::string first = aWa.empty() ? nWa : aWa.front();
    // determiner (+ contraction with a/di)
    std::string art;
    if (det == "the") art = np.plural ? "les" : "li";
    else if (det == "a" || det == "an") art = np.fem ? "ene" : "on";
    else if (det == "my") art = np.plural ? "mes" : "mi";
    else if (det == "your") art = np.plural ? "vos" : "vosse";
    else if (det == "his" || det == "her" || det == "its") art = np.plural ? "ses" : "si";
    else if (det == "our") art = np.plural ? "nos" : "nosse";
    else if (det == "their") art = np.plural ? "leus" : "leu";
    else if (det == "this" || det == "that" || det == "these" || det == "those") art = np.plural ? "ces" : (np.fem ? "cisse" : (startsVowel(first) ? "cist" : "ci"));
    else if (det == "no" || det == "any") art = "d'";                  // nén d' pwin, pont d' aiwe
    else if (det.empty() && subject) art = np.plural ? "les" : "li";   // generic subject: "dogs bark" -> les tchéns
    else if (det == "some" || det.empty()) {
        if (!prep.empty() && det.empty()) art = "";             // "in Liège", "with bread"
        else art = np.plural ? "des" : (np.fem ? "del" : (startsVowel(first) ? "del" : "do"));
    }
    std::string p = prep;
    if (p == "a" && art == "li") { art = np.fem || startsVowel(first) ? "al" : "å"; p = ""; }
    else if (p == "a" && art == "les") { art = "ås"; p = ""; }
    else if (p == "di" && art == "li") { art = np.fem || startsVowel(first) ? "del" : "do"; p = ""; }
    else if (p == "di" && art == "les") { art = "des"; p = ""; }
    else if (p == "di" && (art == "do" || art == "del" || art == "des")) { p = "di"; art = ""; }
    if (!p.empty()) out.push_back(p);
    if (!art.empty()) out.push_back(art);
    for (auto& a : aWa) out.push_back(a);
    out.push_back(nWa);
    if (det == "this" || det == "these") out.push_back("ci");
    if (det == "that" || det == "those") out.push_back("la");
    if (!possessor.empty()) { out.push_back("da"); out.push_back(possessor); }
    np.text = elide(out);
    return np;
}

struct GenResult { std::string text; std::vector<std::string> notes; };

static GenResult englishToWalloonCore(const std::string& sentence);

static GenResult finish0(GenResult g, const std::vector<std::string>& nameWa) {
    for (size_t k = nameWa.size(); k-- > 0;) {
        std::string tag = "zzn" + std::to_string(k);
        for (std::string t : {tag, std::string("Z") + tag.substr(1)}) {
            size_t p;
            while ((p = g.text.find(t)) != std::string::npos) g.text.replace(p, t.size(), nameWa[k]);
        }
    }
    if (!g.text.empty() && std::islower((unsigned char)g.text[0])) g.text[0] = (char)std::toupper((unsigned char)g.text[0]);
    return g;
}

// Names, sentence-opening words and "there is" are handled here, the clause itself by the core.
static GenResult englishToWalloon(const std::string& sentenceIn) {
    // drop quotation marks and dashes that open or close dialogue
    std::string sentence;
    {
        std::u32string u = toU32(sentenceIn), o;
        for (char32_t c : u) {
            if (c == U'"' || c == U'“' || c == U'”' || c == U'«' || c == U'»' || c == U'—' || c == U'–' || c == U'…') { o += U' '; continue; }
            o += c;
        }
        sentence = trim(toU8(o));
    }
    // names: known ones (NAME rows, learned from the parallel text) and other capitalised words
    std::vector<std::string> nameWa;
    {
        std::string out, cur;
        bool first = true;
        auto flush = [&]() {
            if (cur.empty()) return;
            std::string poss;
            std::string base = cur;
            if (endsWith(base, "'s") || endsWith(base, "’s")) { poss = "'s"; base = base.substr(0, base.size() - (endsWith(base, "'s") ? 2 : 4)); }
            auto nm = gNames.find(base);
            bool cap = std::isupper((unsigned char)base[0]) && base != "I" && base.find('\'') == std::string::npos;
            auto knownWord = [&](const std::string& x) {
                std::string l = lower(x);
                int tt;
                if (!bestWa(l, "n").wa.empty() || !bestWa(l, "a").wa.empty() || !enLemma(l, tt).empty() || gEnFunc.count(l)) return true;
                if (endsWith(l, "s") && !bestWa(l.substr(0, l.size() - 1), "n").wa.empty()) return true;
                return false;
            };
            bool unknownCap = cap && !first && !knownWord(base);
            if (nm != gNames.end() || unknownCap) {
                nameWa.push_back(nm != gNames.end() ? nm->second : base);
                out += "zzn" + std::to_string(nameWa.size() - 1) + poss;
            } else out += cur;
            cur.clear();
            first = false;
        };
        for (size_t k = 0; k < sentence.size(); ++k) {
            unsigned char ch = sentence[k];
            if (std::isalnum(ch) || ch >= 0x80 || ch == '\'') cur += (char)ch;
            else { flush(); out += (char)ch; }
        }
        flush();
        sentence = out;
    }
    // dialogue tag: "It's clean," he said.  /  "Is it?" asked Monsieur.  ->  …, a-t i dit Monsieu
    {
        static const std::map<std::string, std::string> tagVerb = {
            {"said", "dit"}, {"says", "dit"}, {"asked", "dimandé"}, {"asks", "dimandé"}, {"answered", "respondou"}, {"replied", "respondou"},
            {"whispered", "dit tot bas"}, {"shouted", "brait"}, {"cried", "brait"}, {"called", "houkî"}, {"began", "ataké"}, {"added", "radjouté"}, {"went on", "continouwé"}};
        std::string L = lower(sentence);
        for (auto& tv : tagVerb) {
            for (int order = 0; order < 2; ++order) {
                // order 0: ", said X" at the end;  order 1: ", X said" at the end
                size_t comma = L.find_last_of(",?!", L.size() >= 2 ? L.size() - 2 : 0);
                if (comma == std::string::npos || comma + 2 >= L.size()) continue;
                std::string tail = trim(L.substr(comma + 1));
                while (!tail.empty() && std::strchr(".!?", tail.back())) tail.pop_back();
                std::string who;
                if (order == 0 && tail.rfind(tv.first + " ", 0) == 0) who = trim(tail.substr(tv.first.size()));
                else if (order == 1 && endsWith(tail, " " + tv.first)) who = trim(tail.substr(0, tail.size() - tv.first.size()));
                else continue;
                // extra words after the subject ("he said again", "all smiles") are dropped
                std::string extra;
                size_t sp = who.find(' ');
                if (sp != std::string::npos && (endsWith(who, " again") || endsWith(who, " finally"))) { extra = endsWith(who, " again") ? " co" : ""; who = who.substr(0, who.rfind(' ')); }
                if (who.empty() || std::count(who.begin(), who.end(), ' ') > 2) continue;
                std::string main = trim(sentence.substr(0, comma + (L[comma] == ',' ? 0 : 1)));
                if (main.empty()) continue;
                GenResult m = englishToWalloon(main);
                std::string t = m.text;
                if (!t.empty() && t.back() == '.') t.pop_back();
                bool qm = !t.empty() && (t.back() == '?' || t.back() == '!');
                if (qm) { if (t.size() > 1 && t[t.size() - 2] == ' ') t.erase(t.size() - 2, 1); }
                std::string pron = who == "she" ? "ele" : "i";
                std::string subjNP;
                if (who != "he" && who != "she") {
                    std::vector<std::string> ww = split(who, " ");
                    for (auto& x : ww) {   // names were already replaced by markers
                        (void)x;
                    }
                    subjNP = " " + buildNP(ww, 0, ww.size(), "", m.notes, true).text;
                }
                m.text = t + (qm ? " " : ", ") + "a-t " + pron + " " + tv.second + extra + subjNP + ".";
                return finish0(m, nameWa);
            }
        }
    }
    std::string low = lower(sentence);
    auto finish = [&](GenResult g) {
        for (size_t k = nameWa.size(); k-- > 0;) {
            std::string tag = "zzn" + std::to_string(k);
            for (std::string t : {tag, std::string("Z") + tag.substr(1)}) {
                size_t p;
                while ((p = g.text.find(t)) != std::string::npos) g.text.replace(p, t.size(), nameWa[k]);
            }
        }
        for (auto& n : g.notes) for (size_t k = 0; k < nameWa.size(); ++k) {
            std::string tag = "zzn" + std::to_string(k); size_t p;
            while ((p = n.find(tag)) != std::string::npos) n.replace(p, tag.size(), nameWa[k]);
        }
        return g;
    };
    // sentence-opening words: "And ...", "Now ...", "Then ...", "Yes, ..." -> translated in front
    static const std::vector<std::pair<std::string, std::string>> lead = {
        {"and then ", "et adon"}, {"and ", "et"}, {"but ", "mins"}, {"then ", "adon"}, {"so ", "ça fwait k'"}, {"now ", "asteure,"},
        {"always ", "todi"}, {"yes ", "oyi,"}, {"yes, ", "oyi,"}, {"no, ", "nonna,"}, {"oh ", "o,"}, {"oh, ", "o,"}, {"ah ", "a,"}, {"ah, ", "a,"},
        {"well ", "bén,"}, {"well, ", "bén,"}, {"maybe ", "motoit"}, {"perhaps ", "motoit"}, {"suddenly ", "tot d' on côp"},
        {"sometimes ", "des feyes"}, {"of course ", "bén seur"}, {"of course, ", "bén seur,"}, {"still ", "portant"}, {"besides ", "d' ôte pårt"},
        {"meanwhile ", "e môman"}, {"luckily ", "ureuzmint"}, {"at last ", "al fin"}, {"at last, ", "al fin,"}, {"finally ", "al fin"},
        {"me, ", "mi,"}, {"you, ", "vos,"}, {"him, ", "lu,"}, {"her, ", "leye,"}, {"moreover ", "d' ôte pårt"}, {"moreover, ", "d' ôte pårt,"}, {"anyway ", "dimeure"}, {"anyway, ", "dimeure,"}, {"there, ", "vola,"}};
    // here is / here it is -> voci
    if (low == "here it is" || low == "here it is!" || low == "here it is." || low == "here is the situation" || low == "here is the situation.") {
        GenResult r; r.text = low.find("situation") != std::string::npos ? "Voci l' sitouwåcion." : "Voci."; return finish(r);
    }
    if (low.rfind("here is ", 0) == 0 || low.rfind("here are ", 0) == 0) {
        std::string rest = low.substr(low.find(' ', 5) + 1);
        std::vector<std::string> w = split(rest, " ");
        for (auto& x : w) while (!x.empty() && std::strchr(".!?,", x.back())) x.pop_back();
        GenResult r; r.text = "Voci " + buildNP(w, 0, w.size(), "", r.notes).text + ".";
        return finish(r);
    }
    for (auto& l : lead) {
        if (low.rfind(l.first, 0) == 0 && low.size() > l.first.size() + 2) {
            std::string rest = trim(sentence.substr(l.first.size()));
            if (!rest.empty() && rest[0] == ',') rest = trim(rest.substr(1));
            GenResult r = englishToWalloon(rest);
            std::string t = r.text;
            if (!t.empty() && std::isupper((unsigned char)t[0]) && !(t.size() > 1 && t[0] == 'I' && (t[1] == ' ' || t[1] == '\''))) t[0] = (char)std::tolower((unsigned char)t[0]);
            if (!t.empty() && t[0] == 'I' && t.size() > 1 && t[1] == ' ') t[0] = 'i';
            std::string head = l.second;
            head[0] = (char)std::toupper((unsigned char)head[0]);
            r.text = head + " " + t;
            if (endsWith(l.second, "k'") && !startsVowel(t)) r.text = head.substr(0, head.size() - 2) + "ki " + t;
            return finish(r);
        }
    }
    // there is / there are / there was / there were + noun phrase -> i gn a / i gn aveut
    {
        static const std::vector<std::pair<std::string, std::string>> th = {
            {"there is ", "a"}, {"there are ", "a"}, {"there was ", "aveut"}, {"there were ", "aveut"}, {"there will be ", "årè"}, {"there would be ", "åreut"}};
        for (auto& t : th) {
            if (low.rfind(t.first, 0) != 0) continue;
            std::string rest = low.substr(t.first.size());
            std::vector<std::string> w;
            { std::string cur; for (char ch : rest) { if (std::isalnum((unsigned char)ch) || (unsigned char)ch >= 0x80 || ch == '\'' || ch == '-') cur += ch; else { if (!cur.empty()) w.push_back(cur); cur.clear(); } } if (!cur.empty()) w.push_back(cur); }
            if (w.empty()) break;
            bool neg = false;
            if (w[0] == "no") { neg = true; w[0] = "any"; }
            if (w[0] == "not") { neg = true; w.erase(w.begin()); }
            GenResult g;
            // "carrots to clean" -> des carotes a rnetyî
            std::string tail;
            for (size_t k = 1; k + 1 < w.size(); ++k) {
                int tt;
                if (w[k] == "to" && !enLemma(w[k + 1], tt).empty()) {
                    std::string v = waVerbFor(enLemma(w[k + 1], tt));
                    if (!v.empty()) {
                        tail = " a " + v;
                        if (k + 2 < w.size()) tail += " " + buildNP(w, k + 2, w.size(), "", g.notes).text;
                        w.resize(k);
                    }
                    break;
                }
            }
            std::string np = buildNP(w, 0, w.size(), "", g.notes).text + tail;
            g.text = std::string("I gn ") + (neg ? "a pont " : t.second + " ") + np;
            if (neg && t.second != "a") g.text = std::string("I gn ") + t.second + " pont " + np;
            if (neg) { size_t p = g.text.find("pont d' "); if (p == std::string::npos) { p = g.text.find("pont "); g.text.insert(p + 5, "d' "); } }
            g.text += low.find('?') != std::string::npos ? " ?" : ".";
            return finish(g);
        }
    }
    return finish(englishToWalloonCore(sentence));
}

static GenResult englishToWalloonCore(const std::string& sentence) {
    GenResult g;
    // tokenise + expand contractions
    std::string s = lower(sentence);
    bool question = s.find('?') != std::string::npos;
    std::vector<std::pair<std::string, std::string>> con = {
        {"won't", "will not"}, {"can't", "can not"}, {"cannot", "can not"}, {"n't", " not"}, {"i'm", "i am"},
        {"you're", "you are"}, {"we're", "we are"}, {"they're", "they are"}, {"it's", "it is"}, {"he's", "he is"},
        {"she's", "she is"}, {"how's", "how is"}, {"what's", "what is"}, {"where's", "where is"}, {"that's", "that is"},
        {"who's", "who is"}, {"here's", "here is"}, {"'ll", " will"}, {"'ve", " have"}, {"'d", " would"}, {"’", "'"}};
    for (auto& c : con) { size_t p; while ((p = s.find(c.first)) != std::string::npos) s.replace(p, c.first.size(), c.second); }
    std::vector<std::string> w;
    {
        std::string cur;
        for (char ch : s) {
            if (std::isalnum((unsigned char)ch) || (unsigned char)ch >= 0x80 || ch == '-' || ch == '\'') cur += ch;
            else { if (!cur.empty()) w.push_back(cur); cur.clear(); }
        }
        if (!cur.empty()) w.push_back(cur);
    }
    if (w.empty()) return g;

    static const std::map<std::string, std::pair<int, std::string>> subj = {
        {"i", {0, "dji"}}, {"you", {4, "vos"}}, {"he", {2, "i"}}, {"she", {2, "ele"}}, {"it", {2, "i"}},
        {"we", {3, "nos"}}, {"they", {5, "i"}}};
    // object pronouns before the verb ('@' = clitic, resolved in elide: djel voe, dji m' voe)
    static const std::map<std::string, std::string> objPro = {
        {"me", "@mi"}, {"you", "@vos"}, {"him", "@el"}, {"her", "@el"}, {"it", "@el"}, {"us", "@nos"}, {"them", "@les"}};
    static const std::map<std::string, std::string> datPro = {
        {"me", "@mi"}, {"you", "@vos"}, {"him", "@lî"}, {"her", "@lî"}, {"it", "@lî"}, {"us", "@nos"}, {"them", "@lzî"}};
    // stressed forms after a preposition: avou mi, po lu, avou leye, a zels
    static const std::map<std::string, std::string> tonic = {
        {"me", "mi"}, {"you", "vos"}, {"him", "lu"}, {"her", "leye"}, {"it", "lu"}, {"us", "nos"}, {"them", "zels"},
        {"myself", "mi minme"}, {"himself", "lu minme"}, {"herself", "leye minme"}};
    static const std::map<std::string, std::string> possPro = {
        {"mine", "da mi"}, {"yours", "da vos"}, {"his", "da lu"}, {"hers", "da leye"}, {"ours", "da nos"}, {"theirs", "da zels"}};
    static const std::set<std::string> dativeVerbs = {
        "give", "tell", "say", "send", "show", "write", "bring", "lend", "sell", "offer", "ask", "talk", "speak", "answer",
        "explain", "pay", "read", "sing", "promise", "teach", "buy", "make"};
    static const std::map<std::string, std::string> whWords = {
        {"what", "cwè"}, {"where", "wice"}, {"when", "cwand"}, {"how", "comint"}, {"why", "pocwè"}, {"who", "kî"}};
    static const std::map<std::string, std::string> preps = {
        {"to", "a"}, {"at", "a"}, {"of", "di"}, {"from", "di"}, {"in", "dins"}, {"into", "dins"}, {"with", "avou"},
        {"for", "po"}, {"on", "so"}, {"without", "sins"}, {"under", "dizo"}, {"near", "dilé"}, {"after", "après"}, {"before", "divant"},
        {"like", "come"}, {"behind", "podrî"}, {"towards", "viè"}, {"toward", "viè"}, {"through", "houte di"}, {"around", "åtoû di"}, {"against", "conte"}};
    static const std::set<std::string> dets = {"the", "a", "an", "this", "that", "these", "those", "my", "your", "his", "her", "its", "our", "their", "some", "no", "any"};

    // ── "What happiness!" / "What a mess!" -> Ké bouneur ! / Kéne pagaye !
    if (w.size() >= 2 && w.size() <= 4 && w[0] == "what" && sentence.find('!') != std::string::npos) {
        size_t a = (w[1] == "a" || w[1] == "an") ? 2 : 1;
        bool verbless = true;
        int tt;
        for (size_t k = a; k < w.size(); ++k) if (!enLemma(w[k], tt).empty() && bestWa(w[k], "n").wa.empty()) verbless = false;
        if (verbless && a < w.size()) {
            NP np = buildNP(w, a, w.size(), "", g.notes);
            std::string t = np.text;
            for (const char* d : {"do ", "del ", "des ", "on ", "ene "}) if (t.rfind(d, 0) == 0) { t = t.substr(std::strlen(d)); break; }
            if (t.rfind("di l' ", 0) == 0) t = t.substr(6);
            g.text = std::string(np.fem ? "Kéne " : "Ké ") + t + " !";
            return g;
        }
    }
    // ── age: "my son is six" -> mi fi a shijh ans
    {
        static const std::map<std::string, std::string> num = {{"two", "deus"}, {"three", "troes"}, {"four", "cwate"}, {"five", "cénk"}, {"six", "shijh"},
            {"seven", "set"}, {"eight", "ût"}, {"nine", "noûf"}, {"ten", "dijh"}, {"eleven", "onze"}, {"twelve", "doze"}, {"fourteen", "cwatoize"}, {"twenty", "vint"}};
        for (size_t k = 1; k + 1 < w.size(); ++k) {
            if ((w[k] == "is" || w[k] == "was" || w[k] == "am" || w[k] == "are") && num.count(w[k + 1]) &&
                (k + 2 == w.size() || (k + 4 == w.size() && w[k + 2] == "years" && w[k + 3] == "old"))) {
                std::vector<std::string> head(w.begin(), w.begin() + k);
                head.push_back(w[k] == "was" ? "had" : (w[k] == "am" ? "have" : (w[k] == "are" ? "have" : "has")));
                std::string l2;
                for (auto& x : head) l2 += (l2.empty() ? "" : " ") + x;
                GenResult r = englishToWalloonCore(l2 + (sentence.find('!') != std::string::npos ? "!" : ""));
                std::string t = r.text;
                char end = t.empty() ? '.' : t.back();
                while (!t.empty() && (t.back() == '.' || t.back() == '!' || t.back() == ' ')) t.pop_back();
                r.text = t + " " + num.at(w[k + 1]) + " ans" + (end == '!' ? " !" : ".");
                return r;
            }
        }
    }
    // ── phrases without a verb: "the dogs", "some bread", "with me", "for him"
    {
        static const std::set<std::string> auxes = {"do", "does", "did", "will", "would", "can", "could", "am", "is", "are", "was", "were",
                                                    "have", "has", "had", "must", "should", "let", "let's"};
        bool anyAux = false, anySubj = false;
        for (auto& x : w) { if (auxes.count(x)) anyAux = true; if (subj.count(x) && x != "you" && x != "it") anySubj = true; }
        if (!anyAux && !anySubj && preps.count(w[0])) {
            std::string pr = preps.at(w[0]);
            if (w.size() == 2 && tonic.count(w[1])) { g.text = pr + " " + tonic.at(w[1]); return g; }
            int tt;
            bool verbAfter = false;
            for (size_t k = 1; k < w.size(); ++k) if (!dets.count(w[k]) && !enLemma(w[k], tt).empty() && bestWa(w[k], "n").wa.empty() && bestWa(w[k], "a").wa.empty()) verbAfter = true;
            if (!verbAfter) { g.text = buildNP(w, 1, w.size(), pr, g.notes).text; return g; }
        }
        if (!anyAux && !anySubj && dets.count(w[0]) && w[0] != "no") {
            int tt;
            bool verbAfter = false;
            for (size_t k = 1; k < w.size(); ++k)
                if (k > 1 && !enLemma(w[k], tt).empty() && bestWa(w[k], "a").wa.empty()) { verbAfter = true; break; }
            if (!verbAfter) {
                // split at prepositions: "the children of the village" -> les efants do viyaedje
                std::vector<std::string> parts;
                size_t a = 0;
                std::string pr;
                for (size_t k = 0; k <= w.size(); ++k) {
                    if (k == w.size() || (k > a && preps.count(w[k]))) {
                        if (k > a) parts.push_back(buildNP(w, a, k, pr, g.notes).text);
                        if (k < w.size()) { pr = preps.at(w[k]); a = k + 1; }
                    }
                }
                std::string t;
                for (auto& p : parts) t += (t.empty() ? "" : " ") + p;
                g.text = t;
                return g;
            }
        }
    }

    // ── "X wants Y to sing" -> X vout ki Y tchantèxhe;  "I must sing" / "I have to sing" -> i fåt ki dji tchante
    {
        auto subjFormOf = [&](const std::string& x, int& p) -> std::string {
            static const std::map<std::string, std::pair<int, std::string>> as = {
                {"me", {0, "dji"}}, {"you", {4, "vos"}}, {"him", {2, "i"}}, {"her", {2, "ele"}}, {"it", {2, "i"}}, {"us", {3, "nos"}}, {"them", {5, "i"}}};
            auto it = as.find(x); if (it == as.end()) return ""; p = it->second.first; return it->second.second;
        };
        auto subjunctiveClause = [&](const std::string& subjWaX, int px, size_t vpos, bool negX) -> std::string {
            int tt;
            std::string base = enLemma(w[vpos], tt);
            std::string inf = waVerbFor(base);
            if (inf.empty()) return "";
            Verb v = conjugate(inf);
            std::string form = v.subj.size() == 6 ? v.subj[px] : (v.f[0].size() == 6 ? v.f[0][px] : inf);
            std::vector<std::string> o = {"ki", subjWaX};
            size_t k = vpos + 1;
            std::vector<std::string> cl;
            if (k < w.size() && objPro.count(w[k])) { o.push_back(objPro.at(w[k])); ++k; }
            if (negX) o.push_back("n'");
            o.push_back(form);
            if (negX) o.push_back("nén");
            if (k < w.size()) {
                size_t j = k; std::string pr;
                if (preps.count(w[j])) { pr = preps.at(w[j]); ++j; }
                if (j < w.size()) o.push_back(j + 1 == w.size() && tonic.count(w[j]) && !pr.empty() ? pr + " " + tonic.at(w[j]) : buildNP(w, j, w.size(), pr, g.notes).text);
            }
            return elide(o);
        };
        if (w.size() >= 3 && subj.count(w[0])) {
            int p0 = subj.at(w[0]).first;
            std::string s0 = subj.at(w[0]).second;
            size_t k = 1;
            bool negM = false;
            // must / have to / has to
            bool must = false;
            if (w[k] == "must") { must = true; ++k; }
            else if ((w[k] == "have" || w[k] == "has") && k + 1 < w.size() && w[k + 1] == "to") { must = true; k += 2; }
            if (must && k < w.size() && w[k] == "not") { negM = true; ++k; }
            int tt;
            if (must && k < w.size() && !enLemma(w[k], tt).empty()) {
                std::string cl = subjunctiveClause(s0, p0, k, false);
                if (!cl.empty()) {
                    g.text = std::string(negM ? "I n' fåt nén " : "I fåt ") + cl + (question ? " ?" : ".");
                    return g;
                }
            }
            // want(s) + object + to + verb
            k = 1;
            if (w[k] == "do" || w[k] == "does") { if (k + 1 < w.size() && w[k + 1] == "not") { negM = true; k += 2; } }
            if (k < w.size() && (w[k] == "want" || w[k] == "wants" || w[k] == "wanted")) {
                bool past = w[k] == "wanted";
                size_t to = k + 1;
                while (to < w.size() && w[to] != "to") ++to;
                if (to > k + 1 && to + 1 < w.size() && !enLemma(w[to + 1], tt).empty()) {
                    int px = 2;
                    std::string sx = subjFormOf(w[k + 1], px);
                    if (sx.empty()) { NP np = buildNP(w, k + 1, to, "", g.notes, true); sx = np.text; px = np.plural ? 5 : 2; }
                    std::string cl = subjunctiveClause(sx, px, to + 1, false);
                    if (!cl.empty()) {
                        Verb vol = conjugate("voleur");
                        std::vector<std::string> o = {s0};
                        if (negM) o.push_back("n'");
                        o.push_back(past ? vol.f[1][p0] : vol.f[0][p0]);
                        if (negM) o.push_back("nén");
                        g.text = elide(o) + " " + cl + (question ? " ?" : ".");
                        g.text[0] = (char)std::toupper((unsigned char)g.text[0]);
                        return g;
                    }
                }
            }
        }
    }

    // imperative: "sing!", "don't sing", "let's sing"
    {
        size_t k = 0;
        bool negI = false, letUs = false;
        if (w.size() >= 2 && w[0] == "do" && w[1] == "not") { negI = true; k = 2; }
        if (w.size() >= 2 && w[0] == "let" && (w[1] == "us" || w[1] == "'s" || w[1] == "s")) { letUs = true; k = 2; }
        if (w.size() >= 1 && w[0] == "let's") { letUs = true; k = 1; }
        int tt;
        bool exclaim = sentence.find('!') != std::string::npos;
        auto nounPos = [&](const std::string& x) { std::string p = bestWa(x, "n").pos; return p == "m" || p == "f"; };
        static const std::set<std::string> afterImp = {"at", "here", "there", "in", "out", "up", "down", "back", "me", "him", "her", "it", "us", "them",
                                                       "the", "a", "an", "this", "that", "my", "your", "to", "on", "off", "away", "over"};
        static const std::set<std::string> notImp = {"is", "are", "am", "was", "were", "do", "does", "did", "have", "has", "had", "will", "would",
                                                     "can", "could", "shall", "should", "must", "may", "might", "be"};
        bool impShape = k == 0 && w.size() >= 2 && afterImp.count(w[1]) && !(subj.count(w[0])) && !notImp.count(w[0]);
        if (k < w.size() && !subj.count(w[k]) && !enLemma(w[k], tt).empty() && tt == T_PRES && (exclaim || negI || letUs || impShape) &&
            (!nounPos(w[k]) || impShape)) {
            std::string ib = enLemma(w[k], tt);
            if (k + 1 < w.size() && gEnVerb.count(ib + " " + w[k + 1])) { ib += " " + w[k + 1]; w.erase(w.begin() + k + 1); }   // look at, come back
            std::string inf = waVerbFor(ib);
            std::string impRest;
            if (inf.find(' ') != std::string::npos && inf.rfind("si ", 0) != 0) { impRest = inf.substr(inf.find(' ') + 1); inf = inf.substr(0, inf.find(' ')); }
            if (!inf.empty()) {
                Verb v = conjugate(inf);
                int p = letUs ? 3 : 4;
                std::vector<std::string> out;
                if (negI) out.push_back("ni");
                size_t verbAt = out.size();
                out.push_back(v.f[0].size() == 6 ? v.f[0][p] : inf);
                if (negI) out.push_back("nén");
                size_t r = k + 1;
                // pronouns follow the imperative: dinez mel (give it to me), dinez mi li pwin, tchantez l'
                static const std::map<std::string, std::string> postDat = {{"me", "mi"}, {"him", "lî"}, {"her", "lî"}, {"us", "nos"}, {"them", "lzî"}};
                static const std::map<std::string, std::string> postDir = {{"me", "mi"}, {"him", "l'"}, {"her", "l'"}, {"it", "l'"}, {"us", "nos"}, {"them", "les"}};
                if (r < w.size() && postDir.count(w[r])) {
                    std::string base = enLemma(w[k], tt);
                    if ((w[r] == "it" || w[r] == "them") && r + 2 < w.size() + 0 && r + 2 <= w.size() - 1 && w[r + 1] == "to" && postDat.count(w[r + 2])) {
                        std::string d = postDat.at(w[r + 2]);
                        out.push_back(d == "mi" ? "mel" : d == "nos" ? "nos l'" : d);   // dinez mel, dijhoz nos l', dinez lî
                        r += 3;
                    } else if (r + 1 < w.size() && dativeVerbs.count(base) && postDat.count(w[r])) {
                        out.push_back(postDat.at(w[r])); ++r;
                    } else { out.push_back(postDir.at(w[r])); ++r; }
                }
                // negative command: the pronoun goes back before the verb (ni lî dinez nén)
                if (negI && out.size() > verbAt + 2) { std::string pr = out[verbAt + 2]; out.erase(out.begin() + verbAt + 2); out.insert(out.begin() + verbAt, pr == "mel" ? "mel" : pr); }
                if (!impRest.empty()) out.push_back(impRest);
                if (r < w.size() && (w[r] == "that" || w[r] == "this") && r + 1 == w.size()) { out.push_back(w[r] == "that" ? "çoula" : "çouci"); r = w.size(); }
                if (r < w.size() && w[r] == "here" && r + 1 == w.size()) { out.push_back("vaici"); r = w.size(); }
                if (r < w.size()) out.push_back(buildNP(w, r, w.size(), "", g.notes).text);
                g.text = elide(out);
                if (!g.text.empty()) g.text[0] = (char)std::toupper((unsigned char)g.text[0]);
                g.text += " !";
                return g;
            }
        }
    }
    // negative words (reference negation: ni ... nén / rén / måy / pus; nén d' + noun)
    std::string negWord = "nén";
    bool negPre = false;
    for (size_t k = 0; k < w.size(); ++k) {
        if (w[k] == "never") { negPre = true; negWord = "måy"; w.erase(w.begin() + k); --k; continue; }
        if (w[k] == "nothing" || (w[k] == "anything" && negWord == "nén")) { if (w[k] == "nothing") negPre = true; negWord = "rén"; w.erase(w.begin() + k); --k; continue; }
        if (w[k] == "anymore") { negWord = "pus"; w.erase(w.begin() + k); --k; continue; }
        if (k + 1 < w.size() && ((w[k] == "any" && w[k + 1] == "more") || (w[k] == "no" && w[k + 1] == "longer"))) {
            if (w[k] == "no") negPre = true;
            negWord = "pus"; w.erase(w.begin() + k, w.begin() + k + 2); --k; continue;
        }
        if (w[k] == "no" && k > 0) negPre = true;                     // "I have no bread" -> nén d' pwin
        if (w[k] == "yet" && k > 0) { negWord = "nén co"; w.erase(w.begin() + k); --k; continue; }   // not yet -> nén co
    }
    if (w.empty()) return g;
    bool nobody = false;
    if (w[0] == "nobody" || w[0] == "nothing" || (w.size() > 1 && w[0] == "no" && w[1] == "one")) {
        nobody = true; w.erase(w.begin(), w.begin() + (w[0] == "no" ? 2 : 1)); negPre = true; negWord = "";
    }
    size_t i = 0;
    std::string wh;
    if (whWords.count(w[0])) { wh = whWords.at(w[0]); ++i; }
    bool inverted = false;
    // question inversion: (do|does|did|will|can|is|are|am|was|were) + subject ...
    int tense = T_PRES, person = 2;
    bool neg = false, progressive = false, modalCan = false, modalWant = false, goingTo = false, perfect = false;
    std::string beComplementMode;   // "be" + adjective / noun / idiom
    auto isAux = [](const std::string& x) {
        return x == "do" || x == "does" || x == "did" || x == "will" || x == "would" || x == "can" || x == "could" || x == "am" ||
               x == "is" || x == "are" || x == "was" || x == "were" || x == "have" || x == "has" || x == "had";
    };
    std::string auxFront;
    bool negAux = false;
    if (i < w.size() && isAux(w[i]) && i + 1 < w.size() && (subj.count(w[i + 1]) || dets.count(w[i + 1]) || w[i + 1].rfind("zzn", 0) == 0)) { auxFront = w[i]; ++i; inverted = true; }
    else if (i + 2 < w.size() && isAux(w[i]) && w[i + 1] == "not" && (subj.count(w[i + 2]) || dets.count(w[i + 2]))) {
        auxFront = w[i]; i += 2; inverted = true; negAux = true;                // why don't you go …?
    }

    // subject
    std::string subjWa;
    bool subjFem = false;
    if (nobody) { person = 2; subjWa = "nolu"; }
    else if (i < w.size() && w[i].rfind("zzn", 0) == 0 && w[i].find('\'') == std::string::npos) { person = 2; subjWa = w[i]; ++i; }
    else if (i + 2 < w.size() && w[i] == "it" && (w[i + 1] == "is" || w[i + 1] == "was") &&
             (w[i + 2] == "cold" || w[i + 2] == "hot" || w[i + 2] == "warm")) {
        // weather: i fwait froed / tchôd
        Verb fe = conjugate("fé");
        g.text = std::string("I ") + (w[i + 1] == "was" ? fe.f[1][2] : fe.f[0][2]) + " " + (w[i + 2] == "cold" ? "froed" : "tchôd") + (question ? " ?" : ".");
        return g;
    }
    else if (i + 1 < w.size() && (w[i] == "it" || w[i] == "this" || w[i] == "that") && (w[i + 1] == "is" || w[i + 1] == "was")) {
        person = 2; subjWa = "ci"; ++i;                                // c' est, c' esteut
    }
    else if (i < w.size() && subj.count(w[i])) { person = subj.at(w[i]).first; subjWa = subj.at(w[i]).second; subjFem = w[i] == "she"; ++i; }
    else {
        // noun-phrase subject: up to the first auxiliary or verb
        size_t j = i;
        while (j < w.size()) {
            int tt;
            if (isAux(w[j])) break;
            if (j > i && !dets.count(w[j]) && !enLemma(w[j], tt).empty() && bestWa(w[j], "a").wa.empty()) break;
            ++j;
        }
        if (j > i) {
            NP np = buildNP(w, i, j, "", g.notes, true);
            subjWa = np.text; person = np.plural ? 5 : 2; subjFem = np.fem;
            i = j;
        }
    }
    tense = T_PRES;
    if (negAux) neg = true;
    std::string aux = auxFront;
    if (aux.empty() && i < w.size() && isAux(w[i])) { aux = w[i]; ++i; }
    if (i < w.size() && w[i] == "not") { neg = true; ++i; }
    // future perfect / conditional perfect: will have + pp, would have + pp
    if ((aux == "will" || aux == "would") && i < w.size() && w[i] == "have" && i + 1 < w.size()) {
        int tt; if (!enLemma(w[i + 1], tt).empty() && (tt == T_PP || tt == T_PAST)) { perfect = true; ++i; }
    }
    if (aux == "will") tense = T_FUT;
    else if (aux == "would") tense = T_COND;
    else if (aux == "did") tense = T_PAST;
    else if (aux == "can") modalCan = true;
    else if (aux == "could") { modalCan = true; tense = T_COND; }
    else if (aux == "have" || aux == "has") perfect = true;
    else if (aux == "had") { perfect = true; tense = T_IMPF; }
    else if (aux == "was" || aux == "were") tense = T_IMPF;
    // "going to" + verb
    if ((aux == "am" || aux == "is" || aux == "are") && i + 1 < w.size() && w[i] == "going" && w[i + 1] == "to") {
        int tt;
        bool verbNext = i + 2 < w.size() && !enLemma(w[i + 2], tt).empty() && w[i + 2] != "the";
        if (verbNext) { goingTo = true; i += 2; }
        else { w[i] = "go"; }      // "going to Liège" -> aler a Lidje
    }
    if (i + 1 < w.size() && w[i] == "used" && w[i + 1] == "to") { tense = T_IMPF; i += 2; }
    if (i < w.size() && w[i] == "want" && i + 1 < w.size() && w[i + 1] == "to") { modalWant = true; i += 2; }
    if (i < w.size() && (w[i] == "wants" || w[i] == "wanted") && i + 1 < w.size() && w[i + 1] == "to") { modalWant = true; if (w[i] == "wanted") tense = T_PAST; i += 2; }
    if (i < w.size() && w[i] == "not") { neg = true; ++i; }

    // object pronouns placed before the verb
    std::vector<std::string> clitics;
    // main verb
    std::string vBase;
    int vt = T_PRES;
    bool beMain = false;
    if (i < w.size() && objPro.count(w[i]) && aux.empty()) { /* "you me"? ignore */ }
    if (i < w.size()) {
        std::string l = enLemma(w[i], vt);
        bool beAux = aux == "am" || aux == "is" || aux == "are" || aux == "was" || aux == "were";
        if (!l.empty() && beAux && vt == T_PRES && !(goingTo || modalCan || modalWant) && w[i] != "go" && !bestWa(w[i], "a").wa.empty()) l.clear();   // "is clean" = esse + adjective
        if (!l.empty()) { vBase = l; ++i; }
    }
    // phrasal verbs: go in, come back, get up, look at, pick up (learned list first, then the dictionary)
    {
        static const std::set<std::string> particles = {"in", "out", "up", "down", "back", "off", "away", "over", "at", "on", "for", "to", "round", "around", "inside"};
        if (!vBase.empty() && i < w.size() && !particles.count(w[i]) && gEnVerb.count(vBase + " " + w[i])) { vBase += " " + w[i]; ++i; }
        else if (!vBase.empty() && i < w.size() && particles.count(w[i])) {
            std::string ph = vBase + " " + w[i];
            bool known = gEnVerb.count(ph) > 0;
            if (!known && w[i] != "to" && w[i] != "for" && w[i] != "at" && w[i] != "on") known = !bestWa("to " + ph, "v").wa.empty();
            if (known) { vBase = ph; ++i; }
        }
    }
    if (vBase.empty() && (aux == "am" || aux == "is" || aux == "are" || aux == "was" || aux == "were")) { vBase = "be"; beMain = true; }
    if (vBase.empty() && (aux == "have" || aux == "has" || aux == "had") && !perfect) vBase = "have";
    if (vBase.empty() && perfect) { vBase = "have"; perfect = false; }
    if (vBase.empty()) { vBase = "be"; beMain = true; }
    if (vt == T_PAST && aux.empty()) tense = T_PAST;
    if (vt == T_GER && (aux == "am" || aux == "is" || aux == "are")) progressive = true;
    if (vt == T_GER && (aux == "was" || aux == "were")) tense = T_IMPF;
    if (vBase == "be" && aux.empty() && vt == T_PAST) tense = T_IMPF;   // was/were -> esteu
    if (vBase == "be" && !aux.empty() && !beMain) {}                     // "is being"
    // objects (pronoun)
    if (i < w.size() && objPro.count(w[i]) && !(vBase == "be")) {
        // "give him the bread": a pronoun followed by a noun phrase is the indirect object (lî)
        bool dat = dativeVerbs.count(vBase) && i + 1 < w.size() && !preps.count(w[i + 1]) && !objPro.count(w[i + 1]);
        clitics.push_back(dat ? datPro.at(w[i]) : objPro.at(w[i]));
        ++i;
    }
    if (negPre) neg = true;

    // idioms with be: be hungry/thirsty/afraid/cold/hot
    std::string idiomRest;
    if (vBase == "be" && i < w.size()) {
        static const std::map<std::string, std::string> beIdiom = {
            {"hungry", "fwin"}, {"thirsty", "soe"}, {"afraid", "peu"}, {"scared", "peu"}, {"cold", "frèd"}, {"hot", "tchôd"}};
        auto bi = beIdiom.find(w[i]);
        if (bi != beIdiom.end() && w.size() == i + 1) { vBase = "have"; idiomRest = bi->second; ++i; }
    }

    // Walloon verb
    std::string inf = waVerbFor(vBase);
    if (inf.empty()) { g.notes.push_back("no Walloon verb for '" + vBase + "'"); inf = "[" + vBase + "]"; }
    if (inf.rfind("si ", 0) == 0 || inf.rfind("s' ", 0) == 0) {          // reflexive: si lever -> dji m' lieve, i s' lieve
        inf = inf.substr(3);
        static const char* rf[6] = {"@mi", "@ti", "@si", "@nos", "@vos", "@si"};
        clitics.insert(clitics.begin(), rf[person]);
    }
    if (inf.find(' ') != std::string::npos && inf[0] != '[') {             // moussî foû: verb + adverb
        size_t sp = inf.find(' ');
        idiomRest = inf.substr(sp + 1) + (idiomRest.empty() ? "" : " " + idiomRest);
        inf = inf.substr(0, sp);
    }
    int wTense = tense;
    std::vector<std::string> out;
    bool whBe = !wh.empty() && vBase == "be" && !perfect && !goingTo;
    if (!wh.empty() && !whBe) { out.push_back(wh); out.push_back("ç'"); out.push_back("ki"); }   // cwand ç' ki vos vnoz ?
    else if (whBe) out.push_back(wh);
    // yes/no questions with "vos", "i" or "ele" as subject invert, as in the parallel text:
    // Avoz veyou ? (the pronoun vos is dropped), N' alez v' nén ?, Aveut i … ?, A-t ele … ?, E-st i … ?
    bool invQ = (question || inverted) && wh.empty() && inverted && (subjWa == "vos" || subjWa == "i" || subjWa == "ele");
    if ((question || inverted) && wh.empty() && !invQ && !whBe) { out.push_back("est"); out.push_back("ç'"); out.push_back("ki"); }
    if (!whBe && !invQ) out.push_back(subjWa);
    if (neg) out.push_back("n'");
    for (auto& c : clitics) out.push_back(c);
    size_t clPos = out.size();                                         // later pronouns go here, before the verb

    auto finite = [&](const std::string& lemma, int t) -> std::string {
        Verb v = conjugate(lemma);
        int tt = (t == T_PAST) ? T_PRES : t;
        if (tt < 0 || tt > 3 || v.f[tt].size() < 6) return lemma;
        return v.f[tt][person];
    };
    std::string nonFinite;
    if (goingTo) { out.push_back(finite("aler", T_PRES)); nonFinite = inf; }
    else if (modalCan) { out.push_back(finite("poleur", tense == T_COND ? T_COND : T_PRES)); nonFinite = inf; }
    else if (modalWant) {
        if (tense == T_PAST) { out.push_back(finite("aveur", T_PRES)); nonFinite = conjugate("voleur").pp + " " + inf; }
        else { out.push_back(finite("voleur", T_PRES)); nonFinite = inf; }
    }
    else if (perfect || (tense == T_PAST && !(vBase == "be"))) {
        Verb v = conjugate(inf);
        int at = tense == T_IMPF ? T_IMPF : tense == T_FUT ? T_FUT : tense == T_COND ? T_COND : T_PRES;
        out.push_back(finite("aveur", at));
        nonFinite = v.pp.empty() ? inf : v.pp;
    } else {
        out.push_back(finite(inf, wTense == T_PAST ? T_IMPF : wTense));
    }
    if (whBe) out.push_back(subjWa);
    if (invQ) {
        size_t fp = clPos;                                               // the finite verb follows the clitics
        if (fp < out.size()) {
            std::string fv = out[fp];
            if (subjWa == "vos") { if (neg) out.insert(out.begin() + fp + 1, "v'"); }
            else {
                char32_t last = toU32(fv).empty() ? U' ' : toU32(fv).back();
                if (fv == "est") out[fp] = "e-st";
                else if (isVowelCp(last)) out[fp] = fv + "-t";
                out.insert(out.begin() + fp + 1, subjWa);
            }
        }
    }
    if (neg && !negWord.empty()) out.push_back(negWord);
    if (!nonFinite.empty()) out.push_back(nonFinite);
    if (!idiomRest.empty()) for (auto& piece : split(idiomRest, " ")) if (!piece.empty()) out.push_back(piece);

    // rest of the sentence: objects, prepositional phrases, adverbs
    while (i < w.size()) {
        const std::string& x = w[i];
        if (x == "not") { ++i; continue; }
        if (objPro.count(x) && (x != "you" || !subjWa.empty())) {
            bool dat = dativeVerbs.count(vBase) && i + 1 < w.size() && !preps.count(w[i + 1]) && !objPro.count(w[i + 1]);
            out.insert(out.begin() + clPos, dat ? datPro.at(x) : objPro.at(x)); ++clPos; ++i; continue;
        }
        if (possPro.count(x)) { out.push_back(possPro.at(x)); ++i; continue; }   // c' est da mi
        {
            int t2;
            // "to clean" after a noun -> a rnetyî; "(in order) to make" after a clause -> po fé
            if (x == "to" && i + 1 < w.size() && !dets.count(w[i + 1]) && !enLemma(w[i + 1], t2).empty() && t2 == T_PRES &&
                (bestWa(w[i + 1], "n").wa.empty() || i + 2 == w.size() || dets.count(w[i + 2]) || objPro.count(w[i + 2]))) {
                std::string v2 = waVerbFor(enLemma(w[i + 1], t2));
                if (!v2.empty()) {
                    bool afterNoun = i > 0 && (!bestWa(w[i - 1], "n").wa.empty() || w[i - 1] == "nothing" || w[i - 1] == "something");
                    out.push_back(afterNoun ? "a" : "po");
                    if (v2.rfind("si ", 0) == 0) { out.push_back("si"); v2 = v2.substr(3); }
                    out.push_back(v2);
                    i += 2;
                    continue;
                }
            }
            // without knowing -> sins sawè; for getting -> po aveur
            if (preps.count(x) && x != "to" && i + 1 < w.size() && !enLemma(w[i + 1], t2).empty() && t2 == T_GER) {
                std::string v2 = waVerbFor(enLemma(w[i + 1], t2));
                if (!v2.empty()) { out.push_back(preps.at(x)); out.push_back(v2); i += 2; continue; }
            }
        }
        auto ef = gEnFunc.find(x);
        std::string prep;
        if (preps.count(x) && i + 1 < w.size() && (tonic.count(w[i + 1]) || objPro.count(w[i + 1]))) {
            // "give it to him" -> dji lî dene; "with him" -> avou lu
            if (x == "to" && dativeVerbs.count(vBase) && datPro.count(w[i + 1])) {
                out.insert(out.begin() + clPos, datPro.at(w[i + 1])); ++clPos; i += 2; continue;
            }
            out.push_back(preps.at(x));
            out.push_back(tonic.count(w[i + 1]) ? tonic.at(w[i + 1]) : w[i + 1]);
            i += 2; continue;
        }
        if (preps.count(x)) { prep = preps.at(x); ++i; }
        // noun phrase?
        size_t j = i;
        while (j < w.size() && !preps.count(w[j]) && !(gEnFunc.count(w[j]) && !dets.count(w[j])) && w[j] != "and") ++j;
        if (j > i) {
            // adjective after be with no determiner: predicate adjective
            static const std::map<std::string, std::string> intens = {
                {"very", "foirt"}, {"completely", "tot"}, {"quite", "pår"}, {"too", "trop"}, {"so", "si"}, {"all", "tot"}, {"really", "vormint"}, {"rather", "pus vite"}};
            if (vBase == "be" && prep.empty() && !dets.count(w[i]) && (!bestWa(w[i], "a").wa.empty() || intens.count(w[i]))) {
                bool allAdj = true;
                for (size_t k = i; k < j; ++k) if (bestWa(w[k], "a").wa.empty() && !intens.count(w[k])) { allAdj = false; break; }
                if (allAdj) {
                    for (size_t k = i; k < j; ++k) {
                        if (intens.count(w[k])) { out.push_back(intens.at(w[k])); continue; }
                        std::string a = bestWa(w[k], "a").wa;
                        if (subjFem) a = feminise(a);                           // mi måjhon est grande
                        if (person == 3 || person == 5) a = subjFem && endsWith(a, "e") ? a.substr(0, a.size() - 1) + "es" : pluralWa(a);
                        out.push_back(a);
                    }
                    i = j;
                    continue;
                }
            }
            // proper noun / place name: keep as is when unknown
            if (j == i + 1 && prep != "" && bestWa(w[i], "n").wa.empty()) {
                if (!prep.empty()) out.push_back(prep);
                std::string nm = w[i]; nm[0] = (char)std::toupper((unsigned char)nm[0]);
                auto hits = std::vector<Hit>();
                out.push_back(nm);
                i = j;
                continue;
            }
            NP np = buildNP(w, i, j, prep, g.notes);
            out.push_back(np.text);
            i = j;
            continue;
        }
        if (!prep.empty()) { out.push_back(prep); continue; }
        if (ef != gEnFunc.end()) { out.push_back(ef->second); ++i; continue; }
        out.push_back("[" + x + "]");
        ++i;
    }
    // predicate adjective agreement with a feminine subject
    g.text = elide(out);
    if (!g.text.empty()) g.text[0] = (char)std::toupper((unsigned char)g.text[0]);
    g.text += question || !wh.empty() || inverted ? " ?" : ".";
    if (progressive) g.notes.push_back("progressive rendered with the simple present (Walloon has no -ing tense)");
    return g;
}

// ───────────── Walloon -> English ─────────────

static std::vector<std::string> waTokens(const std::string& line) {
    std::string s = lower(line);
    for (size_t p; (p = s.find("’")) != std::string::npos;) s.replace(p, std::string("’").size(), "'");
    std::vector<std::string> t;
    std::string cur;
    auto flush = [&]() { if (!cur.empty()) t.push_back(cur); cur.clear(); };
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '\'') { cur += c; flush(); continue; }   // dj' t' l' n' ...
        if (c == ' ' || c == ',' || c == '.' || c == '!' || c == '?' || c == ';' || c == ':' || c == '"') { flush(); continue; }
        cur += c;
    }
    flush();
    // fused forms from the reference spelling: djel voe, i nel voet nén, i mel dene, kel
    static const std::map<std::string, std::pair<std::string, std::string>> fused = {
        {"djel", {"dj'", "el"}}, {"nel", {"n'", "el"}}, {"mel", {"@m'", "el"}}, {"tel", {"@t'", "el"}}, {"kel", {"k'", "el"}},
        {"djelzès", {"dj'", "les"}}, {"nelzès", {"n'", "les"}}};
    std::vector<std::string> o;
    for (auto& x : t) {
        auto it = fused.find(x);
        if (it != fused.end()) { o.push_back(it->second.first); o.push_back(it->second.second); }
        else o.push_back(x);
    }
    return o;
}

// Tidy English produced from Walloon double negatives and "ki" clauses:
// "do not sing never" -> "never sing"; "want that you sing" -> "want you to sing"
static std::string tidyEnglish(std::string s) {
    auto words = split(s, " ");
    auto base = [](const std::string& v) { int tt; std::string b = enLemma(v, tt); return b.empty() ? v : b; };
    for (size_t i = 0; i + 2 < words.size(); ++i) {
        if ((words[i] == "do" || words[i] == "does" || words[i] == "did") && words[i + 1] == "not") {
            // look ahead for never / nothing / nobody in the same clause
            for (size_t k = i + 2; k < words.size() && k < i + 7; ++k) {
                std::string wk = words[k];
                std::string bare = wk; while (!bare.empty() && (bare.back() == '.' || bare.back() == '?' || bare.back() == '!')) bare.pop_back();
                if (bare == "never" || bare == "nothing") {
                    std::string v = words[i + 2], tail = wk.substr(bare.size());
                    std::string vf = words[i] == "does" ? en3sg(v) : words[i] == "did" ? enPast(v) : v;
                    if (bare == "never") { words[i] = "never"; words[i + 1] = vf; words.erase(words.begin() + i + 2); --k; words.erase(words.begin() + k); if (!tail.empty() && k > 0) words[k - 1] += tail; }
                    else { words[i] = vf; words.erase(words.begin() + i + 1, words.begin() + i + 3); }
                    break;
                }
                if (bare == "longer" && k > 0 && words[k - 1] == "no") { words[k - 1] = "any"; words[k] = "more" + wk.substr(bare.size()); break; }
                if (bare == "more" && words[k - 1] != "any") { words.insert(words.begin() + k, "any"); break; }
            }
        }
    }
    s.clear();
    for (auto& x : words) s += (s.empty() ? "" : " ") + x;
    // want that you sing -> want you to sing
    static const std::map<std::string, std::string> objOf = {{"I", "me"}, {"you", "you"}, {"he", "him"}, {"she", "her"}, {"it", "it"}, {"we", "us"}, {"they", "them"}};
    for (const char* wv : {"want that ", "wants that ", "wanted that "}) {
        size_t p = s.find(wv);
        if (p == std::string::npos) continue;
        size_t a = p + std::strlen(wv);
        size_t sp = s.find(' ', a);
        if (sp == std::string::npos) continue;
        std::string su = s.substr(a, sp - a);
        if (!objOf.count(su)) continue;
        size_t sp2 = s.find_first_of(" .?!", sp + 1);
        std::string v = s.substr(sp + 1, (sp2 == std::string::npos ? s.size() : sp2) - sp - 1);
        s = s.substr(0, p) + std::string(wv).substr(0, std::strlen(wv) - 5) + objOf.at(su) + " to " + base(v) + (sp2 == std::string::npos ? "" : s.substr(sp2));
    }
    return s;
}

struct W2E { std::string text; std::vector<std::string> notes; };

static bool isNounWord(const std::string& w) {
    static std::set<std::string> nouns;
    if (nouns.empty())
        for (auto& r : gRows) if (!r.flag && (r.pos == "m" || r.pos == "f")) nouns.insert(lower(r.wa));
    return nouns.count(w) > 0;
}

static W2E walloonToEnglishCore(const std::string& line, const Opts& o);

static W2E walloonToEnglish(const std::string& line, const Opts& o) {
    // i fåt ki dji tchante -> I must sing;  i n' fåt nén ki ... -> must not
    auto t = waTokens(line);
    size_t k = 0;
    bool negF = false;
    if (t.size() > 3 && (t[0] == "i" || t[0] == "il")) {
        k = 1;
        if (t[k] == "n'") { negF = true; ++k; }
        if (k < t.size() && t[k] == "fåt") {
            ++k;
            if (negF && k < t.size() && (t[k] == "nén" || t[k] == "nin")) ++k;
            if (k < t.size() && (t[k] == "ki" || t[k] == "k'")) {
                ++k;
                std::string rest;
                for (size_t j = k; j < t.size(); ++j) rest += (rest.empty() || rest.back() == '\'' ? "" : " ") + t[j];
                if (line.find('?') != std::string::npos) rest += " ?";
                W2E r = walloonToEnglishCore(rest, o);
                auto ws = split(r.text, " ");
                if (ws.size() >= 2) {
                    int tt; std::string b = enLemma(ws[1], tt);
                    std::string tail;
                    while (!ws.back().empty() && std::strchr(".?!", ws.back().back())) { tail = ws.back().back() + tail; ws.back().pop_back(); }
                    if (!b.empty()) ws[1] = b;
                    std::string s = ws[0] + (negF ? " must not" : " must");
                    for (size_t j = 1; j < ws.size(); ++j) if (!ws[j].empty()) s += " " + ws[j];
                    r.text = s + (tail.empty() ? "." : tail);
                    return r;
                }
            }
        }
    }
    W2E r = walloonToEnglishCore(line, o);
    r.text = tidyEnglish(r.text);
    return r;
}

static W2E walloonToEnglishCore(const std::string& line, const Opts& o) {
    W2E res;
    auto t = waTokens(line);
    std::vector<std::string> out;
    int person = -1;
    std::string subjEn;
    bool neg = false;
    std::vector<std::string> pendingObj;
    bool question = line.find('?') != std::string::npos;
    bool exclaim = false;
    bool verbDone = false;
    bool npPlural = false;     // last determiner was plural (les, des, mes...)
    bool whQ = false;

    auto role = [&](const std::string& x, const std::string& pref) -> std::pair<std::string, std::string> {
        auto r = gFuncAll.equal_range(x);
        for (auto it = r.first; it != r.second; ++it) if (it->second.second.rfind(pref, 0) == 0) return it->second;
        return {"", ""};
    };
    static const std::set<std::string> clit = {"m'", "mi", "t'", "ti", "l'", "el", "les", "lyi", "vs", "vos", "nos", "nn'", "n'", "ni", "s'", "si", "î", "end", "nd",
                                               "lî", "lzî", "elzî", "elzès", "@m'", "@t'"};
    auto nextVerb = [&](size_t k) {   // skip object clitics and negation
        while (k < t.size() && clit.count(t[k]) && analyseVerb(t[k]).empty()) ++k;
        return k < t.size() && !analyseVerb(t[k]).empty();
    };


    for (size_t i = 0; i < t.size(); ++i) {
        const std::string& x = t[i];
        // c' est / c' esteut -> it is / it was
        if (x == "c'" && i + 1 < t.size() && (t[i + 1] == "est" || t[i + 1] == "esteut")) {
            out.push_back(t[i + 1] == "est" ? (neg ? "it is not" : "it is") : "it was"); ++i; verbDone = true; person = 2; continue;
        }
        // da mi -> mine
        if (x == "da" && i + 1 < t.size()) {
            static const std::map<std::string, std::string> pp = {{"mi", "mine"}, {"vos", "yours"}, {"ti", "yours"}, {"lu", "his"}, {"leye", "hers"}, {"nos", "ours"}, {"zels", "theirs"}, {"zeles", "theirs"}};
            if (pp.count(t[i + 1])) { out.push_back(pp.at(t[i + 1])); ++i; continue; }
        }
        // stressed pronouns after a preposition: avou lu, po leye, a zels
        {
            static const std::map<std::string, std::string> tn = {{"lu", "him"}, {"leye", "her"}, {"zels", "them"}, {"zeles", "them"}};
            if (tn.count(x) && !out.empty()) { out.push_back(tn.at(x)); continue; }
        }
        // nén d' pwin / pont d' aiwe -> (not) any bread
        if ((x == "d'" || x == "di") && i > 0 && (t[i - 1] == "nén" || t[i - 1] == "nin" || t[i - 1] == "pont")) { out.push_back("any"); continue; }
        if (x == "pont" && neg) { continue; }
        // "est ç' ki" question marker
        if (x == "est" && i + 2 < t.size() && t[i + 1] == "ç'" && (t[i + 2] == "ki" || t[i + 2] == "k'")) { question = true; whQ = true; i += 2; continue; }
        // subject pronoun (only if a verb follows)
        auto sr = role(x, "subj");
        if (!sr.second.empty() && person < 0 && nextVerb(i + 1)) {
            static const std::map<std::string, int> pn = {{"subj1", 0}, {"subj2", 1}, {"subj3", 2}, {"subj3f", 2}, {"subj3o", 2}, {"subj4", 3}, {"subj5", 4}};
            person = pn.count(sr.second) ? pn.at(sr.second) : 2;
            subjEn = sr.first;
            continue;
        }
        // negation
        if (x == "n'" || x == "ni") { neg = true; continue; }
        if ((x == "nén" || x == "nin") && !out.empty()) { continue; }
        // object clitics before the verb
        if (person >= 0 && (x == "m'" || x == "mi" || x == "l'" || x == "el" || x == "les" || x == "lyi" || x == "vs" || x == "vos" || x == "nos" || x == "t'" || x == "ti" || x == "s'" || x == "si" ||
                            x == "lî" || x == "lzî" || x == "elzî" || x == "elzès" || x == "@m'" || x == "@t'") && nextVerb(i + 1) && !(isNounWord(t[i + 1]) && analyseVerb(t[i + 1]).empty())) {
            static const std::map<std::string, std::string> oe = {
                {"m'", "me"}, {"mi", "me"}, {"l'", "it"}, {"el", "it"}, {"les", "them"}, {"elzès", "them"}, {"lyi", "him"}, {"vs", "you"}, {"vos", "you"}, {"nos", "us"},
                {"t'", "you"}, {"ti", "you"}, {"s'", "himself"}, {"si", "himself"},
                {"lî", "^him"}, {"lzî", "^them"}, {"elzî", "^them"}, {"@m'", "^me"}, {"@t'", "^you"}};   // ^ = indirect object
            pendingObj.push_back(oe.at(x));
            continue;
        }
        // verb
        auto an = analyseVerb(x);
        bool expectVerb = person >= 0 && !verbDone;
        bool nounSubject = person < 0 && !out.empty() && !verbDone;   // "li tchén magne"
        if (!an.empty() && (expectVerb || nounSubject || (role(x, "art").second.empty() && role(x, "prep").second.empty() && role(x, "det").second.empty()))) {
            VForm vf = an.front();
            for (auto& a : an) if (person >= 0 && a.person == person) { vf = a; break; }
            bool imperative = person < 0 && out.empty() && (vf.person == 4 || vf.person == 3 || vf.person == 1) && vf.tense == T_PRES;
            if (imperative) {
                std::string base0 = enBaseOfVerb(vf.lemma);
                out.push_back((vf.person == 3 ? std::string("let's ") : std::string("")) + (neg ? "don't " : "") + base0);
                neg = false; verbDone = true;
                if (i + 1 < t.size() && (t[i + 1] == "nén" || t[i + 1] == "nin")) ++i;
                question = false; exclaim = true;
                continue;
            }
            if (person < 0 && nounSubject) {
                // noun subject already written: 3rd person, no pronoun
                person = npPlural ? 5 : 2;
                for (auto& a : an) if (a.person == person) { vf = a; break; }
                subjEn = "";
            } else if (person < 0) {
                person = vf.person >= 0 ? vf.person : 2;
                subjEn = (person == 2) ? "he" : (person == 5 ? "they" : kEnSubj[person]);
                if (vf.person == 2 || vf.person == 5) subjEn = vf.person == 5 ? "they" : "it";
            }
            if (vf.person == 5 && subjEn == "he") subjEn = "they";
            if (vf.person >= 0 && person != vf.person && person >= 0 && !(person == 2 && vf.person == 5)) {}
            // person: from the subject pronoun when known (regular -e endings serve dji and i alike)
            int p = person >= 0 ? person : (vf.person >= 0 ? vf.person : 2);
            for (auto& a : an) if (person == 2 && a.person == 5 && subjEn == "he") { p = 5; subjEn = "they"; vf = a; break; }
            if (subjEn == "they") p = 5;
            if (subjEn.empty() && (person == 2 || person == 5)) p = person;
            verbDone = true;
            int tense = vf.tense == T_SUBJ ? T_PRES : vf.tense;
            std::string lemma = vf.lemma;
            size_t used = 0;
            // passé composé: aveur/awè + participle  -> past
            std::string mainLemma = lemma;
            int auxTense = tense;
            if ((lemma == "aveur" || lemma == "awè") && tense <= T_COND) {
                size_t k = i + 1;
                bool n2 = false;
                if (k < t.size() && (t[k] == "nén" || t[k] == "nin")) { n2 = true; ++k; }
                if (k < t.size()) {
                    auto pa = analyseVerb(t[k]);
                    for (auto& a : pa)
                        if (a.tense == T_PP || (a.tense == T_INF && conjugate(a.lemma).pp == t[k])) {
                            mainLemma = a.lemma; tense = auxTense == T_PRES ? T_PAST : 100 + auxTense; used = k - i; if (n2) neg = true; break;
                        }
                }
            }
            // aler + infinitive -> going to
            std::string goingTo;
            if (lemma == "aler" && tense == T_PRES && i + 1 < t.size()) {
                size_t k = i + 1;
                if (t[k] == "nén") { neg = true; ++k; }
                if (k < t.size()) for (auto& a : analyseVerb(t[k])) if (a.tense == T_INF) { goingTo = enBaseOfVerb(a.lemma); used = k - i; break; }
            }
            // modal poleur/voleur + infinitive
            std::string modalInf;
            if ((mainLemma == "poleur" || mainLemma == "voleur") && i + used + 1 < t.size()) {
                size_t k = i + used + 1;
                if (t[k] == "nén") { neg = true; ++k; }
                if (k < t.size()) for (auto& a : analyseVerb(t[k])) if (a.tense == T_INF) { modalInf = enBaseOfVerb(a.lemma); used = k - i; break; }
            }
            // negation right after the verb
            if (i + used + 1 < t.size() && (t[i + used + 1] == "nén" || t[i + used + 1] == "nin")) { neg = true; ++used; }
            // idiom: lemma + following words
            std::string idiomEn;
            for (auto& id : gIdioms) {
                auto parts = split(id.first, " ");
                if (parts[0] != mainLemma) continue;
                size_t k = i + used + 1, m = 1;
                while (m < parts.size() && k < t.size() && fold(t[k]) == fold(parts[m])) { ++k; ++m; }
                if (m == parts.size()) { idiomEn = id.second; used = k - i - 1; break; }
            }
            std::string base = !idiomEn.empty() ? idiomEn : enBaseOfVerb(mainLemma);
            std::string vp;
            if (!goingTo.empty()) vp = enBeForm(p, T_PRES) + (neg ? " not" : "") + " going to " + goingTo;
            else if (!modalInf.empty()) vp = (mainLemma == "poleur" ? enVerbPhrase("can", p, tense, neg) : enVerbPhrase("want", p, tense, neg) + " to") + " " + modalInf;
            else if (tense >= 100) {   // compound: had / will have / would have + participle
                int at = tense - 100;
                std::string aux = at == T_IMPF ? "had" : at == T_FUT ? "will have" : "would have";
                if (neg) aux = at == T_IMPF ? "had not" : at == T_FUT ? "will not have" : "would not have";
                std::string b0 = split(base, " ")[0], rest = base.size() > b0.size() ? base.substr(b0.size()) : "";
                vp = aux + " " + enPPart(b0) + rest;
            }
            else if (tense == T_IMPF && base != "be" && base != "have" && base != "can" && base != "want" && base != "know") {
                std::string b0 = split(base, " ")[0], rest = base.size() > b0.size() ? base.substr(b0.size()) : "";
                vp = enBeForm(p, T_IMPF) + (neg ? " not " : " ") + enIng(b0) + rest;
            }
            else if (tense == T_PP) vp = enPast(base);
            else if (tense == T_GER) vp = enIng(base);
            else if (tense == T_INF) vp = "to " + base;
            else {
                // "be X" idioms keep "be" inflected
                std::string b0 = split(base, " ")[0];
                std::string rest = base.size() > b0.size() ? base.substr(b0.size()) : "";
                vp = enVerbPhrase(b0, p, tense, neg) + rest;
            }
            bool wantQ = !modalInf.empty() && mainLemma == "voleur";
            if (whQ && !subjEn.empty() && goingTo.empty() && (modalInf.empty() || wantQ) && base != "be" && (tense == T_PRES || tense == T_PAST)) {
                std::string doAux = tense == T_PAST ? "did" : (p == 2 ? "does" : "do");
                out.push_back(doAux + (neg ? " not" : ""));
                out.push_back(subjEn);
                out.push_back(wantQ ? "want to " + modalInf : base);
            } else {
                if (!subjEn.empty()) {
                    if (subjEn == "I" && vp.rfind("is", 0) == 0) vp = "am" + vp.substr(2);
                    out.push_back(subjEn);
                }
                out.push_back(vp);
            }
            {
                // direct objects first, then indirect ones with "to": i mel dene -> he gives it to me;
                // an indirect object alone before a noun object: dji lî dene li pwin -> I give him the bread
                std::vector<std::string> dir, ind;
                for (auto& ob : pendingObj) (ob[0] == '^' ? ind : dir).push_back(ob[0] == '^' ? ob.substr(1) : ob);
                bool moreFollows = i + 1 < t.size();
                for (auto& d : dir) out.push_back(d);
                for (auto& d : ind) out.push_back(dir.empty() && moreFollows ? d : "to " + d);
            }
            pendingObj.clear();
            neg = false;
            subjEn.clear();
            i += used;
            continue;
        }
        if ((x == "ki" || x == "k'") && i > 0 && gFunc.count(t[i - 1]) && gFunc.at(t[i - 1]).second == "q") { whQ = true; person = -1; verbDone = false; continue; }
        // cwand ç' ki vos vnoz ? / ewou ç' k' i dmorèt ? (question word + ç' ki)
        if (x == "ç'" && i > 0 && i + 1 < t.size() && (t[i + 1] == "ki" || t[i + 1] == "k'") && gFunc.count(t[i - 1]) && gFunc.at(t[i - 1]).second == "q") {
            ++i; whQ = true; person = -1; verbDone = false; continue;
        }
        if (x == "et" || x == "mins" || x == "paski" || x == "ki" || x == "k'" || x == "cwand" || x == "si") { person = -1; verbDone = false; npPlural = false; }
        if (x == "les" || x == "des" || x == "mes" || x == "tes" || x == "ses" || x == "nos" || x == "vos" || x == "leus" || x == "ces" || x == "ås") npPlural = true;
        if (x == "li" || x == "l'" || x == "on" || x == "ene" || x == "mi" || x == "si" || x == "nosse" || x == "vosse" || x == "leu" || x == "do" || x == "del" || x == "å" || x == "al") npPlural = false;
        if (x == "l'" && !nextVerb(i + 1)) { out.push_back("the"); continue; }
        // possessive determiner before a noun: nos/vos/mi/ti/si and elided m'/t'/s'
        {
            static const std::map<std::string, std::string> detEn = {
                {"nos", "our"}, {"vos", "your"}, {"mi", "my"}, {"ti", "your"}, {"si", "his"}, {"m'", "my"}, {"t'", "your"}, {"s'", "his"}};
            auto d = detEn.find(x);
            if (d != detEn.end() && i + 1 < t.size() && !gFunc.count(t[i + 1]) && (!nextVerb(i + 1) || (isNounWord(t[i + 1]) && verbDone))) {
                out.push_back(d->second);
                if (x == "nos" || x == "vos") npPlural = true;
                continue;
            }
        }
        // function word
        auto f = gFunc.find(x);
        if (f != gFunc.end()) {
            std::string en = f->second.first;
            const std::string& r = f->second.second;
            if (r.rfind("det", 0) == 0 || r == "art" || r == "prep" || r == "conj" || r == "adv" || r == "q" || r.rfind("subj", 0) == 0) {
                if (x == "on") en = "a";
                if (x == "do" || x == "del") en = (i > 0 && !out.empty() && out.back() != "of") ? "some" : "of the";
                if ((x == "do" || x == "del") && !out.empty() && (out.back().find(' ') != std::string::npos || out.back() == "eat" || true)) en = "some";
                if (x == "des") en = "some";
                out.push_back(en);
                continue;
            }
        }
        if (x == "on") { out.push_back("a"); continue; }
        if (x == "la" || x == "ci" || x == "cial" || x == "chal") { if (!out.empty() && (out.back() == "this" || out.back() == "that")) continue; }
        // dictionary word
        Opts o2 = o; o2.from = L_WA; o2.to = L_EN; o2.all = false; o2.fuzzy = false;
        auto hits = lookup(x, o2);
        for (const char* suf : {"s", "es", "e", "ye", "ès"}) {
            if (!hits.empty() && hits.front().score >= 90) break;
            if (endsWith(x, suf) && x.size() > std::strlen(suf) + 2) {
                auto h2 = lookup(x.substr(0, x.size() - std::strlen(suf)), o2);
                if (!h2.empty() && h2.front().score >= 90) hits = h2;
            }
        }
        if (hits.empty()) { o2.fuzzy = o.fuzzy; hits = lookup(x, o2); }
        if (!hits.empty()) {
            // among the best-scoring hits prefer the one whose French word is closest to the Walloon (cognate)
            int top = hits.front().score;
            size_t bi = 0, bd = SIZE_MAX;
            for (size_t h = 0; h < hits.size() && hits[h].score == top; ++h) {
                std::string fr = fold(hits[h].r->fr);
                size_t par = fr.find(" (");
                if (par != std::string::npos) fr = fr.substr(0, par);
                size_t d = levenshtein(toU32(fold(hits[h].r->wa)), toU32(fr)) * 2 + (hits[h].r->src == "fr-wa" ? 0 : 1);
                if (d < bd) { bd = d; bi = h; }
            }
            std::swap(hits[0], hits[bi]);
            std::string en = split(hits.front().r->en, "; ").front();
            size_t par = en.find(" (");
            if (par != std::string::npos) en = en.substr(0, par);
            if (en.rfind("to ", 0) == 0) en = en.substr(3);
            bool isNoun = hits.front().r->pos == "m" || hits.front().r->pos == "f";
            if (isNoun && npPlural && lower(hits.front().r->wa) != x && en.find(' ') == std::string::npos) {
                static const std::map<std::string, std::string> ip = {{"child", "children"}, {"man", "men"}, {"woman", "women"}, {"foot", "feet"}, {"tooth", "teeth"}, {"mouse", "mice"}};
                en = ip.count(en) ? ip.at(en) : (endsWith(en, "y") ? en.substr(0, en.size() - 1) + "ies" : (endsWith(en, "s") || endsWith(en, "sh") || endsWith(en, "ch") ? en + "es" : en + "s"));
            }
            out.push_back(en + (hits.front().via == "~" ? "(?)" : ""));
        } else out.push_back("[" + x + "]");
    }
    std::string s;
    for (auto& w : out) if (!w.empty()) s += (s.empty() ? "" : " ") + w;
    if (!s.empty()) s[0] = (char)std::toupper((unsigned char)s[0]);
    if (question && !s.empty()) s += "?";
    else if (exclaim && !s.empty()) s += "!";
    else if (!s.empty()) s += ".";
    res.text = s;
    return res;
}

// conjugation table for --conj
static void printConjugation(const std::string& inf) {
    Verb v = conjugate(inf);
    if (v.f[0].size() < 6) { std::cout << inf << ": not a verb I can conjugate (try the infinitive, e.g. tchanter)\n"; return; }
    static const char* pron[6] = {"dji", "ti", "i/ele", "nos", "vos", "i"};
    std::vector<std::pair<std::string, const std::vector<std::string>*>> cols = {
        {"present", &v.f[0]}, {"imperfect", &v.f[1]}, {"future", &v.f[2]}, {"conditional", &v.f[3]}};
    if (v.subj.size() == 6) cols.push_back({"subjunctive", &v.subj});
    if (v.ps.size() == 6) cols.push_back({"passé simple", &v.ps});
    std::cout << inf << "  (" << (v.cls == "irr" ? "irregular" : "class -" + v.cls) << (v.en.empty() ? "" : ", to " + v.en) << ")\n";
    const int W = 14;
    std::printf("  %-8s", "");
    for (auto& c : cols) { std::cout << c.first; for (int pad = (int)toU32(c.first).size(); pad < W; ++pad) std::cout << ' '; }
    std::cout << '\n';
    for (int p = 0; p < 6; ++p) {
        std::cout << "  " << pron[p];
        for (int pad = (int)toU32(pron[p]).size(); pad < 8; ++pad) std::cout << ' ';
        for (auto& c : cols) {
            std::string f = (*c.second)[p];
            std::cout << f;
            for (int pad = (int)toU32(f).size(); pad < W; ++pad) std::cout << ' ';
        }
        std::cout << '\n';
    }
    std::cout << "  past participle: " << v.pp << "   gerund: " << v.ger << "   perfect: dj' a " << v.pp << '\n';
    if (v.subj.size() == 6) std::cout << "  subjunctive after ki: ki dji " << v.subj[0] << ", ki nos " << v.subj[3] << '\n';
    if (v.ps.size() == 6) std::cout << "  (passé simple: written and East Walloon use; elsewhere the perfect replaces it)\n";
}

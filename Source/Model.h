#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <array>
#include <map>
#include <algorithm>
#include <cmath>

// Take Notes: a bar-by-bar track sheet. Everything here is plain data and the rules for changing it;
// nothing in this file touches audio or drawing. Positions are in bars from the start of the song:
// 0.0 is the downbeat of bar 1, 21.5 is halfway through bar 22.
namespace TN
{
//==============================================================================
// The song's metre, learned from Logic as it plays (Logic doesn't tell a plug-in its bar numbers,
// so the bars are counted from the time signatures seen along the way).
struct MeterEvent { int bar = 0; double ppq = 0.0; int num = 4, den = 4; };

struct MeterMap
{
    std::vector<MeterEvent> ev { MeterEvent {} };

    static double barLen (const MeterEvent& e) { return e.num * 4.0 / e.den; }

    const MeterEvent& atPpq (double ppq) const
    {
        const MeterEvent* best = &ev.front();
        for (const auto& e : ev) if (e.ppq <= ppq + 1.0e-6) best = &e;
        return *best;
    }
    const MeterEvent& atBar (int bar) const
    {
        const MeterEvent* best = &ev.front();
        for (const auto& e : ev) if (e.bar <= bar) best = &e;
        return *best;
    }
    // position in bars (0 = bar 1's downbeat)
    double posAtPpq (double ppq) const
    {
        const auto& e = atPpq (ppq);
        return e.bar + (ppq - e.ppq) / barLen (e);
    }
    int beatsInBar (int bar) const { return juce::jlimit (1, 32, atBar (bar).num); }
    juce::String sigAt (int bar) const { const auto& e = atBar (bar); return juce::String (e.num) + "/" + juce::String (e.den); }

    // Logic says: a bar starts at this ppq, in this metre. Note it if it's news.
    bool learn (double barStartPpq, int num, int den)
    {
        if (num < 1 || den < 1 || barStartPpq < -1.0e-6) return false;
        const auto& g = atPpq (barStartPpq);
        const int bar = g.bar + (int) std::llround ((barStartPpq - g.ppq) / barLen (g));
        if (g.num == num && g.den == den) return false;
        auto it = std::find_if (ev.begin(), ev.end(), [bar] (const MeterEvent& e) { return e.bar == bar; });
        if (it != ev.end()) { it->num = num; it->den = den; it->ppq = barStartPpq; }
        else
        {
            ev.push_back ({ bar, barStartPpq, num, den });
            std::sort (ev.begin(), ev.end(), [] (const MeterEvent& a, const MeterEvent& b) { return a.ppq < b.ppq; });
        }
        for (size_t i = 1; i < ev.size(); ++i)   // later changes keep their place in time; recount their bars
            ev[i].bar = ev[i - 1].bar + (int) std::llround ((ev[i].ppq - ev[i - 1].ppq) / barLen (ev[i - 1]));
        return true;
    }
};

//==============================================================================
// Labels: what a stretch of a take was. Renameable and recolourable; their jobs stay fixed.
enum Label { Got, Best, Alt, Maybe, Redo, Fix, Idea, NotYet, NumLabels };
struct LabelStyle { juce::String name; juce::uint32 colour; };
inline std::array<LabelStyle, NumLabels> defaultLabels()
{
    // muted heritage paint colours: sage, ochre, dusty blue, terracotta, brick, plum, smoky teal, mole grey
    return { { { "GOT IT", 0xff6f8763 }, { "BEST", 0xffb89443 }, { "ALT", 0xff52708a }, { "MAYBE", 0xffbf8150 },
               { "REDO", 0xff9c4a3f }, { "FIX", 0xff6e4b63 }, { "IDEA", 0xff4c7a73 }, { "NOT YET", 0xff8f8a80 } } };
}
// which label wins on the song strip when several takes cover the same beat (best first)
inline int labelRank (int l)
{
    static const int r[NumLabels] { 1, 0, 2, 3, 6, 5, 4, 99 };
    return l >= 0 && l < NumLabels ? r[l] : 99;
}

enum Rating { RNone, RGood, RMaybe, RNo, RDud, NumRatings };
inline const char* ratingName (int r) { static const char* n[] { "", "GOOD", "MAYBE", "NO", "DUD" }; return n[juce::jlimit (0, 4, r)]; }

//==============================================================================
// Magnet words, in sets for different instruments. Each word has a kind, which sets its colour.
enum MagnetKind { KProblem, KLove, KBest, KOption, KFix, KIdea, KPerf, KNote, NumKinds };
inline juce::uint32 kindColour (int k)
{
    static const juce::uint32 c[NumKinds] { 0xff9c4a3f, 0xff6f8763, 0xffb89443, 0xff52708a, 0xff6e4b63, 0xff4c7a73, 0xffbf8150, 0xff6e665c };
    return c[juce::jlimit (0, NumKinds - 1, k)];
}
struct Word { const char* text; int kind; };
enum MagnetSet { SetVocal, SetGuitar, SetBass, SetDrums, SetKeys, SetGeneral, NumSets };
inline const char* setName (int s) { static const char* n[] { "VOCAL", "GUITAR", "BASS", "DRUMS", "KEYS", "GENERAL" }; return n[juce::jlimit (0, NumSets - 1, s)]; }
inline const std::vector<Word>& magnetWords (int set)
{
    static const std::vector<Word> sets[NumSets] {
        { { "PITCH", KProblem }, { "SHARP", KProblem }, { "FLAT", KProblem }, { "TIMING", KProblem }, { "RUSHED", KProblem }, { "LATE", KProblem },
          { "LYRIC WRONG", KProblem }, { "KEEPER", KLove }, { "LOVE IT", KLove }, { "GOOSEBUMPS", KLove }, { "BEST", KBest },
          { "ALT LYRIC", KOption }, { "AD-LIB", KOption }, { "ALT TAKE", KOption }, { "DOUBLE IT", KOption }, { "COMP FROM HERE", KOption },
          { "BREATH", KFix }, { "PLOSIVE", KFix }, { "SIBILANCE", KFix }, { "CLICK", KFix }, { "NOISE", KFix }, { "TUNE IT", KFix },
          { "HARMONY?", KIdea }, { "TRY SOFTER", KIdea }, { "MORE ENERGY", KIdea }, { "DICTION", KPerf }, { "VIBRATO", KPerf }, { "CRACK", KPerf } },
        { { "TUNING", KProblem }, { "TIMING", KProblem }, { "RUSHED", KProblem }, { "LATE", KProblem }, { "BUZZ", KProblem },
          { "KEEPER", KLove }, { "LOVE IT", KLove }, { "NICE BEND", KLove }, { "BEST", KBest },
          { "ALT PART", KOption }, { "DOUBLE IT", KOption }, { "TONE SWAP", KOption }, { "COMP FROM HERE", KOption },
          { "STRING NOISE", KFix }, { "FRET NOISE", KFix }, { "HUM", KFix }, { "CLICK", KFix },
          { "TRY CLEANER", KIdea }, { "MORE ATTITUDE", KIdea }, { "DYNAMICS", KPerf }, { "MUTING", KPerf } },
        { { "TUNING", KProblem }, { "PUSHING", KProblem }, { "DRAGGING", KProblem }, { "DEAD NOTE", KProblem },
          { "KEEPER", KLove }, { "LOVE IT", KLove }, { "BEST", KBest }, { "ALT PART", KOption }, { "COMP FROM HERE", KOption },
          { "FRET NOISE", KFix }, { "STRING NOISE", KFix }, { "LEVELS", KFix },
          { "LOCK TO KICK", KIdea }, { "MORE SPACE", KIdea }, { "GHOST NOTES", KPerf }, { "SUSTAIN", KPerf } },
        { { "FLAM", KProblem }, { "RUSHING", KProblem }, { "DRAGGING", KProblem }, { "TEMPO DRIFT", KProblem },
          { "KEEPER", KLove }, { "GREAT FILL", KLove }, { "LOVE IT", KLove }, { "BEST", KBest },
          { "ALT FILL", KOption }, { "COMP FROM HERE", KOption }, { "HAT TOO LOUD", KFix }, { "STICK CLICK", KFix }, { "CYMBAL WASH", KFix },
          { "KICK WEAK", KPerf }, { "SNARE GHOSTS", KPerf }, { "MORE SPACE", KIdea }, { "BIGGER FILL", KIdea } },
        { { "TIMING", KProblem }, { "WRONG NOTE", KProblem }, { "KEEPER", KLove }, { "LOVE IT", KLove }, { "BEST", KBest },
          { "ALT PART", KOption }, { "VOICING", KOption }, { "COMP FROM HERE", KOption }, { "PEDAL NOISE", KFix }, { "CLICK", KFix },
          { "MORE SPACE", KIdea }, { "DYNAMICS", KPerf } },
        { { "TIMING", KProblem }, { "TUNING", KProblem }, { "KEEPER", KLove }, { "LOVE IT", KLove }, { "BEST", KBest },
          { "ALT", KOption }, { "COMP FROM HERE", KOption }, { "NOISE", KFix }, { "CLICK", KFix }, { "DISTORTION", KFix }, { "LEVELS", KFix },
          { "IDEA", KIdea }, { "ASK ARTIST", KIdea }, { "CHECK LATER", KPerf } },
    };
    return sets[juce::jlimit (0, NumSets - 1, set)];
}

//==============================================================================
struct Mark { double a = 0.0, b = 0.0; int label = Got; };                 // [a, b) in bars
struct Magnet { double pos = 0.0; juce::String text; int kind = KNote; float tilt = 0.0f; };
struct Take
{
    int id = 0;
    juce::String name, comment;
    int rating = RNone;
    int startBar = 0, endBar = 0;           // the bars it covers (inclusive, 0 = bar 1)
    juce::int64 created = 0;                // ms since 1970: when NEW TAKE was pressed
    std::vector<Mark> marks;
    std::vector<Magnet> magnets;
    bool slim = false;                      // shown as a thin ribbon to save room
    bool dud() const { return rating == RDud; }
};
struct Section { int startBar = 0, endBar = 0; juce::String name; };
struct LyricLine { juce::String section, text; double pos = -1.0; };   // pos < 0: not placed yet

enum Split { SplitWhole, SplitHalves, SplitBeats, SplitEighths };

struct Model
{
    std::array<LabelStyle, NumLabels> labels = defaultLabels();
    std::vector<Take> takes;
    int current = -1;                                      // index into takes
    std::vector<Section> sections;
    std::map<int, int> splits;                             // bar -> Split
    std::vector<LyricLine> lyrics;
    int magnetSet = SetVocal;
    std::array<std::vector<juce::String>, NumSets> ownWords;
    int songBars = 64;
    MeterMap meter;
    juce::String instanceId = juce::Uuid().toString();
    // how it was being looked at, kept with the song
    bool hideDuds = true, takesOpen = true, magnetsOpen = true, lyricsOpen = true, follow = true;
    bool showHere = false, newestFirst = false;
    float takeZoom = 1.0f;                        // height of the take rows   // HERE: only the takes covering where you are
    float barWidth = 40.0f;

    //--------------------------------------------------------------------------- cells
    int divisions (int bar) const
    {
        auto it = splits.find (bar);
        const int s = it == splits.end() ? SplitWhole : it->second;
        const int beats = meter.beatsInBar (bar);
        switch (s) { case SplitHalves: return 2; case SplitBeats: return beats; case SplitEighths: return beats * 2; default: return 1; }
    }

    //--------------------------------------------------------------------------- marks
    static void paint (Take& t, double a, double b, int label)
    {
        if (b < a) std::swap (a, b);
        if (b - a < 1.0e-6) return;
        std::vector<Mark> out;
        for (const auto& m : t.marks)
        {
            if (m.b <= a + 1.0e-9 || m.a >= b - 1.0e-9) { out.push_back (m); continue; }
            if (m.a < a) out.push_back ({ m.a, a, m.label });
            if (m.b > b) out.push_back ({ b, m.b, m.label });
        }
        if (label != NotYet) out.push_back ({ a, b, label });
        std::sort (out.begin(), out.end(), [] (const Mark& x, const Mark& y) { return x.a < y.a; });
        std::vector<Mark> merged;   // join touching marks of the same label
        for (const auto& m : out)
            if (! merged.empty() && merged.back().label == m.label && std::abs (merged.back().b - m.a) < 1.0e-6) merged.back().b = m.b;
            else merged.push_back (m);
        t.marks = std::move (merged);
        // the take covers whatever it has marks on
        if (label != NotYet)
        {
            t.startBar = juce::jmin (t.startBar, (int) std::floor (a + 1.0e-9));
            t.endBar = juce::jmax (t.endBar, (int) std::ceil (b - 1.0e-9) - 1);
        }
    }
    static int labelAt (const Take& t, double pos)
    {
        for (const auto& m : t.marks) if (pos >= m.a && pos < m.b) return m.label;
        return -1;
    }
    // the best anyone has at this point, and which take it's in (-1 = nothing yet)
    std::pair<int, int> bestAt (double pos) const
    {
        int bestLabel = -1, bestTake = -1;
        for (size_t i = 0; i < takes.size(); ++i)
        {
            if (takes[i].dud()) continue;
            const int l = labelAt (takes[i], pos);
            if (l >= 0 && (bestLabel < 0 || labelRank (l) < labelRank (bestLabel))) { bestLabel = l; bestTake = (int) i; }
        }
        return { bestLabel, bestTake };
    }

    //--------------------------------------------------------------------------- takes
    Take& newTake (int bar, juce::int64 now)
    {
        Take t;
        int next = 1;
        for (const auto& x : takes) next = juce::jmax (next, x.id + 1);
        t.id = next; t.name = "T" + juce::String (next);
        t.startBar = t.endBar = juce::jmax (0, bar);
        t.created = now;
        takes.push_back (t);
        current = (int) takes.size() - 1;
        return takes.back();
    }
    Take* currentTake() { return current >= 0 && current < (int) takes.size() ? &takes[(size_t) current] : nullptr; }

    // how much of [a, b) a take has as GOT IT or BEST
    static double goodCover (const Take& t, double a, double b)
    {
        double s = 0.0;
        for (const auto& m : t.marks)
            if (m.label == Got || m.label == Best) s += juce::jmax (0.0, juce::jmin (b, m.b) - juce::jmax (a, m.a));
        return s;
    }
    // the drop-in story for a take's bars: how many tries went at them, over how long, and who nailed it
    struct Tries { int count = 0; double minutes = 0.0; int nailedBy = -1; };
    Tries triesFor (int index) const
    {
        Tries r;
        if (index < 0 || index >= (int) takes.size()) return r;
        const auto& t = takes[(size_t) index];
        const double a = t.startBar, b = t.endBar + 1.0;
        juce::int64 first = t.created, last = t.created;
        double bestCover = 0.0;
        for (size_t i = 0; i < takes.size(); ++i)
        {
            const auto& o = takes[i];
            const double oa = o.startBar, ob = o.endBar + 1.0;
            const double overlap = juce::jmin (b, ob) - juce::jmax (a, oa);
            if (overlap <= 0.0 || overlap < 0.5 * juce::jmax (b - a, ob - oa)) continue;   // aimed at much the same bars
            ++r.count;
            first = juce::jmin (first, o.created); last = juce::jmax (last, o.created);
            const double c = goodCover (o, a, b);
            if (! o.dud() && c > bestCover + 1.0e-9) { bestCover = c; r.nailedBy = (int) i; }
        }
        r.minutes = (double) (last - first) / 60000.0;
        return r;
    }
    int dudCount() const { int n = 0; for (const auto& t : takes) n += t.dud() ? 1 : 0; return n; }

    //--------------------------------------------------------------------------- sections
    const Section* sectionAt (int bar) const
    {
        for (const auto& s : sections) if (bar >= s.startBar && bar <= s.endBar) return &s;
        return nullptr;
    }
    void addSection (int a, int b, const juce::String& name)
    {
        if (b < a) std::swap (a, b);
        std::vector<Section> out;
        for (const auto& s : sections)   // a new section cuts into any it overlaps
        {
            if (s.endBar < a || s.startBar > b) { out.push_back (s); continue; }
            if (s.startBar < a) out.push_back ({ s.startBar, a - 1, s.name });
            if (s.endBar > b) out.push_back ({ b + 1, s.endBar, s.name });
        }
        out.push_back ({ a, b, name });
        std::sort (out.begin(), out.end(), [] (const Section& x, const Section& y) { return x.startBar < y.startBar; });
        sections = std::move (out);
    }
    // which takes gave the most of each section's best (for the overview), e.g. "T4 + T5"
    juce::String bestTakesFor (const Section& s) const
    {
        std::map<int, double> share;
        for (int bar = s.startBar; bar <= s.endBar; ++bar)
        {
            const int n = divisions (bar);
            for (int i = 0; i < n; ++i)
            {
                const auto b = bestAt (bar + (i + 0.5) / n);
                if (b.second >= 0 && (b.first == Got || b.first == Best)) share[b.second] += 1.0 / n;
            }
        }
        std::vector<std::pair<double, int>> v;
        for (auto& [t, c] : share) v.push_back ({ c, t });
        std::sort (v.rbegin(), v.rend());
        juce::StringArray names;
        for (size_t i = 0; i < v.size() && i < 3; ++i) if (v[i].first >= 0.25) names.add (takes[(size_t) v[i].second].name);
        return names.isEmpty() ? juce::String ("-") : names.joinIntoString (" + ");
    }

    //--------------------------------------------------------------------------- lyrics
    // Paste: [Headings] become section names; every other non-empty line is a lyric line.
    void importLyrics (const juce::String& text)
    {
        lyrics.clear();
        juce::String sec;
        for (auto line : juce::StringArray::fromLines (text))
        {
            line = line.trim();
            if (line.isEmpty()) continue;
            if (line.startsWithChar ('[') && line.endsWithChar (']')) { sec = line.substring (1, line.length() - 1).trim().toUpperCase(); continue; }
            lyrics.push_back ({ sec, line, -1.0 });
        }
        // a heading that matches a section already on the sheet: its lines are spread over that section's bars
        for (const auto& s : sections)
        {
            std::vector<LyricLine*> in;
            for (auto& l : lyrics) if (l.section == s.name.toUpperCase()) in.push_back (&l);
            const double len = s.endBar - s.startBar + 1.0;
            for (size_t i = 0; i < in.size(); ++i) in[i]->pos = s.startBar + len * (double) i / (double) in.size();
        }
    }
    int nextUnplacedLine() const
    {
        for (size_t i = 0; i < lyrics.size(); ++i) if (lyrics[i].pos < 0.0) return (int) i;
        return -1;
    }
    // tap-along: the next line starts here. Headings grow sections as their first lines land.
    void placeNextLine (double pos)
    {
        const int i = nextUnplacedLine();
        if (i < 0) return;
        lyrics[(size_t) i].pos = pos;
        const auto& sec = lyrics[(size_t) i].section;
        if (sec.isNotEmpty())
        {
            const int bar = (int) std::floor (pos + 1.0e-9);
            bool found = false;
            for (auto& s : sections) if (s.name.toUpperCase() == sec) { s.endBar = juce::jmax (s.endBar, bar); s.startBar = juce::jmin (s.startBar, bar); found = true; }
            if (! found) addSection (bar, bar, sec);
        }
    }
    // where a line ends: the next placed line, or a few bars on
    double lineEnd (int index) const
    {
        const double p = lyrics[(size_t) index].pos;
        double e = p + 4.0;
        for (const auto& l : lyrics) if (l.pos > p + 1.0e-6) e = juce::jmin (e, l.pos);
        return e;
    }
    // each word's stretch of the line, shared out by length
    struct WordSpan { juce::String text; double a, b; };
    std::vector<WordSpan> wordsOf (int index) const
    {
        std::vector<WordSpan> out;
        const auto& l = lyrics[(size_t) index];
        if (l.pos < 0.0) return out;
        auto words = juce::StringArray::fromTokens (l.text, " ", "\"");
        words.removeEmptyStrings();
        int total = 0;
        for (auto& w : words) total += w.length() + 1;
        const double a = l.pos, span = lineEnd (index) - a;
        int at = 0;
        for (auto& w : words)
        {
            const double wa = a + span * at / (double) juce::jmax (1, total);
            at += w.length() + 1;
            out.push_back ({ w, wa, a + span * at / (double) juce::jmax (1, total) });
        }
        return out;
    }

    //--------------------------------------------------------------------------- saving
    juce::String toJSON() const
    {
        auto* root = new juce::DynamicObject();
        juce::Array<juce::var> lab;
        for (const auto& l : labels) { auto* o = new juce::DynamicObject(); o->setProperty ("n", l.name); o->setProperty ("c", (juce::int64) l.colour); lab.add (o); }
        root->setProperty ("labels", lab);
        juce::Array<juce::var> tk;
        for (const auto& t : takes)
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("id", t.id); o->setProperty ("name", t.name); o->setProperty ("comment", t.comment);
            o->setProperty ("rating", t.rating); o->setProperty ("slim", t.slim); o->setProperty ("a", t.startBar); o->setProperty ("b", t.endBar);
            o->setProperty ("created", t.created);
            juce::Array<juce::var> ms, mg;
            for (const auto& m : t.marks) { auto* x = new juce::DynamicObject(); x->setProperty ("a", m.a); x->setProperty ("b", m.b); x->setProperty ("l", m.label); ms.add (x); }
            for (const auto& m : t.magnets) { auto* x = new juce::DynamicObject(); x->setProperty ("p", m.pos); x->setProperty ("t", m.text); x->setProperty ("k", m.kind); x->setProperty ("r", m.tilt); mg.add (x); }
            o->setProperty ("marks", ms); o->setProperty ("magnets", mg);
            tk.add (o);
        }
        root->setProperty ("takes", tk);
        root->setProperty ("current", current);
        juce::Array<juce::var> sc;
        for (const auto& s : sections) { auto* o = new juce::DynamicObject(); o->setProperty ("a", s.startBar); o->setProperty ("b", s.endBar); o->setProperty ("n", s.name); sc.add (o); }
        root->setProperty ("sections", sc);
        juce::Array<juce::var> sp;
        for (auto& [bar, s] : splits) { juce::Array<juce::var> p; p.add (bar); p.add (s); sp.add (p); }
        root->setProperty ("splits", sp);
        juce::Array<juce::var> ly;
        for (const auto& l : lyrics) { auto* o = new juce::DynamicObject(); o->setProperty ("s", l.section); o->setProperty ("t", l.text); o->setProperty ("p", l.pos); ly.add (o); }
        root->setProperty ("lyrics", ly);
        root->setProperty ("set", magnetSet);
        juce::Array<juce::var> own;
        for (const auto& w : ownWords) { juce::Array<juce::var> a; for (const auto& s : w) a.add (s); own.add (a); }
        root->setProperty ("own", own);
        juce::Array<juce::var> mt;
        for (const auto& e : meter.ev) { juce::Array<juce::var> p; p.add (e.bar); p.add (e.ppq); p.add (e.num); p.add (e.den); mt.add (p); }
        root->setProperty ("meter", mt);
        root->setProperty ("bars", songBars);
        root->setProperty ("id", instanceId);
        root->setProperty ("hideDuds", hideDuds); root->setProperty ("showHere", showHere); root->setProperty ("newestFirst", newestFirst); root->setProperty ("takeZoom", takeZoom); root->setProperty ("takesOpen", takesOpen); root->setProperty ("magnetsOpen", magnetsOpen);
        root->setProperty ("lyricsOpen", lyricsOpen); root->setProperty ("follow", follow); root->setProperty ("zoom", barWidth);
        root->setProperty ("app", "Take Notes"); root->setProperty ("version", 1);
        return juce::JSON::toString (juce::var (root), true);
    }

    bool fromJSON (const juce::String& json)
    {
        const auto v = juce::JSON::parse (json);
        if (! v.isObject() || v["app"].toString() != "Take Notes") return false;
        Model m;
        if (auto* a = v["labels"].getArray())
            for (int i = 0; i < juce::jmin ((int) NumLabels, a->size()); ++i)
                m.labels[(size_t) i] = { (*a)[i]["n"].toString(), (juce::uint32) (juce::int64) (*a)[i]["c"] };
        if (auto* a = v["takes"].getArray())
            for (const auto& o : *a)
            {
                Take t;
                t.id = o["id"]; t.name = o["name"].toString(); t.comment = o["comment"].toString(); t.rating = o["rating"]; t.slim = (bool) o["slim"];
                t.startBar = o["a"]; t.endBar = o["b"]; t.created = (juce::int64) o["created"];
                if (auto* ms = o["marks"].getArray()) for (const auto& x : *ms) t.marks.push_back ({ (double) x["a"], (double) x["b"], (int) x["l"] });
                if (auto* mg = o["magnets"].getArray()) for (const auto& x : *mg) t.magnets.push_back ({ (double) x["p"], x["t"].toString(), (int) x["k"], (float) (double) x["r"] });
                m.takes.push_back (t);
            }
        m.current = juce::jlimit (-1, (int) m.takes.size() - 1, (int) v["current"]);
        if (auto* a = v["sections"].getArray()) for (const auto& o : *a) m.sections.push_back ({ (int) o["a"], (int) o["b"], o["n"].toString() });
        if (auto* a = v["splits"].getArray()) for (const auto& p : *a) m.splits[(int) p[0]] = (int) p[1];
        if (auto* a = v["lyrics"].getArray()) for (const auto& o : *a) m.lyrics.push_back ({ o["s"].toString(), o["t"].toString(), (double) o["p"] });
        m.magnetSet = juce::jlimit (0, NumSets - 1, (int) v["set"]);
        if (auto* a = v["own"].getArray())
            for (int i = 0; i < juce::jmin ((int) NumSets, a->size()); ++i)
                if (auto* w = (*a)[i].getArray()) for (const auto& s : *w) m.ownWords[(size_t) i].push_back (s.toString());
        if (auto* a = v["meter"].getArray(); a != nullptr && ! a->isEmpty())
        {
            m.meter.ev.clear();
            for (const auto& p : *a) m.meter.ev.push_back ({ (int) p[0], (double) p[1], (int) p[2], (int) p[3] });
        }
        m.songBars = juce::jlimit (8, 2000, (int) v["bars"]);
        if (v["id"].toString().isNotEmpty()) m.instanceId = v["id"].toString();
        m.hideDuds = v["hideDuds"]; m.showHere = (bool) v["showHere"]; m.newestFirst = (bool) v["newestFirst"]; if (v.hasProperty ("takeZoom")) m.takeZoom = (float) (double) v["takeZoom"]; m.takesOpen = v["takesOpen"]; m.magnetsOpen = v["magnetsOpen"];
        m.lyricsOpen = v["lyricsOpen"]; m.follow = v["follow"];
        m.barWidth = juce::jlimit (12.0f, 160.0f, (float) (double) v["zoom"]);
        *this = std::move (m);
        return true;
    }

    //--------------------------------------------------------------------------- export
    juce::String asText() const
    {
        juce::String s;
        s << "TAKE NOTES\n\n";
        for (const auto& sec : sections)
            s << sec.name << "  (bars " << sec.startBar + 1 << "-" << sec.endBar + 1 << ")  best: " << bestTakesFor (sec) << "\n";
        s << "\nTAKES\n";
        for (const auto& t : takes)
        {
            s << t.name << "  " << ratingName (t.rating) << "  bars " << t.startBar + 1 << "-" << t.endBar + 1;
            if (t.comment.isNotEmpty()) s << "  \"" << t.comment << "\"";
            s << "\n";
            for (const auto& m : t.marks)
                s << "    " << labels[(size_t) juce::jlimit (0, NumLabels - 1, m.label)].name << "  " << barText (m.a) << " - " << barText (m.b) << "\n";
            for (const auto& g : t.magnets) s << "    * " << g.text << " at " << barText (g.pos) << "\n";
        }
        return s;
    }
    juce::String barText (double pos) const
    {
        const int bar = (int) std::floor (pos + 1.0e-9);
        const int beats = meter.beatsInBar (bar);
        const double beat = (pos - bar) * beats;
        return "bar " + juce::String (bar + 1) + " beat " + juce::String (beat + 1.0, 1);
    }
};
} // namespace TN

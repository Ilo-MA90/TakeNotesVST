#include "Skin.h"
#include <functional>

namespace Skin
{
namespace
{
juce::Typeface::Ptr tfSemi, tfHeavy, tfWide, tfLogo, tfPoetry;
juce::Image signature;

// dark grey powder-coat panel, screen-printed in warm off-white
const juce::Colour panelTop (0xff5c5a56), panelBottom (0xff4e4c49), legend (0xffe6dcc6), legendDim (0xffcdc4b3);
// ink for things on the pale cards (lanes, notes, the edit list)
const juce::Colour ink (0xff2b2620), inkDim (0xff6e665c);
// the display: Logic's warm, slightly orange white on charcoal
const juce::Colour tubeFace (0xff171614), phosphor (0xfff4e4cc), paper (0xffe8e4da), emptyCard (0xffc8c4bc),
                   empty (0xff4a4744), emptyIn (0xff5a5753), well (0xff121110);   // empty bars are dark recesses in the black panel

juce::Font makeFont (juce::Typeface::Ptr t, float h)
{
    return t != nullptr ? juce::Font (juce::FontOptions (t).withHeight (h)) : juce::Font (juce::FontOptions (h));
}
juce::Font poetryFont (float h) { return makeFont (tfPoetry, h); }
float textWidth (const juce::Font& f, const juce::String& s)
{
    juce::GlyphArrangement ga; ga.addLineOfText (f, s, 0.0f, 0.0f);
    return ga.getBoundingBox (0, -1, true).getWidth();
}
float hash2 (int x, int y)
{
    juce::uint32 h = (juce::uint32) x * 374761393u + (juce::uint32) y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float) ((h ^ (h >> 16)) & 0xffffff) / 16777215.0f;
}
float valueNoise (float x, float y)
{
    const int xi = (int) std::floor (x), yi = (int) std::floor (y);
    const float fx = x - (float) xi, fy = y - (float) yi;
    const float sx = fx * fx * (3.0f - 2.0f * fx), sy = fy * fy * (3.0f - 2.0f * fy);
    const float a = hash2 (xi, yi), b = hash2 (xi + 1, yi), c = hash2 (xi, yi + 1), d = hash2 (xi + 1, yi + 1);
    return a + (b - a) * sx + (c - a) * sy + (a - b - c + d) * sx * sy;
}
float fbm (float x, float y, int oct)
{
    float s = 0.0f, amp = 0.5f, f = 1.0f;
    for (int i = 0; i < oct; ++i) { s += amp * valueNoise (x * f, y * f); amp *= 0.5f; f *= 2.0f; }
    return s / (1.0f - std::pow (0.5f, (float) oct));
}
juce::Colour labelColour (const TN::Model& m, int l) { return juce::Colour (m.labels[(size_t) juce::jlimit (0, TN::NumLabels - 1, l)].colour); }

// screen print on the black panel: off-white ink with a hair of shadow (dark ink on a pale card gets a pale lip)
void print (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, const juce::Font& f, juce::Justification j = juce::Justification::centredLeft, juce::Colour c = legend)
{
    g.setFont (f);
    const bool light = c.getPerceivedBrightness() > 0.5f;
    g.setColour (light ? juce::Colours::black.withAlpha (0.45f) : juce::Colours::white.withAlpha (0.38f));
    g.drawText (t, r.translated (0.0f, light ? -0.6f : 0.8f), j, false);
    g.setColour (c);
    g.drawText (t, r, j, false);
}

// a key: old white plastic (or coloured plastic for the label keys), pressed or not
void drawKey (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, juce::uint32 colour, bool down, bool big)
{
    const bool coloured = colour != 0;
    const auto base = coloured ? juce::Colour (colour) : juce::Colour (0xffece6d6);
    g.setColour (juce::Colours::black.withAlpha (0.3f));
    g.fillRoundedRectangle (r.expanded (1.2f).translated (0.0f, 1.2f), 5.0f);
    const auto cap = r.translated (0.0f, down ? 1.0f : 0.0f);
    juce::ColourGradient cg (base.brighter (down ? 0.0f : 0.06f), 0.0f, cap.getY(), base.darker (down ? 0.32f : 0.18f), 0.0f, cap.getBottom(), false);
    g.setGradientFill (cg);
    g.fillRoundedRectangle (cap, 4.5f);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip; clip.addRoundedRectangle (cap, 4.5f);
        g.reduceClipRegion (clip);
        const int seed = (int) (cap.getX() * 7.0f + cap.getY() * 131.0f);
        g.setColour (juce::Colour (0xff4a4134).withAlpha (coloured ? 0.16f : 0.2f));
        g.drawRoundedRectangle (cap.reduced (0.8f), 4.0f, 1.5f);
        for (int i = 0; i < 7; ++i)
        {
            g.setColour (juce::Colour (0xff3b342a).withAlpha (0.08f + 0.14f * hash2 (seed, i)));
            g.fillEllipse (cap.getX() + 3.0f + hash2 (seed, 30 + i) * (cap.getWidth() - 6.0f), cap.getY() + 2.0f + hash2 (seed, 50 + i) * (cap.getHeight() - 4.0f), 0.9f, 0.9f);
        }
    }
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (down ? 0.1f : (coloured ? 0.22f : 0.33f)), 0.0f, cap.getY(),
                                juce::Colours::white.withAlpha (0.0f), 0.0f, cap.getY() + cap.getHeight() * 0.55f, false);
    g.setGradientFill (sheen);
    g.fillRoundedRectangle (cap.reduced (1.0f), 4.0f);
    g.setColour (juce::Colour (0xff2a241c).withAlpha (0.55f));
    g.drawRoundedRectangle (cap, 4.5f, 0.7f);
    const auto f = heavyFont (big ? 11.5f : 9.0f).withExtraKerningFactor (0.06f);
    g.setFont (f);
    if (coloured)
    {
        g.setColour (juce::Colours::black.withAlpha (0.3f));
        g.drawText (text, cap.translated (0.0f, 0.8f), juce::Justification::centred, false);
        g.setColour (juce::Colour (0xfffffcf0));
    }
    else
    {
        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.drawText (text, cap.translated (0.0f, 0.8f), juce::Justification::centred, false);
        g.setColour (down ? juce::Colour (0xff1c1915) : juce::Colour (0xff3d372f));
    }
    g.drawText (text, cap, juce::Justification::centred, false);
}

void hatch (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (r.toNearestInt());
    g.setColour (c);
    for (float x = r.getX() - r.getHeight(); x < r.getRight(); x += 6.0f)
        g.drawLine (x, r.getBottom(), x + r.getHeight(), r.getY(), 0.8f);
}
} // namespace

void setTypefaces (juce::Typeface::Ptr labelSemi, juce::Typeface::Ptr labelHeavy, juce::Typeface::Ptr wide, juce::Typeface::Ptr logo)
{
    tfSemi = labelSemi; tfHeavy = labelHeavy; tfWide = wide; tfLogo = logo;
}
void setSignature (const juce::Image& img) { signature = img; }
void setPoetryTypeface (juce::Typeface::Ptr t) { tfPoetry = t; }
juce::Font heavyFont (float h) { return makeFont (tfHeavy, h); }
juce::Font semiFont (float h)  { return makeFont (tfSemi, h); }
juce::Font wideFont (float h)  { return makeFont (tfWide, h); }

//==============================================================================
void paintTextures (juce::Image& img, float scale, float H)
{
    juce::Image::BitmapData data (img, juce::Image::BitmapData::writeOnly);
    const juce::Colour walnutDark (0xff2a150a), walnutMid (0xff5c3119), walnutLight (0xff8c5532);
    for (int py = 0; py < img.getHeight(); ++py)
    {
        const float y = (float) py / scale;
        for (int px = 0; px < img.getWidth(); ++px)
        {
            const float x = (float) px / scale;
            juce::Colour c;
            if (x < 24.0f || x > W - 24.0f)
            {
                // walnut cheeks: long grain, pores, a varnish sheen, rounded edges
                const float u = x < 24.0f ? x : W - x, seed = x < 24.0f ? 0.0f : 57.0f;
                const float flow = fbm ((x + seed) * 0.045f, y * 0.0035f, 4) * 7.0f + 0.8f * std::sin (y * 0.009f + seed);
                const float grain = 0.5f + 0.5f * std::sin (((x + seed) * 0.55f + flow) * 2.4f);
                const float t = 0.25f + 0.45f * fbm ((x + seed) * 0.02f, y * 0.012f, 3) + 0.3f * std::pow (grain, 3.0f);
                c = t < 0.5f ? walnutDark.interpolatedWith (walnutMid, t * 2.0f) : walnutMid.interpolatedWith (walnutLight, (t - 0.5f) * 2.0f);
                if (hash2 ((int) ((x + seed) * 3.0f), (int) (y * 0.6f)) > 0.975f) c = c.darker (0.35f);
                c = c.brighter (0.13f * std::exp (-std::pow ((u - 9.0f) / 4.0f, 2.0f)));
                const float edge = juce::jmin (u, 24.0f - u);
                if (edge < 3.0f) c = c.darker ((3.0f - edge) * 0.2f);
            }
            else
            {
                // dark grey powder-coat: a fine tooth, faint mottling, a soft vignette
                float lum = 1.0f + (hash2 (px, py) - 0.5f) * 0.09f + (valueNoise (x * 0.35f, y * 0.35f) - 0.5f) * 0.06f
                          + (fbm (x * 0.006f, y * 0.01f, 3) - 0.5f) * 0.1f;
                const float vx = (x - W * 0.5f) / (W * 0.5f), vy = (y - H * 0.5f) / (H * 0.5f);
                lum *= 1.0f - 0.07f * (vx * vx * 0.5f + vy * vy);
                c = panelTop.interpolatedWith (panelBottom, y / H).withMultipliedBrightness (lum);
            }
            data.setPixelColour (px, py, c);
        }
    }
}

juce::Rectangle<float> magnetSize (const juce::String& text, float fontH)
{
    return { 0.0f, 0.0f, textWidth (poetryFont (fontH * 1.45f), text.toLowerCase()) + fontH * 1.1f, fontH * 2.05f };
}

void drawMagnet (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, juce::uint32 colour, float tilt, float fontH)
{
    // a magnetic-poetry tile: thin white card, black book type, a coloured edge saying what kind of note it is
    juce::Graphics::ScopedSaveState ss (g);
    g.addTransform (juce::AffineTransform::rotation (juce::degreesToRadians (tilt), r.getCentreX(), r.getCentreY()));
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.fillRect (r.translated (0.9f, 1.6f));
    g.setColour (juce::Colours::black.withAlpha (0.12f));
    g.fillRect (r.expanded (0.6f).translated (0.4f, 2.4f));
    juce::ColourGradient card (juce::Colour (0xfffbf9f3), 0.0f, r.getY(), juce::Colour (0xffeae6dc), 0.0f, r.getBottom(), false);
    g.setGradientFill (card);
    g.fillRect (r);
    g.setColour (juce::Colour (colour));
    g.fillRect (r.withTop (r.getBottom() - juce::jmax (1.6f, r.getHeight() * 0.11f)));
    g.setColour (juce::Colour (0x33000000));
    g.drawRect (r, 0.5f);
    g.setFont (poetryFont (fontH * 1.45f));
    g.setColour (juce::Colour (0xff141210));
    g.drawText (text.toLowerCase(), r.translated (0.0f, -r.getHeight() * 0.04f), juce::Justification::centred, false);
}

//==============================================================================
Layout layout (const TN::Model& m, const View& v)
{
    Layout L;
    const bool ov = v.overview;
    L.barW = m.barWidth * (ov ? 1.0f : 1.0f);
    L.firstBar = v.firstBar;
    L.x0 = 104.0f;
    const float commentW = 330.0f;
    L.x1 = W - 36.0f - commentW - 28.0f;   // room on the right for the takes scroll bar

    // header keys, right to left
    {
        float x = W - 40.0f;
        auto add = [&] (int id, const juce::String& t, float w, bool lit)
        {
            x -= w; L.buttons.push_back ({ id, { x, 26.0f, w, 26.0f }, t, 0, lit, false }); x -= 8.0f;
        };
        add (BOverview, ov ? "COMPACT" : "OVERVIEW", 92.0f, ov);
        add (BMenu, "MENU", 64.0f, false);
        add (BLyrics, "LYRICS", 70.0f, m.lyricsOpen && ! m.lyrics.empty());
        add (BFollow, "FOLLOW", 70.0f, m.follow);
        add (BZoomIn, "ZOOM +", 64.0f, false);
        add (BZoomOut, "ZOOM -", 64.0f, false);
        add (BUndo, "UNDO", 60.0f, false);
    }
    L.readout = { 360.0f, 16.0f, 300.0f, 46.0f };

    float y = 90.0f;
    L.sectionRow = { L.x0, y, L.x1 - L.x0, 16.0f }; y += 18.0f;
    const float stripH = ov ? 52.0f : 40.0f;
    L.strip = { L.x0, y, L.x1 - L.x0, stripH };
    L.info = { L.x1 + 14.0f, y - 18.0f, commentW, stripH + 34.0f };
    y += stripH + 2.0f;
    L.barNums = { L.x0, y, L.x1 - L.x0, 12.0f }; y += 14.0f;
    // split keys sit in the info box
    {
        const char* names[] { "WHOLE", "HALVES", "BEATS", "8THS" };
        float x = L.info.getX() + 80.0f;
        for (int i = 0; i < 4; ++i) { L.buttons.push_back ({ BSplit0 + i, { x, L.info.getBottom() - 22.0f, 58.0f, 20.0f }, names[i], 0, false, false }); x += 62.0f; }
    }
    if (m.lyricsOpen && ! m.lyrics.empty()) { L.lyricLane = { L.x0, y + 2.0f, L.x1 - L.x0, ov ? 26.0f : 22.0f }; y += (ov ? 26.0f : 22.0f) + 6.0f; }
    y += 6.0f;
    L.legend = {};
    L.takesHead = { 44.0f, y, W - 80.0f, 16.0f };
    L.buttons.push_back ({ BTakesFold, { 44.0f, y - 2.0f, 54.0f, 18.0f }, m.takesOpen ? "FOLD" : "OPEN", 0, false, false });
    if (m.takesOpen && ! m.takes.empty())
    {
        // how much of each take to show: all open, all slim but the current one, duds hidden or not
        bool anySlim = false, anyOpen = false;
        for (size_t i = 0; i < m.takes.size(); ++i) if (! m.takes[i].dud()) { if (m.takes[i].slim) anySlim = true; else if ((int) i != m.current) anyOpen = true; }
        float bx = L.x0;
        auto key = [&] (int id, const juce::String& t, float w, bool lit, float gapAfter = 6.0f)
        { L.buttons.push_back ({ id, { bx, y - 2.0f, w, 18.0f }, t, 0, lit, false }); bx += w + gapAfter; };
        key (BShowAll, "ALL", 46.0f, ! m.showHere, 2.0f);
        key (BShowHere, "HERE", 54.0f, m.showHere, 16.0f);
        key (BOpenAll, "OPEN ALL", 82.0f, ! anySlim);
        key (BSlimAll, "JUST CURRENT", 112.0f, anySlim && ! anyOpen, 16.0f);
        key (BHideDuds, "HIDE DUDS", 86.0f, m.hideDuds);
        key (BNewestFirst, "NEWEST FIRST", 110.0f, m.newestFirst);
        // the takes window's own zoom: row height
        L.buttons.push_back ({ BTakeZoomOut, { L.x1 - 60.0f, y - 2.0f, 28.0f, 18.0f }, "-", 0, false, false });
        L.buttons.push_back ({ BTakeZoomIn,  { L.x1 - 28.0f, y - 2.0f, 28.0f, 18.0f }, "+", 0, false, false });
    }
    y += 22.0f;

    // take rows (duds thin, hidden if asked)
    // HERE: the bars you've selected, or the section the playhead's in (or a few bars round it)
    int hereA = 0, hereB = 1 << 20;
    if (m.showHere)
    {
        if (v.selB > v.selA) { hereA = (int) std::floor (v.selA); hereB = (int) std::ceil (v.selB) - 1; L.hereText = "BARS " + juce::String (hereA + 1) + "-" + juce::String (hereB + 1); }
        else
        {
            const int bar = (int) std::floor (juce::jmax (0.0, v.pos));
            if (const auto* sct = m.sectionAt (bar)) { hereA = sct->startBar; hereB = sct->endBar; L.hereText = sct->name.toUpperCase(); }
            else { hereA = juce::jmax (0, bar - 2); hereB = bar + 2; L.hereText = "BARS " + juce::String (hereA + 1) + "-" + juce::String (hereB + 1); }
        }
    }
    std::vector<int> rowsAll;
    for (size_t i = 0; i < m.takes.size(); ++i)
    {
        const auto& t = m.takes[i];
        if (m.hideDuds && t.dud()) continue;
        if (m.showHere && (int) i != m.current && (t.endBar < hereA || t.startBar > hereB)) continue;
        rowsAll.push_back ((int) i);
    }
    if (m.newestFirst) std::reverse (rowsAll.begin(), rowsAll.end());
    L.totalRows = (int) rowsAll.size();
    // the takes are their own scrolling, zooming window: rows scroll by the pixel, and the zoom sets their height
    const float z = juce::jlimit (0.4f, 3.0f, m.takeZoom);
    const float laneH = (ov ? 32.0f : 26.0f) * z, gap = juce::jmax (3.0f, (ov ? 14.0f : 12.0f) * z);
    const float slimH = juce::jlimit (3.0f, 24.0f, 6.0f * z), slimGap = juce::jmax (1.5f, 3.0f * z);
    const float areaH = L.totalRows == 0 ? 40.0f : (ov ? 640.0f : 210.0f);
    if (m.takesOpen)
    {
        L.takesArea = { 34.0f, y, W - 68.0f, areaH + 6.0f };
        L.takesView = { 34.0f, y + 1.0f, W - 68.0f, areaH + 4.0f };   // rows are clipped to this
        // total height first, so the scroll can be clamped
        float content = 6.0f;
        for (int k = 0; k < L.totalRows; ++k)
        {
            const auto& t = m.takes[(size_t) rowsAll[(size_t) k]];
            const bool slim = t.dud() || (t.slim && rowsAll[(size_t) k] != m.current);
            content += slim ? slimH + slimGap : laneH + gap;
        }
        L.contentH = content;
        L.maxScroll = juce::jmax (0.0f, content - areaH);
        L.scroll = juce::jlimit (0.0f, L.maxScroll, v.takesScroll);
        float ty = y + 6.0f + 12.0f - L.scroll;   // 12: room for the first row's bracket and magnets
        for (int k = 0; k < L.totalRows; ++k)
        {
            const auto& t = m.takes[(size_t) rowsAll[(size_t) k]];
            const bool slim = t.dud() || (t.slim && rowsAll[(size_t) k] != m.current);
            const float h = slim ? slimH : laneH;
            const float step = h + (slim ? slimGap : gap);
            if (ty + h > y - 4.0f && ty < y + areaH + 4.0f)
            {
                Row r;
                r.take = rowsAll[(size_t) k]; r.h = h; r.slim = slim;
                r.lane = { L.x0, ty, L.x1 - L.x0, h };
                const float ds = juce::jmin (slim ? 7.0f : 12.0f, juce::jmax (5.0f, h + 2.0f));
                r.dot = { 50.0f - ds * 0.5f, ty + h * 0.5f - ds * 0.5f, ds, ds };
                r.name = { 60.0f, ty, 26.0f, h };
                r.fold = slim || h < 16.0f ? juce::Rectangle<float> (84.0f, ty + h * 0.5f - 4.5f, 16.0f, 9.0f) : juce::Rectangle<float> (84.0f, ty + h * 0.5f - 8.0f, 16.0f, 16.0f);
                r.comment = { L.x1 + 14.0f, ty, commentW, h };
                L.rows.push_back (r);
            }
            ty += step;
        }
        L.visibleRows = (int) L.rows.size();
        if (L.maxScroll > 0.0f)
        {
            L.scrollTrack = { W - 47.0f, y + 4.0f, 8.0f, areaH - 2.0f };
            const float f0 = L.scroll / content, f1 = (L.scroll + areaH) / content;
            L.scrollThumb = L.scrollTrack.withY (L.scrollTrack.getY() + L.scrollTrack.getHeight() * f0).withHeight (juce::jmax (14.0f, L.scrollTrack.getHeight() * (f1 - f0)));
        }
        y += areaH + 12.0f;
    }
    if (ov)
    {
        L.bestRow = { L.x0, y + 16.0f, L.x1 - L.x0, 28.0f };
        y += 54.0f;
        L.editList = { 44.0f, y + 16.0f, W - 88.0f, 160.0f };
        y += 186.0f;
    }

    // the magnet board
    {
        const float top = y + 4.0f;
        L.buttons.push_back ({ BMagnetsFold, { 44.0f, top + 4.0f, 54.0f, 18.0f }, m.magnetsOpen ? "FOLD" : "OPEN", 0, false, false });
        float bx = 168.0f;
        for (int s = 0; s < TN::NumSets; ++s)
        {
            const float w = textWidth (heavyFont (9.0f), TN::setName (s)) + 22.0f;
            L.buttons.push_back ({ BSet0 + s, { bx, top + 4.0f, w, 18.0f }, TN::setName (s), 0, m.magnetSet == s, false });
            bx += w + 6.0f;
        }
        float boardBottom = top + 28.0f;
        if (m.magnetsOpen)
        {
            float mx = 56.0f, my = top + 34.0f;
            const float fh = 10.0f, maxX = W - 56.0f;
            auto place = [&] (const juce::String& t, int kind, bool own)
            {
                auto r = magnetSize (t, fh);
                if (mx + r.getWidth() > maxX) { mx = 56.0f; my += 30.0f; }
                const float tilt = (hash2 (t.hashCode(), 7) - 0.5f) * 6.0f;
                L.magnets.push_back ({ t, kind, r.withPosition (mx, my), own, tilt });
                mx += r.getWidth() + 9.0f;
            };
            for (const auto& w : TN::magnetWords (m.magnetSet)) place (w.text, w.kind, false);
            for (const auto& w : m.ownWords[(size_t) m.magnetSet]) place (w, TN::KNote, true);
            auto r = magnetSize ("+ YOUR OWN", fh);
            if (mx + r.getWidth() > maxX) { mx = 56.0f; my += 30.0f; }
            L.buttons.push_back ({ BOwnWord, r.withPosition (mx, my), "+ YOUR OWN", 0, false, false });
            boardBottom = my + 30.0f;
        }
        L.board = { 34.0f, top, W - 68.0f, boardBottom - top + 4.0f };
        y = boardBottom + 10.0f;
    }

    // the big keys along the bottom, in three groups with their captions above
    {
        L.bottom = { 34.0f, y, W - 68.0f, 62.0f };
        float x = 44.0f;
        const float by = y + 18.0f, bh = 36.0f;
        L.buttons.push_back ({ BNewTake, { x, by, 112.0f, bh }, "+ NEW TAKE", 0, false, true }); x += 118.0f;
        L.buttons.push_back ({ BDud, { x, by, 66.0f, bh }, "DUD", 0xff8a857c, false, true }); x += 84.0f;
        L.reactsX = x;
        L.buttons.push_back ({ BGreat, { x, by, 88.0f, bh }, "GREAT!", m.labels[TN::Got].colour, v.flashLabel == 100, true }); x += 94.0f;
        L.buttons.push_back ({ BPartly, { x, by, 150.0f, bh }, "PARTIALLY GREAT", m.labels[TN::Maybe].colour, v.flashLabel == 101, true }); x += 156.0f;
        L.buttons.push_back ({ BNo, { x, by, 70.0f, bh }, "NO!", m.labels[TN::Redo].colour, v.flashLabel == 102, true }); x += 88.0f;
        L.labelsX = x;
        for (int l = 0; l < TN::NumLabels; ++l)
        {
            const auto& ls = m.labels[(size_t) l];
            const juce::String t = l == TN::NotYet ? juce::String ("CLEAR") : ls.name;
            L.buttons.push_back ({ BLabel0 + l, { x, by, 84.0f, bh }, t, l == TN::NotYet ? 0xffb8b2a6 : ls.colour, v.flashLabel == l, false });
            x += 89.0f;
        }
        if (m.nextUnplacedLine() >= 0)
            L.buttons.push_back ({ BNextLine, { x + 10.0f, by, 100.0f, bh }, "NEXT LINE", 0, false, true });
        y += 70.0f;
    }
    L.H = y + 6.0f;
    return L;
}

//==============================================================================
namespace
{
void drawReadout (juce::Graphics& g, const TN::Model& m, const View& v, juce::Rectangle<float> r)
{
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r.expanded (3.0f).translated (0.0f, 1.0f), 9.0f);
    g.setColour (juce::Colour (0xff050706));
    g.fillRoundedRectangle (r.expanded (2.0f), 8.0f);
    g.setColour (tubeFace);
    g.fillRoundedRectangle (r, 7.0f);
    juce::ColourGradient glass (juce::Colours::white.withAlpha (0.07f), 0.0f, r.getY(), juce::Colours::transparentWhite, 0.0f, r.getCentreY(), false);
    g.setGradientFill (glass);
    g.fillRoundedRectangle (r.reduced (2.0f), 6.0f);
    const int bar = (int) std::floor (v.pos + 1.0e-9);
    const int beats = m.meter.beatsInBar (juce::jmax (0, bar));
    const int beat = juce::jlimit (1, beats, (int) std::floor ((v.pos - bar) * beats + 1.0e-6) + 1);
    auto t = r.reduced (12.0f, 6.0f);
    g.setColour (phosphor);
    g.setFont (heavyFont (17.0f).withExtraKerningFactor (0.04f));
    const juce::String big = v.hasHost ? "BAR " + juce::String (juce::jmax (1, bar + 1)) + "  BEAT " + juce::String (beat)
                           : juce::String (v.everRun ? "NO POSITION FROM LOGIC" : "SELECT OR ARM THIS TRACK");
    g.drawText (big, t.removeFromTop (20.0f), juce::Justification::centredLeft, false);
    g.setColour (phosphor.withAlpha (0.7f));
    g.setFont (heavyFont (9.0f).withExtraKerningFactor (0.12f));
    juce::String small = juce::String (v.num) + "/" + juce::String (v.den) + "    " + juce::String (v.bpm, 1) + " BPM    ";
    small << (v.recording ? "RECORDING" : v.playing ? "PLAYING" : "STOPPED");
    if (v.sidechain) small << "    HEARING THE SIDECHAIN";
    if (! v.everRun)       small = "LOGIC SKIPS EMPTY, UNSELECTED TRACKS";
    else if (v.resting)    small = "LOGIC'S RESTING THIS TRACK: SELECT IT TO FOLLOW";
    g.drawText (small, t.removeFromTop (14.0f), juce::Justification::centredLeft, false);
    if (v.recording)
    {
        g.setColour (juce::Colour (0xffe04a3a));
        g.fillEllipse (r.getRight() - 20.0f, r.getY() + 9.0f, 8.0f, 8.0f);
    }
}

void drawBarCells (juce::Graphics& g, const TN::Model& m, const Layout& L, juce::Rectangle<float> lane, int firstBar, int lastBar,
                   std::function<juce::Colour (double mid, bool& inRange)> colourAt, float radius)
{
    for (int bar = firstBar; bar <= lastBar; ++bar)
    {
        const int n = m.divisions (bar);
        const float bx = L.xOf (bar), bw = L.barW;
        for (int i = 0; i < n; ++i)
        {
            const float cx = bx + bw * (float) i / (float) n, cw = bw / (float) n;
            auto cell = juce::Rectangle<float> (cx, lane.getY(), cw, lane.getHeight()).reduced (n > 1 ? 0.6f : 1.4f, 0.0f);
            if (i == 0) cell.removeFromLeft (n > 1 ? 0.8f : 0.0f);
            if (i == n - 1) cell.removeFromRight (n > 1 ? 0.8f : 0.0f);
            bool inRange = true;
            const auto c = colourAt (bar + (i + 0.5) / n, inRange);
            g.setColour (c);
            g.fillRoundedRectangle (cell, n > 1 ? juce::jmin (radius, 1.5f) : radius);
            if (! inRange) hatch (g, cell, juce::Colour (0xff615e5a));
        }
    }
}
} // namespace

void draw (juce::Graphics& g, const TN::Model& m, const View& v, const Layout& L)
{
    // ---- header
    g.setFont (wideFont (30.0f));
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawText ("TAKE NOTES", juce::Rectangle<float> (44.0f, 13.2f, 300.0f, 38.0f), juce::Justification::centredLeft, false);
    g.setColour (legend);
    g.drawText ("TAKE NOTES", juce::Rectangle<float> (44.0f, 14.0f, 300.0f, 38.0f), juce::Justification::centredLeft, false);
    const float titleW = textWidth (wideFont (30.0f), "TAKE NOTES");
    print (g, "BAR BY BAR TRACK SHEET", { 46.0f, 52.0f, titleW, 12.0f }, heavyFont (8.0f).withExtraKerningFactor (0.31f));
    if (signature.isValid())
    {
        const float sh = 30.0f, sw = sh * (float) signature.getWidth() / (float) signature.getHeight();
        g.setColour (legend.withAlpha (0.85f));
        g.drawImage (signature, juce::Rectangle<float> (44.0f + titleW + 18.0f, 20.0f, sw, sh), juce::RectanglePlacement::stretchToFit, true);
    }
    drawReadout (g, m, v, L.readout);

    // ---- the work area: a lighter raised plate (song, lyrics, takes, notes) standing off the darker panel
    {
        float bottom = L.takesArea.getBottom() + 6.0f;
        if (! L.editList.isEmpty()) bottom = L.editList.getBottom() + 12.0f;
        const juce::Rectangle<float> plate (34.0f, L.sectionRow.getY() - 16.0f, W - 68.0f, bottom - (L.sectionRow.getY() - 16.0f));
        g.setColour (juce::Colours::black.withAlpha (0.22f)); g.fillRoundedRectangle (plate.translated (0.0f, 3.0f).expanded (1.0f), 9.0f);
        g.setColour (juce::Colours::black.withAlpha (0.18f)); g.fillRoundedRectangle (plate.translated (0.0f, 1.2f), 8.0f);
        juce::ColourGradient face (juce::Colour (0xff7a7772), 0.0f, plate.getY(), juce::Colour (0xff6c6964), 0.0f, plate.getBottom(), false);
        g.setGradientFill (face); g.fillRoundedRectangle (plate, 8.0f);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (plate.toNearestInt());
            for (int i = 0; i < 2600; ++i)   // a little powder-coat tooth
            {
                g.setColour ((hash2 (i, 77) > 0.5f ? juce::Colours::white : juce::Colours::black).withAlpha (0.035f));
                g.fillRect (plate.getX() + hash2 (i, 78) * plate.getWidth(), plate.getY() + hash2 (i, 79) * plate.getHeight(), 1.2f, 1.2f);
            }
        }
        g.setColour (juce::Colours::white.withAlpha (0.18f)); g.drawHorizontalLine ((int) plate.getY() + 1, plate.getX() + 8.0f, plate.getRight() - 8.0f);
        g.setColour (juce::Colours::black.withAlpha (0.3f)); g.drawRoundedRectangle (plate, 8.0f, 1.0f);
    }

    const int firstBar = juce::jmax (0, (int) std::floor (L.firstBar));
    const int lastBar = juce::jmin (m.songBars - 1, (int) std::ceil (L.lastBarShown()));
    juce::Graphics::ScopedSaveState clipAll (g);

    // ---- sections and the song strip
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (juce::Rectangle<float> (L.x0 - 2.0f, L.sectionRow.getY() - 2.0f, L.x1 - L.x0 + 4.0f, 400.0f).toNearestInt());
        for (const auto& s : m.sections)
        {
            const float sx = L.xOf (s.startBar), ex = L.xOf (s.endBar + 1.0);
            if (ex < L.x0 || sx > L.x1) continue;
            g.setColour (ink.withAlpha (0.55f));
            g.fillRect (sx, L.sectionRow.getY(), 1.2f, L.strip.getBottom() - L.sectionRow.getY());
            print (g, s.name, { sx + 4.0f, L.sectionRow.getY(), juce::jmax (10.0f, ex - sx - 6.0f), 14.0f }, heavyFont (9.0f).withExtraKerningFactor (0.08f));
        }
        drawBarCells (g, m, L, L.strip, firstBar, lastBar, [&] (double mid, bool& inR)
        {
            inR = true;
            const auto b = m.bestAt (mid);
            return b.first < 0 ? labelColour (m, TN::NotYet) : labelColour (m, b.first);
        }, 3.0f);
        // a little white tab on bars with magnets in any take
        for (int bar = firstBar; bar <= lastBar; ++bar)
        {
            bool any = false;
            for (const auto& t : m.takes) if (! t.dud()) for (const auto& mg : t.magnets) if ((int) std::floor (mg.pos) == bar) any = true;
            if (! any) continue;
            const float x = L.xOf (bar + 1.0) - 2.0f, y = L.strip.getY();
            juce::Path p; p.addTriangle (x - 8.0f, y, x, y, x, y + 8.0f);
            g.setColour (juce::Colour (0xfffaf5e6)); g.fillPath (p);
        }
        if (v.selTake == -1)
        {
            g.setColour (legend);
            g.drawRoundedRectangle (juce::Rectangle<float> (L.xOf (v.selA), L.strip.getY() - 2.0f, (float) ((v.selB - v.selA) * L.barW), L.strip.getHeight() + 4.0f), 3.0f, 2.0f);
        }
        // bar numbers: as many as fit
        const int every = L.barW >= 34.0f ? 1 : L.barW >= 17.0f ? 2 : L.barW >= 9.0f ? 4 : 8;
        g.setFont (semiFont (9.0f));
        for (int bar = firstBar; bar <= lastBar; ++bar)
            if (bar % every == 0)
            {
                g.setColour (legendDim);
                g.drawText (juce::String (bar + 1), juce::Rectangle<float> (L.xOf (bar) + 2.0f, L.barNums.getY(), 30.0f, 12.0f), juce::Justification::centredLeft, false);
            }
        // time signature changes, marked on the numbers line
        for (size_t i = 1; i < m.meter.ev.size(); ++i)
        {
            const auto& e = m.meter.ev[i];
            const float x = L.xOf (e.bar);
            if (x < L.x0 || x > L.x1) continue;
            g.setColour (juce::Colour (0xff8250a0));
            g.setFont (heavyFont (8.5f));
            g.drawText (juce::String (e.num) + "/" + juce::String (e.den), juce::Rectangle<float> (x + 16.0f, L.barNums.getY(), 30.0f, 12.0f), juce::Justification::centredLeft, false);
        }
    }
    print (g, "SONG", { 44.0f, L.strip.getY(), 56.0f, L.strip.getHeight() }, heavyFont (9.0f).withExtraKerningFactor (0.1f), juce::Justification::centredLeft, legendDim);

    // ---- lyrics
    if (! L.lyricLane.isEmpty())
    {
        print (g, "LYRICS", { 44.0f, L.lyricLane.getY(), 56.0f, L.lyricLane.getHeight() }, heavyFont (9.0f).withExtraKerningFactor (0.1f), juce::Justification::centredLeft, legendDim);
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (L.lyricLane.expanded (2.0f, 4.0f).toNearestInt());
        g.setColour (well);
        g.fillRoundedRectangle (L.lyricLane, 4.0f);
        const float fh = L.lyricLane.getHeight() * 0.5f;
        for (size_t i = 0; i < m.lyrics.size(); ++i)
        {
            if (m.lyrics[i].pos < 0.0) continue;
            const auto words = m.wordsOf ((int) i);
            // room to write each word in its own place? if not, colour the words and write the line across them
            bool roomy = true;
            for (const auto& w : words) if ((float) ((w.b - w.a) * L.barW) < textWidth (heavyFont (fh), w.text) * 0.8f + 4.0f) roomy = false;
            for (const auto& w : words)
            {
                const float wx = L.xOf (w.a), ww = (float) ((w.b - w.a) * L.barW);
                if (wx + ww < L.x0 || wx > L.x1) continue;
                const auto b = m.bestAt ((w.a + w.b) * 0.5);
                auto r = juce::Rectangle<float> (wx, L.lyricLane.getY() + 2.0f, ww, L.lyricLane.getHeight() - 4.0f).reduced (0.6f, 0.0f);
                if (b.first >= 0) { g.setColour (labelColour (m, b.first).withAlpha (roomy ? 0.85f : 0.6f)); g.fillRoundedRectangle (r, 3.0f); }
                if (roomy)
                {
                    g.setColour (b.first >= 0 ? juce::Colour (0xfffffcf2) : legend);
                    g.setFont (heavyFont (fh));
                    g.drawFittedText (w.text, r.toNearestInt(), juce::Justification::centred, 1, 0.6f);
                }
            }
            if (! roomy && ! words.empty())
            {
                const auto span = juce::Rectangle<float> (L.xOf (words.front().a) + 3.0f, L.lyricLane.getY(), (float) ((words.back().b - words.front().a) * L.barW) - 6.0f, L.lyricLane.getHeight());
                g.setFont (heavyFont (fh * 0.95f));
                g.setColour (juce::Colours::black.withAlpha (0.6f));
                g.drawText (m.lyrics[i].text, span.translated (0.0f, 0.8f), juce::Justification::centredLeft, true);
                g.setColour (juce::Colour (0xfffffcf2));
                g.drawText (m.lyrics[i].text, span, juce::Justification::centredLeft, true);
            }
        }
        if (v.selTake == -1 && v.selB > v.selA)
        {
            g.setColour (legend);
            g.drawRoundedRectangle (juce::Rectangle<float> (L.xOf (v.selA), L.lyricLane.getY(), (float) ((v.selB - v.selA) * L.barW), L.lyricLane.getHeight()), 3.0f, 1.6f);
        }
    }

    // ---- info box: what's under the mouse, the split keys
    {
        g.setColour (well);
        g.fillRoundedRectangle (L.info, 6.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (L.info.translated (0.0f, 1.0f), 6.0f, 1.0f);
        auto r = L.info.reduced (10.0f, 6.0f);
        const auto hint = v.hover.isNotEmpty() ? v.hover
                        : m.takes.empty() ? juce::String ("Press NEW TAKE when they start.")
                        : juce::String ("Click a bar to see where its best came from.");
        g.setColour (phosphor);
        g.setFont (semiFont (11.0f));
        g.drawFittedText (hint, r.removeFromTop (32.0f).toNearestInt(), juce::Justification::topLeft, 2);
        print (g, "SPLIT BAR", { L.info.getX() + 10.0f, L.info.getBottom() - 22.0f, 70.0f, 20.0f }, heavyFont (8.0f).withExtraKerningFactor (0.1f), juce::Justification::centredLeft, legendDim);
    }

    // ---- legend
    {
        float x = L.legend.getX();
        for (int l = 0; ! L.legend.isEmpty() && l < TN::NumLabels; ++l)
        {
            g.setColour (labelColour (m, l));
            g.fillRoundedRectangle (x, L.legend.getY(), 13.0f, 13.0f, 3.0f);
            print (g, m.labels[(size_t) l].name, { x + 18.0f, L.legend.getY(), 90.0f, 13.0f }, heavyFont (9.0f));
            x += 104.0f;
        }
    }

    // ---- takes
    {
        juce::String head = "TAKES  (" + juce::String ((int) m.takes.size()) + ")";
        if (auto* t = const_cast<TN::Model&> (m).currentTake()) head << "    CURRENT: " << t->name;
        if (m.showHere) head << "    HERE: " << L.hereText << " (" << L.totalRows << ")";
        if (m.hideDuds && m.dudCount() > 0) head << "    " << m.dudCount() << (m.dudCount() == 1 ? " DUD" : " DUDS") << " HIDDEN";
        if (m.current >= 0)
        {
            const auto tr = m.triesFor (m.current);
            const auto& t = m.takes[(size_t) m.current];
            if (tr.count > 1)
            {
                head << "    BARS " << t.startBar + 1 << "-" << t.endBar + 1 << ": " << tr.count << " TRIES, " << juce::roundToInt (tr.minutes) << " MIN";
                if (tr.nailedBy >= 0) head << ", BEST SO FAR " << m.takes[(size_t) tr.nailedBy].name;
            }
        }
        float headX = 64.0f;
        for (const auto& bt : L.buttons) if (bt.id == BNewestFirst) headX = bt.r.getRight() + 14.0f - L.takesHead.getX();
        for (const auto& bt : L.buttons) if (bt.id == BTakeZoomOut)
        {
            print (g, "HEIGHT", { bt.r.getX() - 60.0f, bt.r.getY(), 54.0f, bt.r.getHeight() }, heavyFont (8.0f).withExtraKerningFactor (0.12f), juce::Justification::centredRight, legendDim);
        }
        print (g, head, L.takesHead.withTrimmedLeft (headX).withRight (L.x1 - 130.0f), heavyFont (9.0f).withExtraKerningFactor (0.08f), juce::Justification::centredLeft, legendDim);

        if (m.takesOpen && m.takes.empty())
            print (g, "No takes yet. Press NEW TAKE as they start singing (or playing).", L.takesArea.withTrimmedLeft (70.0f).withHeight (30.0f), semiFont (12.0f), juce::Justification::centredLeft, legendDim);

        // everything below lives inside the takes window
        juce::Graphics::ScopedSaveState clipToTakes (g);
        if (! L.takesView.isEmpty()) g.reduceClipRegion (L.takesView.toNearestInt());

        for (const auto& row : L.rows)
        {
            const auto& t = m.takes[(size_t) row.take];
            const bool cur = row.take == m.current;
            if (cur)
            {
                g.setColour (ink.withAlpha (0.85f));
                g.drawRoundedRectangle (juce::Rectangle<float> (36.0f, row.lane.getY() - 5.0f, W - 72.0f, row.h + 10.0f), 6.0f, 1.8f);
            }
            static const juce::uint32 rc[] { 0xffd8d2c4, 0xff6f8763, 0xffbf8150, 0xff9c4a3f, 0xff7a756c };
            if (! (row.slim && row.h < 5.0f))   // packed tight: no dots, just the colours
            {
                g.setColour (juce::Colour (rc[juce::jlimit (0, 4, t.rating)]));
                g.fillEllipse (row.dot);
                g.setColour (legend.withAlpha (0.5f));
                g.drawEllipse (row.dot, 0.8f);
            }
            if (! (row.slim && row.h < 5.0f))   // too packed to label every one: the dot and the colours carry it
            print (g, t.name, row.name.withHeight (juce::jmax (row.h, 14.0f)).withCentre (row.name.getCentre()), heavyFont (row.slim || row.h < 16.0f ? 7.0f : 10.0f), juce::Justification::centredLeft, row.slim ? legendDim : legend);
            if (! t.dud() && ! (row.slim && row.h < 5.0f))
            {
                // the open/slim chevron: points down when open, right when slim
                const auto c = row.fold.getCentre();
                juce::Path p;
                if (row.slim) p.addTriangle (c.x - 2.0f, c.y - 3.0f, c.x - 2.0f, c.y + 3.0f, c.x + 2.8f, c.y);
                else          p.addTriangle (c.x - 4.0f, c.y - 2.5f, c.x + 4.0f, c.y - 2.5f, c.x, c.y + 3.5f);
                g.setColour (v.hoverFold == row.take ? legend : legendDim);
                g.fillPath (p);
            }

            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (juce::Rectangle<float> (L.x0 - 2.0f, row.lane.getY() - 20.0f, L.x1 - L.x0 + 4.0f, row.h + 26.0f).toNearestInt());
            if (row.slim && ! t.dud())
            {
                // slim: a thin ribbon of its colours, nothing else
                drawBarCells (g, m, L, row.lane, firstBar, lastBar, [&] (double mid, bool& inR)
                {
                    inR = true;
                    const int l = TN::Model::labelAt (t, mid);
                    return l >= 0 ? labelColour (m, l) : (mid >= t.startBar && mid < t.endBar + 1.0 ? emptyIn : empty);
                }, 1.5f);
            }
            else if (t.dud())
            {
                g.setColour (juce::Colour (0xff2e2c29));
                g.fillRoundedRectangle (row.lane, 3.0f);
                g.setColour (legendDim);
                g.fillRect (L.xOf (t.startBar), row.lane.getCentreY() - 0.6f, (float) (t.endBar - t.startBar + 1) * L.barW, 1.2f);
            }
            else
            {
                drawBarCells (g, m, L, row.lane, firstBar, lastBar, [&] (double mid, bool& inR)
                {
                    inR = mid >= t.startBar && mid < t.endBar + 1.0;
                    const int l = TN::Model::labelAt (t, mid);
                    return l >= 0 ? labelColour (m, l) : (inR ? emptyIn : empty);
                }, 2.5f);
                // the bracket over the bars it covers
                const float a = L.xOf (t.startBar), b = L.xOf (t.endBar + 1.0), by = row.lane.getY() - 3.5f;
                g.setColour (legend);
                g.fillRect (a, by, b - a, 1.8f);
                g.fillRect (a, by, 1.8f, 7.0f);
                g.fillRect (b - 1.8f, by, 1.8f, 7.0f);
                if (v.selTake == row.take && v.selB > v.selA)
                {
                    g.setColour (legend);
                    g.drawRoundedRectangle (juce::Rectangle<float> (L.xOf (v.selA), row.lane.getY() - 1.5f, (float) ((v.selB - v.selA) * L.barW), row.h + 3.0f), 3.0f, 2.0f);
                }
                if (cur)   // the phrases it has heard: a faint line under each, the one going on now a firmer one
                {
                    g.setColour (legend.withAlpha (0.35f));
                    for (const auto& ph : v.phrases)
                        g.fillRoundedRectangle (juce::Rectangle<float> (L.xOf (ph.first), row.lane.getBottom() + 1.5f, (float) ((ph.second - ph.first) * L.barW), 2.5f), 1.2f);
                    if (v.phraseNow >= 0.0 && v.pos > v.phraseNow)
                    {
                        g.setColour (legend.withAlpha (0.85f));
                        g.fillRoundedRectangle (juce::Rectangle<float> (L.xOf (v.phraseNow), row.lane.getBottom() + 1.5f, (float) ((v.pos - v.phraseNow) * L.barW), 2.5f), 1.2f);
                    }
                }
                if (cur && v.playing && v.anchor >= 0.0 && v.pos > v.anchor)   // what the next mark will paint
                {
                    g.setColour (legend.withAlpha (0.16f));
                    g.fillRect (juce::Rectangle<float> (L.xOf (v.anchor), row.lane.getY(), (float) ((v.pos - v.anchor) * L.barW), row.h));
                }
                // its magnets, stuck on top
                const float mf = laneMagnetFont (row);
                for (const auto& mg : t.magnets)
                {
                    if (mf <= 0.0f)   // too thin for words: a little white tab where it is
                    {
                        g.setColour (juce::Colour (0xfffaf5e6));
                        g.fillRect (L.xOf (mg.pos) - 1.5f, row.lane.getY() - 2.0f, 5.0f, 3.0f);
                        continue;
                    }
                    auto r = magnetSize (mg.text, mf);
                    r = r.withPosition (L.xOf (mg.pos) - 6.0f, row.lane.getY() - r.getHeight() * 0.55f);
                    drawMagnet (g, r, mg.text, TN::kindColour (mg.kind), mg.tilt, mf);
                }
            }
        }
        // comments
        for (const auto& row : L.rows)
        {
            const auto& t = m.takes[(size_t) row.take];
            if (row.slim)
            {
                print (g, (t.dud() ? "DUD" + (t.comment.isNotEmpty() ? "  -  " + t.comment : juce::String()) : t.comment), row.comment.withTrimmedLeft (8.0f).withY (row.comment.getY() - 1.0f),
                       semiFont (9.5f), juce::Justification::centredLeft, legendDim);
                continue;
            }
            g.setColour (paper);
            g.fillRoundedRectangle (row.comment, 4.0f);
            g.setColour (ink.withAlpha (0.35f));
            g.drawRoundedRectangle (row.comment, 4.0f, 0.8f);
            auto r = row.comment.reduced (8.0f, 0.0f);
            g.setColour (inkDim);
            g.setFont (heavyFont (8.0f));
            const juce::String range = t.startBar == t.endBar ? "BAR " + juce::String (t.startBar + 1) : "BARS " + juce::String (t.startBar + 1) + "-" + juce::String (t.endBar + 1);
            g.drawText (range, r.removeFromRight (74.0f), juce::Justification::centredRight, false);
            g.setFont (semiFont (11.0f));
            g.setColour (t.comment.isEmpty() ? inkDim.withAlpha (0.6f) : ink);
            g.drawText (t.comment.isEmpty() ? juce::String ("comment...") : t.comment, r, juce::Justification::centredLeft, true);
        }
        // scroll bar when there are more takes than fit: drag the thumb, or click the track to page
        if (m.takesOpen && ! L.scrollTrack.isEmpty())
        {
            g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillRoundedRectangle (L.scrollTrack, 4.0f);
            juce::ColourGradient th (juce::Colour (0xffece6d6), L.scrollThumb.getX(), 0.0f, juce::Colour (0xffc9c2b2), L.scrollThumb.getRight(), 0.0f, false);
            g.setGradientFill (th); g.fillRoundedRectangle (L.scrollThumb.reduced (0.5f), 3.5f);
        }
    }

    // ---- overview extras: best take per section, and the edit list
    if (v.overview)
    {
        print (g, "BEST TAKE PER SECTION", { 44.0f, L.bestRow.getY() - 16.0f, 300.0f, 14.0f }, heavyFont (9.0f).withExtraKerningFactor (0.08f), juce::Justification::centredLeft, legendDim);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (L.bestRow.expanded (2.0f).toNearestInt());
            for (const auto& s : m.sections)
            {
                const auto best = m.bestTakesFor (s);
                auto r = juce::Rectangle<float> (L.xOf (s.startBar), L.bestRow.getY(), (float) (s.endBar - s.startBar + 1) * L.barW, L.bestRow.getHeight()).reduced (1.0f, 0.0f);
                g.setColour (best == "-" ? emptyCard : paper);
                g.fillRoundedRectangle (r, 4.0f);
                g.setColour (ink.withAlpha (0.4f)); g.drawRoundedRectangle (r, 4.0f, 0.8f);
                g.setColour (ink); g.setFont (heavyFont (10.0f));
                g.drawFittedText (s.name + ":  " + best, r.reduced (6.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
            }
            if (m.sections.empty())
                print (g, "Make sections (drag along the line above the bars, or paste lyrics with [headings]) to see this.", L.bestRow, semiFont (11.0f), juce::Justification::centredLeft, legendDim);
        }
        print (g, "EDIT LIST", { 44.0f, L.editList.getY() - 16.0f, 300.0f, 14.0f }, heavyFont (9.0f).withExtraKerningFactor (0.08f), juce::Justification::centredLeft, legendDim);
        g.setColour (well); g.fillRoundedRectangle (L.editList, 6.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawRoundedRectangle (L.editList.translated (0.0f, 1.0f), 6.0f, 1.0f);
        struct Item { double pos; juce::String take, text; int kind; };
        std::vector<Item> items;
        for (const auto& t : m.takes) for (const auto& mg : t.magnets) items.push_back ({ mg.pos, t.name, mg.text, mg.kind });
        std::sort (items.begin(), items.end(), [] (const Item& a, const Item& b) { return a.pos < b.pos; });
        const int perCol = 9, cols = 4;
        const float cw = (L.editList.getWidth() - 20.0f) / (float) cols;
        for (size_t i = 0; i < items.size() && i < (size_t) (perCol * cols); ++i)
        {
            const auto& it = items[i];
            const float x = L.editList.getX() + 10.0f + cw * (float) (i / perCol), y = L.editList.getY() + 8.0f + 16.5f * (float) (i % perCol);
            g.setColour (juce::Colour (TN::kindColour (it.kind)));
            g.fillRoundedRectangle (x, y + 2.0f, 9.0f, 9.0f, 2.0f);
            g.setColour (phosphor); g.setFont (heavyFont (9.0f));
            const int bar = (int) std::floor (it.pos);
            const int beats = m.meter.beatsInBar (bar);
            const juce::String where = juce::String (bar + 1) + "." + juce::String ((int) std::floor ((it.pos - bar) * beats) + 1);
            g.drawText (where + "  " + it.take, juce::Rectangle<float> (x + 14.0f, y, 70.0f, 13.0f), juce::Justification::centredLeft, false);
            g.setFont (semiFont (10.5f));
            g.drawText (it.text, juce::Rectangle<float> (x + 86.0f, y, cw - 92.0f, 13.0f), juce::Justification::centredLeft, true);
        }
        if (items.empty())
            print (g, "Magnets you stick on takes collect here, in song order: your notes for the edit.", L.editList.reduced (12.0f, 8.0f).withHeight (16.0f), semiFont (11.0f), juce::Justification::centredLeft, legendDim);
        else if (items.size() > (size_t) (perCol * cols))
            print (g, "+ " + juce::String ((int) items.size() - perCol * cols) + " MORE", L.editList.reduced (12.0f, 6.0f).removeFromBottom (14.0f), heavyFont (9.0f), juce::Justification::centredRight, legendDim);
    }

    // ---- playhead over the strip and the lanes
    if (v.hasHost)
    {
        const float x = L.xOf (v.pos);
        if (x >= L.x0 && x <= L.x1)
        {
            const float top = L.strip.getY() - 7.0f;
            const float bottom = L.rows.empty() ? (L.lyricLane.isEmpty() ? L.strip.getBottom() : L.lyricLane.getBottom()) + 4.0f : juce::jmin (L.rows.back().lane.getBottom() + 4.0f, L.takesView.getBottom());
            g.setColour (phosphor);
            g.fillRect (x - 1.2f, top, 2.4f, bottom - top);
            juce::Path p; p.addTriangle (x - 6.0f, top - 6.0f, x + 6.0f, top - 6.0f, x, top + 2.0f);
            g.fillPath (p);
        }
    }

    // ---- the magnet board
    {
        const auto& b = L.board;
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillRoundedRectangle (b.translated (0.0f, 1.5f), 10.0f);
        g.setColour (juce::Colour (0xff2e2c2a));
        g.fillRoundedRectangle (b, 10.0f);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (b.toNearestInt());
            for (int i = 0; i < 160; ++i)   // brushed steel, like a fridge door
            {
                const float yy = b.getY() + hash2 (i, 900) * b.getHeight();
                g.setColour ((hash2 (i, 901) > 0.5f ? juce::Colours::white : juce::Colours::black).withAlpha (0.04f));
                g.fillRect (b.getX(), yy, b.getWidth(), 0.8f);
            }
        }
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawRoundedRectangle (b, 10.0f, 1.2f);
        print (g, "MAGNETS", { 104.0f, b.getY() + 4.0f, 70.0f, 18.0f }, heavyFont (9.0f).withExtraKerningFactor (0.12f), juce::Justification::centredLeft, legendDim);
        if (m.magnetsOpen)
        {
            const float tabsEnd = [&] { float e = 0; for (const auto& bt : L.buttons) if (bt.id >= BSet0 && bt.id <= BSetLast) e = juce::jmax (e, bt.r.getRight()); return e; }();
            print (g, "Click one to stick it on the current take, here and now. Or drag it onto any beat.", { tabsEnd + 14.0f, b.getY() + 4.0f, 520.0f, 18.0f },
                   semiFont (10.0f), juce::Justification::centredLeft, legendDim);
            for (const auto& mg : L.magnets)
                drawMagnet (g, mg.r, mg.text, TN::kindColour (mg.kind), mg.tilt, 10.0f);
        }
    }

    // ---- bottom strip: captions over the key groups
    print (g, "TAKES", { 44.0f, L.bottom.getY() + 2.0f, 160.0f, 12.0f }, heavyFont (8.0f).withExtraKerningFactor (0.14f), juce::Justification::centredLeft, legendDim);
    print (g, "LIVE REACTS: THE PHRASE THEY'RE SINGING, OR JUST SANG", { L.reactsX, L.bottom.getY() + 2.0f, 330.0f, 12.0f },
           heavyFont (8.0f).withExtraKerningFactor (0.14f), juce::Justification::centredLeft, legendDim);
    print (g, "MARK: FROM YOUR LAST PRESS TO THE PLAYHEAD, OR THE SELECTED BARS", { L.labelsX, L.bottom.getY() + 2.0f, 520.0f, 12.0f },
           heavyFont (8.0f).withExtraKerningFactor (0.14f), juce::Justification::centredLeft, legendDim);
    if (m.nextUnplacedLine() >= 0)
    {
        const int left = (int) std::count_if (m.lyrics.begin(), m.lyrics.end(), [] (const TN::LyricLine& l) { return l.pos < 0.0; });
        const auto& line = m.lyrics[(size_t) m.nextUnplacedLine()];
        float x = 0.0f; for (const auto& bt : L.buttons) if (bt.id == BNextLine) x = bt.r.getRight() + 10.0f;
        float kx = x - 10.0f; for (const auto& bt : L.buttons) if (bt.id == BNextLine) kx = bt.r.getX();
        juce::ignoreUnused (line);
        print (g, "LYRICS: " + juce::String (left) + (left == 1 ? " LINE" : " LINES") + " TO PLACE", { kx, L.bottom.getY() + 2.0f, W - 44.0f - kx, 12.0f },
               heavyFont (8.0f).withExtraKerningFactor (0.06f), juce::Justification::centredLeft, legendDim);
    }

    // ---- every key
    for (const auto& bt : L.buttons)
    {
        if (bt.id == BOwnWord)
        {
            if (m.magnetsOpen) drawMagnet (g, bt.r, bt.text, 0xff8a857c, 0.0f, 10.0f);
            continue;
        }
        drawKey (g, bt.r, bt.text, bt.colour, bt.lit || v.hoverButton == bt.id, bt.big);
        const int flashId = bt.id >= BGreat && bt.id <= BNo ? 100 + bt.id - BGreat : bt.id - BLabel0;
        if (((bt.id >= BLabel0 && bt.id <= BLabelLast) || (bt.id >= BGreat && bt.id <= BNo)) && v.flashLabel == flashId && v.flash > 0.0f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.45f * v.flash));
            g.fillRoundedRectangle (bt.r, 4.5f);
        }
    }
}
} // namespace Skin

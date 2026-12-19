#pragma once
#include <juce_graphics/juce_graphics.h>
#include "Model.h"

// Take Notes' look and layout. Everything is in design units: 1500 wide, the height depends on
// what's open. The editor scales the lot to the window.
namespace Skin
{
constexpr float W = 1500.0f;

void setTypefaces (juce::Typeface::Ptr labelSemi, juce::Typeface::Ptr labelHeavy, juce::Typeface::Ptr wide, juce::Typeface::Ptr logo);
void setSignature (const juce::Image&);
void setPoetryTypeface (juce::Typeface::Ptr);
juce::Font heavyFont (float h);
juce::Font semiFont (float h);
juce::Font wideFont (float h);

// the panel: warm grey aluminium between walnut cheeks, drawn once per size
void paintTextures (juce::Image& img, float scale, float H);

// what can be clicked
enum ButtonId
{
    BUndo, BZoomOut, BZoomIn, BFollow, BHideDuds, BLyrics, BMenu, BOverview,
    BNewTake, BDud, BGreat, BPartly, BNo, BLabel0, BLabelLast = BLabel0 + TN::NumLabels - 1, BNextLine,
    BTakesFold, BMagnetsFold, BSet0, BSetLast = BSet0 + TN::NumSets - 1, BOwnWord,
    BSplit0, BSplitLast = BSplit0 + 3,
    BOpenAll, BSlimAll, BShowAll, BShowHere, BNewestFirst, BTakeZoomOut, BTakeZoomIn
};
struct Button { int id; juce::Rectangle<float> r; juce::String text; juce::uint32 colour = 0; bool lit = false; bool big = false; };
struct Row { int take; float h; bool slim; juce::Rectangle<float> lane, dot, name, fold, comment; };
struct BoardMagnet { juce::String text; int kind; juce::Rectangle<float> r; bool own; float tilt; };

// What's going on right now (from Logic and the mouse), for drawing.
struct View
{
    bool playing = false, recording = false, overview = false, hasHost = false;
    bool everRun = false, resting = false, sidechain = false;   // has Logic ever run us; has it stopped calling for a while
    double pos = 0.0, bpm = 120.0;          // playhead, in bars
    int num = 4, den = 4;
    double firstBar = 0.0;                  // left edge of the bars
    float takesScroll = 0.0f;               // pixels scrolled in the takes window
    int selTake = -2;                       // -2 none, -1 song strip / lyrics, else take index
    double selA = 0.0, selB = 0.0;
    juce::String hover;                     // a line for the info box
    int hoverButton = -1, hoverFold = -1;
    double anchor = -1.0;                   // where the next mark starts from while playing
    int flashLabel = -1; float flash = 0.0f;
    std::vector<std::pair<double, double>> phrases;   // phrases heard lately, in bars
    double phraseNow = -1.0;                          // where the one going on now started (-1: none)
};

struct Layout
{
    float H = 600.0f;
    float x0 = 104.0f, x1 = 1000.0f, barW = 40.0f;
    double firstBar = 0.0;
    juce::Rectangle<float> scrollTrack, scrollThumb;   // the takes scroll bar (empty when everything fits)
    juce::String hereText;                              // what HERE is showing, e.g. "CHORUS 2"
    juce::Rectangle<float> readout, sectionRow, strip, barNums, lyricLane, info, legend, takesHead, takesArea, board, bottom, bestRow, editList;
    std::vector<Button> buttons;
    std::vector<Row> rows;
    std::vector<BoardMagnet> magnets;
    int visibleRows = 0, totalRows = 0;
    float contentH = 0.0f, maxScroll = 0.0f, scroll = 0.0f;
    juce::Rectangle<float> takesView;
    float reactsX = 0.0f, labelsX = 0.0f;

    float xOf (double pos) const { return x0 + (float) ((pos - firstBar) * barW); }
    double posAt (float x) const { return firstBar + (x - x0) / barW; }
    double lastBarShown() const { return firstBar + (x1 - x0) / barW; }
};

Layout layout (const TN::Model&, const View&);
void draw (juce::Graphics&, const TN::Model&, const View&, const Layout&);
void drawMagnet (juce::Graphics&, juce::Rectangle<float> r, const juce::String& text, juce::uint32 colour, float tilt, float fontH);
juce::Rectangle<float> magnetSize (const juce::String& text, float fontH);
// magnets stuck on a take row scale with the row; 0 = the row is too thin to show them as words
inline float laneMagnetFont (const Row& r) { return r.slim || r.h < 14.0f ? 0.0f : juce::jlimit (5.5f, 9.5f, r.h * 0.29f); }
} // namespace Skin

#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
juce::Typeface::Ptr font (const char* data, int size) { return juce::Typeface::createSystemTypefaceFor (data, (size_t) size); }
const juce::Colour ink (0xff2b2620);
}

//==============================================================================
Prompt::Prompt (const juce::String& t, const juce::String& text, bool multiLine, std::function<void (const juce::String&)> ok)
    : title (t), multi (multiLine), onOk (std::move (ok))
{
    editor.setMultiLine (multi, true);
    editor.setReturnKeyStartsNewLine (multi);
    editor.setFont (Skin::semiFont (multi ? 14.0f : 16.0f));
    editor.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xfff4f0e6));
    editor.setColour (juce::TextEditor::textColourId, ink);
    editor.setColour (juce::TextEditor::outlineColourId, ink.withAlpha (0.4f));
    editor.setColour (juce::TextEditor::focusedOutlineColourId, ink);
    editor.setColour (juce::CaretComponent::caretColourId, ink);
    editor.setText (text, false);
    editor.onReturnKey = [this] { if (! multi) finish (true); };
    editor.onEscapeKey = [this] { finish (false); };
    addAndMakeVisible (editor);
}
void Prompt::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.35f));
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (card.translated (0.0f, 3.0f), 10.0f);
    g.setColour (juce::Colour (0xffd8d5cd));
    g.fillRoundedRectangle (card, 10.0f);
    g.setColour (ink.withAlpha (0.5f));
    g.drawRoundedRectangle (card, 10.0f, 1.2f);
    g.setColour (ink);
    g.setFont (Skin::heavyFont (12.0f).withExtraKerningFactor (0.1f));
    g.drawText (title, card.reduced (18.0f, 12.0f).removeFromTop (18.0f), juce::Justification::centredLeft, false);
    for (auto [r, t, c] : { std::tuple<juce::Rectangle<float>, const char*, juce::uint32> { okKey, "OK", 0xff58964f }, { cancelKey, "CANCEL", 0 } })
    {
        const auto base = c ? juce::Colour (c) : juce::Colour (0xffece6d6);
        g.setColour (base); g.fillRoundedRectangle (r, 4.5f);
        g.setColour (ink.withAlpha (0.55f)); g.drawRoundedRectangle (r, 4.5f, 0.8f);
        g.setColour (c ? juce::Colours::white : ink);
        g.setFont (Skin::heavyFont (11.0f));
        g.drawText (t, r, juce::Justification::centred, false);
    }
}
void Prompt::resized()
{
    const float w = juce::jmin ((float) getWidth() - 40.0f, multi ? 760.0f : 520.0f);
    const float h = multi ? juce::jmin ((float) getHeight() - 40.0f, 460.0f) : 128.0f;
    card = juce::Rectangle<float> (w, h).withCentre (getLocalBounds().toFloat().getCentre());
    auto inner = card.reduced (18.0f, 12.0f);
    inner.removeFromTop (26.0f);
    auto keys = inner.removeFromBottom (34.0f);
    okKey = keys.removeFromRight (90.0f).reduced (0.0f, 3.0f);
    keys.removeFromRight (10.0f);
    cancelKey = keys.removeFromRight (90.0f).reduced (0.0f, 3.0f);
    inner.removeFromBottom (8.0f);
    editor.setBounds (inner.toNearestInt());
    editor.grabKeyboardFocus();
}
void Prompt::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position;
    if (okKey.contains (p)) finish (true);
    else if (cancelKey.contains (p) || ! card.contains (p)) finish (false);
}
void Prompt::finish (bool ok)
{
    const auto text = editor.getText();
    auto cb = onOk;
    auto close = onClose;
    if (ok && cb) cb (text);
    if (close) close();   // deletes this
}

//==============================================================================
TakeNotesEditor::TakeNotesEditor (TakeNotesProcessor& p)
    : AudioProcessorEditor (p), proc (p), model (p.model)
{
    Skin::setTypefaces (font (BinaryData::montserrat_semibold_ttf, BinaryData::montserrat_semibold_ttfSize),
                        font (BinaryData::montserrat_extrabold_ttf, BinaryData::montserrat_extrabold_ttfSize),
                        font (BinaryData::archivo_black_ttf, BinaryData::archivo_black_ttfSize),
                        font (BinaryData::bitter_italic_ttf, BinaryData::bitter_italic_ttfSize));
    Skin::setSignature (juce::ImageFileFormat::loadFrom (BinaryData::signature_png, (size_t) BinaryData::signature_pngSize));
    Skin::setPoetryTypeface (font (BinaryData::crimson_semibold_ttf, BinaryData::crimson_semibold_ttfSize));
    seenVersion = proc.modelVersion.load();
    setWantsKeyboardFocus (false);
    setResizable (true, false);
    if (auto* c = getConstrainer()) c->setMinimumSize (700, 260);
    {
        const juce::ScopedLock sl (proc.lock);
        lay = Skin::layout (model, view);
    }
    setSize ((int) (Skin::W * scale), (int) (lay.H * scale));
    startTimerHz (30);
}

TakeNotesEditor::~TakeNotesEditor() { stopTimer(); }

void TakeNotesEditor::relayout()
{
    if (view.selTake >= (int) model.takes.size()) view.selTake = -2;   // its take has gone (undo, delete)
    {
        const juce::ScopedLock sl (proc.lock);
        lay = Skin::layout (model, view);
    }
    const int h = (int) std::round (lay.H * scale);
    if (std::abs (h - getHeight()) > 1) setSize (getWidth(), h);   // the window grows and shrinks with what's open
    repaint();
}

void TakeNotesEditor::resized()
{
    scale = juce::jmax (0.3f, (float) getWidth() / Skin::W);
    const int h = (int) std::round (lay.H * scale);
    if (std::abs (h - getHeight()) > 1) { setSize (getWidth(), h); return; }
    if (openPrompt != nullptr) openPrompt->setBounds (getLocalBounds());
    repaint();
}

void TakeNotesEditor::paint (juce::Graphics& g)
{
    const float phys = scale * (float) g.getInternalContext().getPhysicalPixelScaleFactor();
    if (texture.isNull() || std::abs (textureH - lay.H) > 0.5f || std::abs (textureScale - phys) > 0.01f)
    {
        textureH = lay.H; textureScale = phys;
        texture = juce::Image (juce::Image::RGB, juce::jmax (1, (int) (Skin::W * phys)), juce::jmax (1, (int) (lay.H * phys)), false);
        Skin::paintTextures (texture, phys, lay.H);
    }
    g.drawImage (texture, getLocalBounds().toFloat());
    g.addTransform (juce::AffineTransform::scale (scale));
    const juce::ScopedLock sl (proc.lock);
    Skin::draw (g, model, view, lay);
    if (drag == BoardMagnet && dragMoved)   // the magnet you're carrying
    {
        auto r = Skin::magnetSize (dragText, 10.0f);
        Skin::drawMagnet (g, r.withCentre (dragPoint), dragText, TN::kindColour (dragKind), -3.0f, 10.0f);
    }
}

//==============================================================================
void TakeNotesEditor::timerCallback()
{
    auto& pos = proc.position;
    if (proc.modelVersion.load() != seenVersion) { seenVersion = proc.modelVersion.load(); undoStack.clear(); relayout(); }
    const bool wasPlaying = view.playing;
    const bool wasHost = view.hasHost, wasRun = view.everRun, wasResting = view.resting;
    view.hasHost = pos.valid.load();
    // Logic only runs plugins on a "live" track (selected, armed, monitoring) or one with audio on it
    view.everRun = pos.stamp.load() != 0;
    const bool wasSide = view.sidechain;
    view.sidechain = proc.sidechainOn.load();
    view.resting = view.everRun && juce::Time::getMillisecondCounter() - pos.stamp.load() > 1500;
    view.playing = pos.playing.load();
    view.recording = pos.recording.load();
    view.bpm = pos.bpm.load();
    view.num = pos.num.load();
    view.den = pos.den.load();
    double p = 0.0;
    {
        const juce::ScopedLock sl (proc.lock);
        double ppq = pos.ppq.load();
        if (view.playing)   // smooth between audio blocks
            ppq += juce::jlimit (0.0, 0.25, (juce::Time::getMillisecondCounter() - pos.stamp.load()) / 1000.0) * view.bpm / 60.0;
        p = juce::jmax (0.0, model.meter.posAtPpq (ppq));
        if (p > model.songBars - 2) model.songBars = (int) p + 16;   // the sheet grows as the song does
    }
    const bool moved = std::abs (p - view.pos) > 1.0e-4;
    view.pos = p;
    if (view.playing && ! wasPlaying && view.anchor > view.pos) view.anchor = -1.0;   // started again earlier: fresh start
    // keep the playhead in view
    if (model.follow && view.playing)
    {
        const double span = lay.lastBarShown() - lay.firstBar;
        if (view.pos > lay.firstBar + span * 0.85 || view.pos < lay.firstBar)
        {
            view.firstBar = juce::jmax (0.0, std::floor (view.pos - span * 0.15));
            relayout();
        }
    }
    // the phrases heard lately, for drawing and for LIVE REACTS
    {
        const juce::ScopedLock sl (proc.lock);
        auto& pf = proc.phrases;
        const int c = pf.count.load (std::memory_order_acquire);
        view.phrases.clear();
        for (int i = juce::jmax (0, c - 24); i < c; ++i)
        {
            const auto ph = pf.phrases[i % PhraseFinder::numPhrases];
            view.phrases.push_back ({ model.meter.posAtPpq (ph.a), model.meter.posAtPpq (ph.b) });
        }
        view.phraseNow = pf.inPhrase.load() && view.playing ? model.meter.posAtPpq (pf.start.load()) : -1.0;
    }
    if (view.flash > 0.0f) { view.flash = juce::jmax (0.0f, view.flash - 0.08f); if (view.flash == 0.0f) { view.flashLabel = -1; relayout(); } }
    if (moved || view.flash > 0.0f || view.playing != wasPlaying || view.hasHost != wasHost || view.everRun != wasRun || view.resting != wasResting || view.sidechain != wasSide) repaint();
}

//==============================================================================
void TakeNotesEditor::edit (std::function<void (TN::Model&)> change)
{
    {
        const juce::ScopedLock sl (proc.lock);
        undoStack.push_back (model.toJSON());
        if (undoStack.size() > 200) undoStack.erase (undoStack.begin());
        change (model);
    }
    proc.changed();
    relayout();
}

void TakeNotesEditor::undo()
{
    if (undoStack.empty()) return;
    {
        const juce::ScopedLock sl (proc.lock);
        model.fromJSON (undoStack.back());
        undoStack.pop_back();
    }
    view.selTake = -2;
    proc.changed();
    relayout();
}

double TakeNotesEditor::snapBeat (double pos, bool roundUp) const
{
    const int bar = (int) std::floor (pos + 1.0e-9);
    const int beats = model.meter.beatsInBar (juce::jmax (0, bar));
    const double b = (pos - bar) * beats;
    const double s = roundUp ? std::round (b) : std::floor (b + 1.0e-9);
    return bar + s / beats;
}
double TakeNotesEditor::cellStart (double pos) const
{
    const int bar = (int) std::floor (pos + 1.0e-9);
    const int n = model.divisions (juce::jmax (0, bar));
    return bar + std::floor ((pos - bar) * n + 1.0e-9) / n;
}
double TakeNotesEditor::cellEnd (double pos) const
{
    const int bar = (int) std::floor (pos + 1.0e-9);
    const int n = model.divisions (juce::jmax (0, bar));
    return bar + (std::floor ((pos - bar) * n + 1.0e-9) + 1.0) / n;
}

// paint the current take: while playing, from the last mark up to the playhead; stopped, the selection
void TakeNotesEditor::markWith (int label)
{
    view.flashLabel = label; view.flash = 1.0f;
    if (view.playing && view.hasHost)
    {
        if (model.current < 0) return;
        const double b = juce::jmax (snapBeat (view.pos, true), snapBeat (view.pos, false) + 1.0 / model.meter.beatsInBar ((int) view.pos));
        double a = view.anchor;
        const auto& t = model.takes[(size_t) model.current];
        if (a < 0.0 || a >= b) a = juce::jmax ((double) t.startBar, std::floor (view.pos));
        edit ([&] (TN::Model& m) { TN::Model::paint (m.takes[(size_t) m.current], a, b, label); });
        view.anchor = b;
        return;
    }
    if (view.selTake == -2 || view.selB <= view.selA) { pinnedInfo = "Select some bars first (drag across a take), or press this while it plays."; view.hover = pinnedInfo; repaint(); return; }
    const int take = view.selTake >= 0 ? view.selTake : model.current;
    if (take < 0 || take >= (int) model.takes.size()) { pinnedInfo = "Press NEW TAKE first."; view.hover = pinnedInfo; repaint(); return; }
    const double a = view.selA, b = view.selB;
    edit ([&] (TN::Model& m) { TN::Model::paint (m.takes[(size_t) take], a, b, label); });
}

// LIVE REACTS: mark the phrase they're singing (start to now) or the one they just finished
void TakeNotesEditor::react (int label, int flashId)
{
    if (! (view.playing && view.hasHost)) { markWith (label); view.flashLabel = flashId; return; }   // stopped: works on the selection
    if (model.current < 0) { pinnedInfo = "Press NEW TAKE first."; view.hover = pinnedInfo; repaint(); return; }
    double a = -1.0, b = -1.0;
    if (view.phraseNow >= 0.0 && view.pos - view.phraseNow <= 8.0) { a = view.phraseNow; b = view.pos; }   // longer: it's hearing a whole mix, not a phrase
    else if (! view.phrases.empty())
    {
        const auto last = view.phrases.back();
        if (last.second <= view.pos + 0.01 && view.pos - last.second < 2.0 && last.second - last.first <= 8.0) { a = last.first; b = last.second; }   // just finished
    }
    if (a < 0.0) { markWith (label); view.flashLabel = flashId; return; }   // nothing heard: from the last press, like the mark keys
    const int beats = model.meter.beatsInBar ((int) std::floor (a));
    a = snapBeat (a, false);
    b = juce::jmax (snapBeat (b, true), a + 1.0 / beats);
    edit ([&] (TN::Model& m) { TN::Model::paint (m.takes[(size_t) m.current], a, b, label); });
    view.anchor = juce::jmax (view.anchor, b);
    view.flashLabel = flashId; view.flash = 1.0f;
    pinnedInfo = model.labels[(size_t) label].name + ": " + model.barText (a) + " to " + model.barText (b) + " on " + model.takes[(size_t) model.current].name;
    view.hover = pinnedInfo;
}

void TakeNotesEditor::stickMagnet (const juce::String& text, int kind, int take, double pos)
{
    if (take < 0 || take >= (int) model.takes.size()) { pinnedInfo = "Press NEW TAKE first, then the magnets stick to it."; view.hover = pinnedInfo; repaint(); return; }
    const float tilt = (juce::Random::getSystemRandom().nextFloat() - 0.5f) * 8.0f;
    edit ([&] (TN::Model& m) { m.takes[(size_t) take].magnets.push_back ({ pos, text, kind, tilt }); });
}

void TakeNotesEditor::prompt (const juce::String& title, const juce::String& text, bool multi, std::function<void (const juce::String&)> onOk)
{
    openPrompt = std::make_unique<Prompt> (title, text, multi, std::move (onOk));
    openPrompt->onClose = [this] { juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<TakeNotesEditor> (this)] { if (safe) safe->openPrompt.reset(); }); };
    addAndMakeVisible (*openPrompt);
    openPrompt->setBounds (getLocalBounds());
}

//==============================================================================
const Skin::Button* TakeNotesEditor::buttonAt (juce::Point<float> p) const
{
    for (const auto& b : lay.buttons)
    {
        if (b.id == Skin::BOwnWord && ! model.magnetsOpen) continue;
        if (b.r.contains (p)) return &b;
    }
    return nullptr;
}
int TakeNotesEditor::rowAt (juce::Point<float> p) const
{
    if (! lay.takesView.contains (p)) return -1;
    for (size_t i = 0; i < lay.rows.size(); ++i)
    {
        const auto& r = lay.rows[i];
        const float above = r.slim ? 1.5f : 6.0f, below = r.slim ? 1.5f : 4.0f;
        if (p.y >= r.lane.getY() - above && p.y <= r.lane.getBottom() + below) return (int) i;
    }
    return -1;
}

juce::String TakeNotesEditor::describe (juce::Point<float> p) const
{
    if (p.x < lay.x0 || p.x > lay.x1) return {};
    const double pos = lay.posAt (p.x);
    if (pos < 0.0) return {};
    const int bar = (int) std::floor (pos);
    const int beats = model.meter.beatsInBar (bar);
    const int beat = (int) std::floor ((pos - bar) * beats) + 1;
    juce::String where = "BAR " + juce::String (bar + 1) + " BEAT " + juce::String (beat);
    if (lay.strip.expanded (0.0f, 2.0f).contains (p) || (! lay.lyricLane.isEmpty() && lay.lyricLane.contains (p)))
    {
        const auto b = model.bestAt (pos);
        if (b.first < 0) return where + ": nothing yet";
        return where + ": " + model.labels[(size_t) b.first].name + " in " + model.takes[(size_t) b.second].name;
    }
    const int r = rowAt (p);
    if (r >= 0)
    {
        const auto& t = model.takes[(size_t) lay.rows[(size_t) r].take];
        if (lay.rows[(size_t) r].slim && ! t.dud()) return t.name + " is slimmed. Click to open it.";
        const int l = TN::Model::labelAt (t, pos);
        juce::String s = t.name + "  " + where + (l >= 0 ? ": " + model.labels[(size_t) l].name : juce::String());
        for (const auto& mg : t.magnets) if (std::abs (mg.pos - pos) < 0.6) s << "   [" << mg.text << "]";
        return s;
    }
    return {};
}

//==============================================================================
void TakeNotesEditor::mouseMove (const juce::MouseEvent& e)
{
    const auto p = toDesign (e.position);
    const auto* b = buttonAt (p);
    const int hb = b != nullptr ? b->id : -1;
    auto info = describe (p);
    if (hb == Skin::BNextLine && model.nextUnplacedLine() >= 0) info = "Next line: \"" + model.lyrics[(size_t) model.nextUnplacedLine()].text + "\"";
    int hf = -1;
    for (const auto& row : lay.rows)
        if (row.fold.expanded (3.0f).contains (p) && ! model.takes[(size_t) row.take].dud())
        {
            hf = row.take;
            info = row.slim ? "Open " + model.takes[(size_t) row.take].name : "Slim " + model.takes[(size_t) row.take].name + " to a thin strip (click the strip to open it again)";
        }
    if (hb == Skin::BShowAll)  info = "Show every take";
    if (hb == Skin::BShowHere) info = "Show only the takes covering the bars you've selected, or the section the playhead's in";
    if (hb == Skin::BNewestFirst) info = model.newestFirst ? "List the takes oldest first" : "List the newest take at the top";
    if (! lay.scrollTrack.isEmpty() && lay.scrollTrack.expanded (4.0f, 0.0f).contains (p)) info = "Drag to scroll the takes, or click above or below to jump a page (or scroll over the takes)";
    if (hb == Skin::BTakeZoomOut || hb == Skin::BTakeZoomIn) info = "Take height. Or pinch on the takes, or Option + scroll over them";
    if (hb == Skin::BOpenAll)  info = "Open every take";
    if (hb == Skin::BSlimAll)  info = "Slim every take except the current one";
    if (hb == Skin::BHideDuds) info = model.hideDuds ? "Show the duds again" : "Hide the takes marked DUD";
    if (info.isEmpty()) info = pinnedInfo;
    if (hb != view.hoverButton || info != view.hover || hf != view.hoverFold) { view.hoverButton = hb; view.hover = info; view.hoverFold = hf; repaint(); }
}
void TakeNotesEditor::mouseExit (const juce::MouseEvent&) { view.hoverButton = -1; view.hover = pinnedInfo; repaint(); }

void TakeNotesEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = toDesign (e.position);
    downPoint = dragPoint = p; dragMoved = false; drag = None;
    if (! lay.scrollTrack.isEmpty() && lay.scrollTrack.expanded (4.0f, 0.0f).contains (p))
    {
        if (lay.scrollThumb.expanded (4.0f, 2.0f).contains (p)) { drag = ScrollThumb; scrollGrabY = p.y; scrollGrabFirst = lay.scroll; }
        else scrollTakesTo (lay.scroll + (p.y < lay.scrollThumb.getY() ? -1.0f : 1.0f) * lay.takesView.getHeight() * 0.9f);   // page
        return;
    }
    pinnedInfo = {};
    if (auto* b = buttonAt (p))
    {
        if (e.mods.isPopupMenu() && b->id >= Skin::BLabel0 && b->id <= Skin::BLabelLast) { labelMenu (b->id - Skin::BLabel0); return; }
        press (b->id, e);
        return;
    }
    // a magnet on the board: click to stick it now, or carry it to a beat
    for (const auto& mg : lay.magnets)
        if (mg.r.expanded (2.0f).contains (p))
        {
            if (e.mods.isPopupMenu() && mg.own)
            {
                juce::PopupMenu m;
                m.addItem ("Remove \"" + mg.text + "\" from the board", [this, t = mg.text] {
                    edit ([t] (TN::Model& md) { auto& w = md.ownWords[(size_t) md.magnetSet]; w.erase (std::remove (w.begin(), w.end(), t), w.end()); });
                });
                m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
                return;
            }
            drag = BoardMagnet; dragText = mg.text; dragKind = mg.kind;
            return;
        }
    // a magnet already on a take: drag it along, or right-click to take it off
    for (const auto& row : lay.rows)
    {
        const auto& t = model.takes[(size_t) row.take];
        const float mf = Skin::laneMagnetFont (row);
        if (mf <= 0.0f || ! lay.takesView.contains (p)) continue;
        for (int i = (int) t.magnets.size() - 1; i >= 0; --i)
        {
            const auto& mg = t.magnets[(size_t) i];
            auto r = Skin::magnetSize (mg.text, mf);
            r = r.withPosition (lay.xOf (mg.pos) - 6.0f, row.lane.getY() - r.getHeight() * 0.55f);
            if (! r.contains (p) || p.x < lay.x0 || p.x > lay.x1) continue;
            if (e.mods.isPopupMenu())
            {
                juce::PopupMenu m;
                m.addItem ("Take off \"" + mg.text + "\"", [this, take = row.take, i] { edit ([=] (TN::Model& md) { auto& v = md.takes[(size_t) take].magnets; if (i < (int) v.size()) v.erase (v.begin() + i); }); });
                m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
                return;
            }
            drag = LaneMagnet; dragTake = row.take; dragMagnetIndex = i; dragFrom = mg.pos;
            undoStack.push_back (model.toJSON());
            return;
        }
    }
    // the rows: rating dot, name, comment, bracket ends, cells
    if (const int ri = rowAt (p); ri >= 0)
    {
        const auto& row = lay.rows[(size_t) ri];
        const auto& t = model.takes[(size_t) row.take];
        if (! t.dud() && (row.fold.expanded (3.0f).contains (p) || (row.slim && p.x >= lay.x0 && p.x <= lay.x1)))
        {
            // the chevron opens or slims a take; clicking anywhere on a slim one opens it
            edit ([&] (TN::Model& m) { auto& tk = m.takes[(size_t) row.take]; tk.slim = row.slim ? false : true; });
            return;
        }
        if (row.dot.expanded (4.0f).contains (p))
        {
            edit ([&] (TN::Model& m) { auto& r = m.takes[(size_t) row.take].rating; r = (r + 1) % TN::NumRatings; });
            return;
        }
        if (row.name.withX (40.0f).withWidth (64.0f).contains (p))
        {
            if (e.mods.isPopupMenu()) { takeMenu (row.take); return; }
            edit ([&] (TN::Model& m) { m.current = row.take; });
            view.anchor = -1.0;
            return;
        }
        if (row.comment.contains (p))
        {
            const int take = row.take;
            prompt ("COMMENT FOR " + t.name, t.comment, false, [this, take] (const juce::String& s) { edit ([=] (TN::Model& m) { m.takes[(size_t) take].comment = s.trim(); }); });
            return;
        }
        if (p.x >= lay.x0 && p.x <= lay.x1)
        {
            const double pos = lay.posAt (p.x);
            focusBar = (int) std::floor (pos);
            if (e.mods.isPopupMenu()) { cellMenu (row.take, pos); return; }
            if (! t.dud() && p.y < row.lane.getY() + 2.0f)   // on the bracket line: drag its ends
            {
                const float ax = lay.xOf (t.startBar), bx = lay.xOf (t.endBar + 1.0);
                if (std::abs (p.x - ax) < 8.0f) { drag = BracketStart; dragTake = row.take; undoStack.push_back (model.toJSON()); return; }
                if (std::abs (p.x - bx) < 8.0f) { drag = BracketEnd; dragTake = row.take; undoStack.push_back (model.toJSON()); return; }
            }
            drag = Selecting; dragTake = row.take; dragFrom = pos;
            view.selTake = row.take; view.selA = cellStart (pos); view.selB = cellEnd (pos);
            repaint();
            return;
        }
    }
    // song strip and lyrics: select (marks go on the current take); click shows where the best came from
    if ((lay.strip.expanded (0.0f, 2.0f).contains (p) || (! lay.lyricLane.isEmpty() && lay.lyricLane.contains (p))) && p.x <= lay.x1)
    {
        const double pos = lay.posAt (p.x);
        focusBar = (int) std::floor (pos);
        if (e.mods.isPopupMenu()) { cellMenu (-1, pos); return; }
        pinnedInfo = describe (p);
        drag = Selecting; dragTake = -1; dragFrom = pos;
        view.selTake = -1;
        if (! lay.lyricLane.isEmpty() && lay.lyricLane.contains (p))
        {
            // a click on a word selects that word
            view.selA = cellStart (pos); view.selB = cellEnd (pos);
            for (size_t i = 0; i < model.lyrics.size(); ++i)
                for (const auto& w : model.wordsOf ((int) i))
                    if (pos >= w.a && pos < w.b) { view.selA = w.a; view.selB = w.b; }
        }
        else { view.selA = cellStart (pos); view.selB = cellEnd (pos); }
        view.hover = pinnedInfo;
        repaint();
        return;
    }
    // the section line: drag out a new section, click a name to rename or remove it
    if (lay.sectionRow.expanded (0.0f, 2.0f).contains (p))
    {
        const double pos = lay.posAt (p.x);
        for (size_t i = 0; i < model.sections.size(); ++i)
        {
            const auto& s = model.sections[i];
            if (pos >= s.startBar && pos < s.endBar + 1.0 && p.x < lay.xOf (s.startBar) + 90.0f) { sectionMenu ((int) i); return; }
        }
        drag = SectionDraw; dragFrom = pos;
        view.selTake = -1; view.selA = std::floor (pos); view.selB = std::floor (pos) + 1.0;
        repaint();
        return;
    }
    view.selTake = -2;
    repaint();
}

void TakeNotesEditor::mouseDrag (const juce::MouseEvent& e)
{
    const auto p = toDesign (e.position);
    if (p.getDistanceFrom (downPoint) > 4.0f) dragMoved = true;
    dragPoint = p;
    const double pos = juce::jmax (0.0, lay.posAt (juce::jlimit (lay.x0, lay.x1, p.x)));
    if (drag == ScrollThumb)
    {
        scrollTakesTo (scrollGrabFirst + (p.y - scrollGrabY) * lay.contentH / juce::jmax (1.0f, lay.scrollTrack.getHeight()));
        return;
    }
    switch (drag)
    {
        case Selecting:
            if (! lay.lyricLane.isEmpty() && dragTake == -1 && lay.lyricLane.contains (downPoint))
            {
                double a = juce::jmin (dragFrom, pos), b = juce::jmax (dragFrom, pos);
                for (size_t i = 0; i < model.lyrics.size(); ++i)   // across lyrics: whole words
                    for (const auto& w : model.wordsOf ((int) i))
                    {
                        if (a >= w.a && a < w.b) a = w.a;
                        if (b > w.a && b <= w.b) b = w.b;
                    }
                view.selA = a; view.selB = b;
            }
            else { view.selA = cellStart (juce::jmin (dragFrom, pos)); view.selB = cellEnd (juce::jmax (dragFrom, pos)); }
            repaint();
            break;
        case SectionDraw:
            view.selA = std::floor (juce::jmin (dragFrom, pos)); view.selB = std::floor (juce::jmax (dragFrom, pos)) + 1.0;
            repaint();
            break;
        case BracketStart: case BracketEnd:
        {
            const juce::ScopedLock sl (proc.lock);
            auto& t = model.takes[(size_t) dragTake];
            const int bar = (int) std::floor (pos + (drag == BracketStart ? 0.5 : -0.5));
            if (drag == BracketStart) t.startBar = juce::jlimit (0, t.endBar, bar);
            else t.endBar = juce::jmax (t.startBar, bar);
            repaint();
            break;
        }
        case LaneMagnet:
        {
            const juce::ScopedLock sl (proc.lock);
            auto& v = model.takes[(size_t) dragTake].magnets;
            if (dragMagnetIndex < (int) v.size()) v[(size_t) dragMagnetIndex].pos = snapBeat (pos, true);
            repaint();
            break;
        }
        case BoardMagnet: repaint(); break;
        default: break;
    }
}

void TakeNotesEditor::mouseUp (const juce::MouseEvent& e)
{
    const auto p = toDesign (e.position);
    const auto d = drag;
    drag = None;
    switch (d)
    {
        case BoardMagnet:
        {
            if (! dragMoved)   // a click: stick it on the current take, where the playhead is
            {
                if (! view.hasHost && view.selTake == -2) { pinnedInfo = "Drag it onto a beat, or click it while Logic plays."; view.hover = pinnedInfo; repaint(); break; }
                const double at = view.playing || view.selTake == -2 ? snapBeat (view.pos, false) : view.selA;
                const int take = view.selTake >= 0 && ! view.playing ? view.selTake : model.current;
                stickMagnet (dragText, dragKind, take, at);
                break;
            }
            const int ri = rowAt (p);
            if (ri >= 0 && p.x >= lay.x0 && p.x <= lay.x1) stickMagnet (dragText, dragKind, lay.rows[(size_t) ri].take, snapBeat (lay.posAt (p.x), false));
            else if (lay.strip.expanded (0.0f, 6.0f).contains (p) && p.x <= lay.x1) stickMagnet (dragText, dragKind, model.current, snapBeat (lay.posAt (p.x), false));
            repaint();
            break;
        }
        case SectionDraw:
        {
            const int a = (int) view.selA, b = (int) view.selB - 1;
            prompt ("NAME THIS SECTION (BARS " + juce::String (a + 1) + "-" + juce::String (b + 1) + ")", {}, false, [this, a, b] (const juce::String& s)
            {
                if (s.trim().isNotEmpty()) edit ([=] (TN::Model& m) { m.addSection (a, b, s.trim().toUpperCase()); });
            });
            view.selTake = -2;
            break;
        }
        case BracketStart: case BracketEnd: case LaneMagnet:
            proc.changed(); relayout();
            if (d == LaneMagnet && ! dragMoved && ! undoStack.empty()) undoStack.pop_back();
            break;
        default: break;
    }
}

void TakeNotesEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    // double-click a beat on a take: write a note there (only when you can type, not mid-take)
    const auto p = toDesign (e.position);
    const int ri = rowAt (p);
    if (ri < 0 || p.x < lay.x0 || p.x > lay.x1) return;
    const int take = lay.rows[(size_t) ri].take;
    const double pos = snapBeat (lay.posAt (p.x), false);
    view.selTake = -2;
    prompt ("NOTE ON " + model.takes[(size_t) take].name + ", " + model.barText (pos).toUpperCase(), {}, false, [this, take, pos] (const juce::String& s)
    {
        if (s.trim().isNotEmpty()) stickMagnet (s.trim().toUpperCase(), TN::KNote, take, pos);
    });
}

void TakeNotesEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const auto p = toDesign (e.position);
    const bool inTakes = lay.takesView.contains (p);
    // in the takes window: Option-wheel (or pinch) zooms the rows' height around the mouse
    if (inTakes && e.mods.isAltDown())
    {
        const float d = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : w.deltaX;
        zoomTakes (std::pow (2.0f, d * (w.isSmooth ? 1.5f : 0.6f)), p.y);
        return;
    }
    if (e.mods.isCommandDown())   // zoom the bars around the mouse
    {
        const double at = lay.posAt (p.x);
        const float nw = juce::jlimit (10.0f, 160.0f, model.barWidth * (w.deltaY > 0 ? 1.15f : 0.87f));
        model.barWidth = nw;
        view.firstBar = juce::jmax (0.0, at - (p.x - lay.x0) / nw);
        relayout();
        return;
    }
    // in the takes window: up/down scrolls the takes smoothly, by the pixel (trackpad or wheel); sideways scrolls the bars
    if (inTakes && ! e.mods.isShiftDown() && std::abs (w.deltaY) > std::abs (w.deltaX))
    {
        if (lay.maxScroll > 0.0f) scrollTakesTo (lay.scroll - w.deltaY * (w.isSmooth ? 260.0f : 120.0f));
        return;
    }
    const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY;
    view.firstBar = juce::jlimit (0.0, juce::jmax (0.0, (double) model.songBars - 4.0), view.firstBar - d * 8.0 * 40.0 / model.barWidth);
    relayout();
}

//==============================================================================
void TakeNotesEditor::press (int id, const juce::MouseEvent&)
{
    using namespace Skin;
    if (id >= BLabel0 && id <= BLabelLast) { markWith (id - BLabel0); return; }
    if (id >= BSet0 && id <= BSetLast) { edit ([&] (TN::Model& m) { m.magnetSet = id - BSet0; }); return; }
    if (id >= BSplit0 && id <= BSplit0 + 3)
    {
        // split the selected bars (or the last one you touched)
        int a = focusBar, b = focusBar;
        if (view.selTake != -2 && view.selB > view.selA) { a = (int) std::floor (view.selA); b = (int) std::ceil (view.selB) - 1; }
        const int s = id - BSplit0;
        edit ([&] (TN::Model& m) { for (int bar = a; bar <= b; ++bar) { if (s == TN::SplitWhole) m.splits.erase (bar); else m.splits[bar] = s; } });
        return;
    }
    switch (id)
    {
        case BUndo: undo(); break;
        case BZoomIn: case BZoomOut:
        {
            const double centre = view.playing ? view.pos : lay.firstBar + (lay.lastBarShown() - lay.firstBar) * 0.5;
            const float nw = juce::jlimit (10.0f, 160.0f, model.barWidth * (id == BZoomIn ? 1.25f : 0.8f));
            model.barWidth = nw;
            view.firstBar = juce::jmax (0.0, centre - (lay.x1 - lay.x0) * 0.5 / nw);
            proc.changed(); relayout();
            break;
        }
        case BFollow: model.follow = ! model.follow; proc.changed(); relayout(); break;
        case BHideDuds: model.hideDuds = ! model.hideDuds; view.takesScroll = 0.0f; proc.changed(); relayout(); break;
        case BShowAll:  model.showHere = false; view.takesScroll = 0; proc.changed(); relayout(); break;
        case BShowHere: model.showHere = true;  view.takesScroll = 0; proc.changed(); relayout(); break;
        case BTakeZoomOut: zoomTakes (0.8f, lay.takesView.getY()); break;
        case BTakeZoomIn:  zoomTakes (1.25f, lay.takesView.getY()); break;
        case BNewestFirst: model.newestFirst = ! model.newestFirst; view.takesScroll = 0; proc.changed(); relayout(); break;
        case BOpenAll:  edit ([] (TN::Model& m) { for (auto& t : m.takes) t.slim = false; }); view.takesScroll = 0; break;
        case BSlimAll:  edit ([] (TN::Model& m) { for (size_t i = 0; i < m.takes.size(); ++i) m.takes[i].slim = (int) i != m.current; }); view.takesScroll = 0; break;
        case BLyrics:
            if (model.lyrics.empty()) { showMenu(); break; }
            model.lyricsOpen = ! model.lyricsOpen; proc.changed(); relayout(); break;
        case BMenu: showMenu(); break;
        case BOverview: view.overview = ! view.overview; relayout(); break;
        case BTakesFold: model.takesOpen = ! model.takesOpen; proc.changed(); relayout(); break;
        case BMagnetsFold: model.magnetsOpen = ! model.magnetsOpen; proc.changed(); relayout(); break;
        case BGreat:  react (TN::Got, 100); break;
        case BPartly: react (TN::Maybe, 101); break;
        case BNo:     react (TN::Redo, 102); break;
        case BNewTake:
        {
            const int bar = view.hasHost ? (int) std::floor (view.pos + 1.0e-9) : (view.selTake != -2 ? (int) view.selA : 0);
            edit ([&] (TN::Model& m) { m.newTake (bar, juce::Time::currentTimeMillis()); });
            view.anchor = (double) bar;
            view.selTake = -2;
            // keep the new take in view
            relayout();
            view.takesScroll = model.newestFirst ? 0.0f : lay.maxScroll + 1000.0f;   // the new take in view
            relayout();
            break;
        }
        case BDud:
            if (model.current >= 0) edit ([] (TN::Model& m) { auto& r = m.takes[(size_t) m.current].rating; r = r == TN::RDud ? TN::RNone : TN::RDud; });
            break;
        case BNextLine:
            if (view.hasHost) edit ([&] (TN::Model& m) { m.placeNextLine (snapBeat (view.pos, false)); });
            break;
        case BOwnWord:
            prompt ("A NEW " + juce::String (TN::setName (model.magnetSet)) + " MAGNET", {}, false, [this] (const juce::String& s)
            {
                if (s.trim().isNotEmpty()) edit ([t = s.trim().toUpperCase().substring (0, 24)] (TN::Model& m) { m.ownWords[(size_t) m.magnetSet].push_back (t); });
            });
            break;
        default: break;
    }
}

void TakeNotesEditor::showMenu()
{
    juce::PopupMenu m;
    m.addItem ("Paste lyrics...", [this]
    {
        juce::String existing;
        juce::String sec;
        for (const auto& l : model.lyrics) { if (l.section != sec) { existing << "[" << l.section << "]\n"; sec = l.section; } existing << l.text << "\n"; }
        prompt ("PASTE THE LYRICS.  [VERSE 1], [CHORUS]... ON THEIR OWN LINES BECOME SECTIONS", existing, true, [this] (const juce::String& s)
        {
            edit ([s] (TN::Model& md) { md.importLyrics (s); md.lyricsOpen = true; });
        });
    });
    m.addItem ("Re-place the lyrics with NEXT LINE", ! model.lyrics.empty(), false, [this] { edit ([] (TN::Model& md) { for (auto& l : md.lyrics) l.pos = -1.0; }); });
    m.addItem ("Clear the lyrics", ! model.lyrics.empty(), false, [this] { edit ([] (TN::Model& md) { md.lyrics.clear(); }); });
    m.addSeparator();
    juce::PopupMenu labels;
    for (int l = 0; l < TN::NumLabels; ++l) labels.addItem (model.labels[(size_t) l].name + "...", [this, l] { labelMenu (l); });
    m.addSubMenu ("Rename or recolour a label", labels);
    m.addItem ("Song length (" + juce::String (model.songBars) + " bars)...", [this]
    {
        prompt ("HOW MANY BARS IN THE SONG?", juce::String (model.songBars), false, [this] (const juce::String& s)
        {
            if (s.getIntValue() >= 8) edit ([n = s.getIntValue()] (TN::Model& md) { md.songBars = juce::jlimit (8, 2000, n); });
        });
    });
    m.addSeparator();
    m.addItem ("Export the sheet as text", [this]
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Take Notes").getChildFile ("Exports");
        dir.createDirectory();
        auto f = dir.getChildFile ("Take Notes " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M") + ".txt");
        { const juce::ScopedLock sl (proc.lock); f.replaceWithText (model.asText()); }
        f.revealToUser();
    });
    m.addItem ("Restore from a safety copy...", [this]
    {
        proc.writeBackupNow();
        chooser = std::make_unique<juce::FileChooser> ("Choose a Take Notes safety copy", TakeNotesProcessor::backupFolder(), "*.json");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (! f.existsAsFile()) return;
            const auto json = f.loadFileAsString();
            TN::Model test;
            if (! test.fromJSON (json)) return;
            edit ([json] (TN::Model& md) { const auto id = md.instanceId; md.fromJSON (json); md.instanceId = id; });
        });
    });
    m.addSeparator();
    m.addItem ("Start a clean sheet", [this]
    {
        edit ([] (TN::Model& md) { const auto id = md.instanceId; const auto keepLabels = md.labels; const auto own = md.ownWords; const auto set = md.magnetSet;
                                   md = TN::Model(); md.instanceId = id; md.labels = keepLabels; md.ownWords = own; md.magnetSet = set; });
    });
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
}

void TakeNotesEditor::labelMenu (int l)
{
    juce::PopupMenu m;
    m.addItem ("Rename \"" + model.labels[(size_t) l].name + "\"...", [this, l]
    {
        prompt ("RENAME THE LABEL", model.labels[(size_t) l].name, false, [this, l] (const juce::String& s)
        {
            if (s.trim().isNotEmpty()) edit ([=] (TN::Model& md) { md.labels[(size_t) l].name = s.trim().toUpperCase().substring (0, 12); });
        });
    });
    juce::PopupMenu colours;
    const std::pair<const char*, juce::uint32> palette[] {
        { "Sage", 0xff6f8763 }, { "Ochre", 0xffb89443 }, { "Dusty blue", 0xff52708a }, { "Terracotta", 0xffbf8150 }, { "Brick", 0xff9c4a3f }, { "Plum", 0xff6e4b63 },
        { "Smoky teal", 0xff4c7a73 }, { "Mole grey", 0xff8f8a80 }, { "Dusty pink", 0xffb07a7a }, { "Pale blue", 0xff8aa3b3 }, { "Olive", 0xff7d7a4a }, { "Mahogany", 0xff6b3f2f } };
    for (auto [name, c] : palette)
        colours.addItem (name, [this, l, col = c] { edit ([=] (TN::Model& md) { md.labels[(size_t) l].colour = col; }); });
    m.addSubMenu ("Colour", colours);
    m.addItem ("Back to \"" + juce::String (TN::defaultLabels()[(size_t) l].name) + "\"", [this, l] { edit ([=] (TN::Model& md) { md.labels[(size_t) l] = TN::defaultLabels()[(size_t) l]; }); });
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
}

void TakeNotesEditor::cellMenu (int take, double pos)
{
    const int bar = (int) std::floor (pos);
    juce::PopupMenu m;
    m.addSectionHeader ("BAR " + juce::String (bar + 1));
    const char* names[] { "Whole bar", "Split into halves", "Split into beats", "Split into eighths" };
    for (int s = 0; s < 4; ++s)
        m.addItem (names[s], [this, bar, s] { edit ([=] (TN::Model& md) { if (s == TN::SplitWhole) md.splits.erase (bar); else md.splits[bar] = s; }); });
    const int target = take >= 0 ? take : model.current;
    if (target >= 0)
    {
        m.addSeparator();
        const auto& t = model.takes[(size_t) target];
        m.addItem ("Write a note on " + t.name + " here...", [this, target, pos]
        {
            const double at = snapBeat (pos, false);
            prompt ("NOTE ON " + model.takes[(size_t) target].name + ", " + model.barText (at).toUpperCase(), {}, false, [this, target, at] (const juce::String& s)
            {
                if (s.trim().isNotEmpty()) stickMagnet (s.trim().toUpperCase(), TN::KNote, target, at);
            });
        });
        m.addItem (t.name + " starts at bar " + juce::String (bar + 1), [this, target, bar] { edit ([=] (TN::Model& md) { auto& x = md.takes[(size_t) target]; x.startBar = juce::jmin (bar, x.endBar); }); });
        m.addItem (t.name + " ends at bar " + juce::String (bar + 1), [this, target, bar] { edit ([=] (TN::Model& md) { auto& x = md.takes[(size_t) target]; x.endBar = juce::jmax (bar, x.startBar); }); });
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
}

void TakeNotesEditor::takeMenu (int take)
{
    const auto& t = model.takes[(size_t) take];
    juce::PopupMenu m;
    m.addItem ("Make " + t.name + " the current take", [this, take] { edit ([=] (TN::Model& md) { md.current = take; }); view.anchor = -1.0; });
    m.addItem ("Rename " + t.name + "...", [this, take]
    {
        prompt ("RENAME THE TAKE (MATCH LOGIC'S NUMBER IF YOU LIKE)", model.takes[(size_t) take].name, false, [this, take] (const juce::String& s)
        {
            if (s.trim().isNotEmpty()) edit ([=] (TN::Model& md) { md.takes[(size_t) take].name = s.trim().toUpperCase().substring (0, 6); });
        });
    });
    m.addItem (t.slim ? "Open " + t.name : "Slim " + t.name, [this, take] { edit ([=] (TN::Model& md) { md.takes[(size_t) take].slim = ! md.takes[(size_t) take].slim; }); });
    m.addItem ("Clear its marks", [this, take] { edit ([=] (TN::Model& md) { md.takes[(size_t) take].marks.clear(); }); });
    m.addSeparator();
    m.addItem ("Delete " + t.name, [this, take]
    {
        edit ([=] (TN::Model& md)
        {
            md.takes.erase (md.takes.begin() + take);
            if (md.current == take) md.current = (int) md.takes.size() - 1;
            else if (md.current > take) --md.current;
        });
    });
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
}

void TakeNotesEditor::sectionMenu (int i)
{
    juce::PopupMenu m;
    m.addItem ("Rename \"" + model.sections[(size_t) i].name + "\"...", [this, i]
    {
        prompt ("RENAME THE SECTION", model.sections[(size_t) i].name, false, [this, i] (const juce::String& s)
        {
            if (s.trim().isNotEmpty()) edit ([=] (TN::Model& md) { if (i < (int) md.sections.size()) md.sections[(size_t) i].name = s.trim().toUpperCase(); });
        });
    });
    m.addItem ("Remove it", [this, i] { edit ([=] (TN::Model& md) { if (i < (int) md.sections.size()) md.sections.erase (md.sections.begin() + i); }); });
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition());
}

//==============================================================================
void TakeNotesEditor::scrollTakesTo (float px)
{
    px = juce::jlimit (0.0f, lay.maxScroll, px);
    if (std::abs (px - lay.scroll) < 0.01f) return;
    view.takesScroll = px;
    relayout();
}

void TakeNotesEditor::zoomTakes (float factor, float aroundY)
{
    // keep whatever's under the mouse under the mouse
    const float top = lay.takesView.getY();
    const float contentY = lay.scroll + (aroundY - top);
    const float before = model.takeZoom;
    model.takeZoom = juce::jlimit (0.4f, 3.0f, model.takeZoom * factor);
    if (model.takeZoom == before) return;
    view.takesScroll = contentY * (model.takeZoom / before) - (aroundY - top);
    relayout();
    view.takesScroll = juce::jlimit (0.0f, lay.maxScroll, view.takesScroll);
    relayout();
    proc.changed();
}

void TakeNotesEditor::mouseMagnify (const juce::MouseEvent& e, float scaleFactor)
{
    const auto p = toDesign (e.position);
    if (lay.takesView.contains (p)) zoomTakes (scaleFactor, p.y);   // pinch on the takes: taller or thinner rows
    else
    {
        const double at = lay.posAt (p.x);                             // pinch elsewhere: the bars
        model.barWidth = juce::jlimit (10.0f, 160.0f, model.barWidth * scaleFactor);
        view.firstBar = juce::jmax (0.0, at - (p.x - lay.x0) / model.barWidth);
        relayout();
    }
}

bool TakeNotesEditor::keyPressed (const juce::KeyPress& k)
{
    // only paging keys: everything else goes on to Logic
    const float page = lay.takesView.getHeight() * 0.9f;
    if (k == juce::KeyPress::pageDownKey) { scrollTakesTo (lay.scroll + page); return true; }
    if (k == juce::KeyPress::pageUpKey)   { scrollTakesTo (lay.scroll - page); return true; }
    if (k == juce::KeyPress::homeKey && k.getModifiers().isCommandDown()) { scrollTakesTo (0.0f); return true; }
    if (k == juce::KeyPress::endKey && k.getModifiers().isCommandDown())  { scrollTakesTo (lay.maxScroll); return true; }
    return false;
}

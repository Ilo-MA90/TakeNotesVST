#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Skin.h"

// A small box for typing: a comment, a section name, a note, your own magnet, the lyrics.
class Prompt : public juce::Component
{
public:
    Prompt (const juce::String& title, const juce::String& text, bool multiLine, std::function<void (const juce::String&)> onOk);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void()> onClose;
private:
    void finish (bool ok);
    juce::String title;
    bool multi;
    juce::TextEditor editor;
    std::function<void (const juce::String&)> onOk;
    juce::Rectangle<float> okKey, cancelKey, card;
};

class TakeNotesEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TakeNotesEditor (TakeNotesProcessor&);
    ~TakeNotesEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void mouseMagnify (const juce::MouseEvent&, float scaleFactor) override;

private:
    void timerCallback() override;
    juce::Point<float> toDesign (juce::Point<float> p) const { return p / scale; }
    void relayout();
    void edit (std::function<void (TN::Model&)> change);   // every change goes through here: undo, save, redraw
    void undo();
    void press (int buttonId, const juce::MouseEvent&);
    void markWith (int label);
    void react (int label, int flashId);
    void stickMagnet (const juce::String& text, int kind, int take, double pos);
    void prompt (const juce::String& title, const juce::String& text, bool multi, std::function<void (const juce::String&)> onOk);
    void showMenu();
    void cellMenu (int take, double pos);
    void takeMenu (int take);
    void sectionMenu (int index);
    void labelMenu (int label);
    juce::String describe (juce::Point<float> p) const;
    double snapBeat (double pos, bool roundUp) const;
    double cellStart (double pos) const;
    double cellEnd (double pos) const;
    int rowAt (juce::Point<float> p) const;
    const Skin::Button* buttonAt (juce::Point<float> p) const;

    TakeNotesProcessor& proc;
    TN::Model& model;
    Skin::View view;
    Skin::Layout lay;
    float scale = 0.85f;
    juce::Image texture;
    float textureH = 0.0f, textureScale = 0.0f;
    std::vector<juce::String> undoStack;
    int seenVersion = -1;

    // what the mouse is doing
    enum Drag { None, Selecting, SectionDraw, BracketStart, BracketEnd, BoardMagnet, LaneMagnet, ScrollThumb };
    float scrollGrabY = 0.0f, scrollGrabFirst = 0.0f;
    void scrollTakesTo (float px);
    void zoomTakes (float factor, float aroundY);
    Drag drag = None;
    int dragTake = -1, dragMagnetIndex = -1;
    double dragFrom = 0.0;
    juce::String dragText; int dragKind = 0;
    juce::Point<float> dragPoint, downPoint;
    bool dragMoved = false;
    int focusBar = 0;
    juce::String pinnedInfo;
    std::unique_ptr<Prompt> openPrompt;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TakeNotesEditor)
};

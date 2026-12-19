#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Model.h"
#include "PhraseFinder.h"

// Take Notes never touches the audio: it passes straight through, untouched, with no delay.
// It reads where Logic is, and how loud the audio passing through is (to find phrases for NICE!).
class TakeNotesProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    TakeNotesProcessor();
    ~TakeNotesProcessor() override;

    void prepareToPlay (double sr, int) override { sampleRate = sr; }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Take Notes"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    // a long "tail" so Logic never pauses it in quiet stretches (it would lose the playhead); the audio is still untouched
    double getTailLengthSeconds() const override { return 100000.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // where Logic is, written by the audio thread, read by the screen
    struct Position
    {
        std::atomic<bool> valid { false }, playing { false }, recording { false };
        std::atomic<double> ppq { 0.0 }, barStartPpq { -1.0 }, bpm { 120.0 };
        std::atomic<int> num { 4 }, den { 4 };
        std::atomic<juce::uint32> stamp { 0 };   // ms when it was last written
    } position;

    // phrases heard in the audio passing through (for NICE!)
    PhraseFinder phrases;
    std::atomic<bool> sidechainOn { false };
    int sideLiveSamples = 0;   // audio thread only   // a sidechain input is connected (and is what LIVE REACTS listens to)

    // the sheet. Only touched on the message thread, under this lock (the host may save from elsewhere).
    TN::Model model;
    juce::CriticalSection lock;
    std::atomic<int> modelVersion { 0 };   // bumps when the sheet is replaced from outside (a song loading)
    void changed() { dirty = true; }

    // safety copies: ~/Music/Take Notes/Backups
    static juce::File backupFolder();
    void writeBackupNow();

private:
    void timerCallback() override;
    double sampleRate = 44100.0;
    bool dirty = false;
    int ticks = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TakeNotesProcessor)
};

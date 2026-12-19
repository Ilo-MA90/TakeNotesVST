#include "PluginProcessor.h"
#include "PluginEditor.h"

TakeNotesProcessor::TakeNotesProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                                       .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false))   // on the master: the vocal comes in here
{
    startTimerHz (10);
}

TakeNotesProcessor::~TakeNotesProcessor()
{
    stopTimer();
    if (dirty) writeBackupNow();
}

bool TakeNotesProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (! ((out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && out == layouts.getMainInputChannelSet())) return false;
    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.getChannelSet (true, 1);
        if (! (sc.isDisabled() || sc == juce::AudioChannelSet::mono() || sc == juce::AudioChannelSet::stereo())) return false;
    }
    return true;
}

void TakeNotesProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // the audio is left exactly as it came in. Only the playhead, and how loud it is, are read.
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto q = pos->getPpqPosition())
            {
                // listen to the sidechain when one's connected (the plugin on the master, the vocal sent in), else to the track itself
                // Logic can leave a sidechain enabled but silent (no source picked), so only use it while something's coming in
                bool useSide = false;
                if (getBusCount (true) > 1 && getBus (true, 1)->isEnabled() && getBus (true, 1)->getNumberOfChannels() > 0)
                {
                    const auto sc = getBusBuffer (buffer, true, 1);
                    float peak = 0.0f;
                    for (int c = 0; c < sc.getNumChannels(); ++c) peak = juce::jmax (peak, sc.getMagnitude (c, 0, sc.getNumSamples()));
                    if (peak > 0.0003f) sideLiveSamples = (int) (sampleRate * 4.0);        // heard in the last 4 seconds
                    else sideLiveSamples = juce::jmax (0, sideLiveSamples - sc.getNumSamples());
                    useSide = sideLiveSamples > 0;
                }
                sidechainOn.store (useSide, std::memory_order_relaxed);
                const auto ear = getBusBuffer (buffer, true, useSide ? 1 : 0);   // a view onto the same samples, nothing copied
                phrases.process (ear.getArrayOfReadPointers(), ear.getNumChannels(), ear.getNumSamples(), sampleRate, *q, pos->getBpm().orFallback (120.0), pos->getIsPlaying());
            }
            position.playing.store (pos->getIsPlaying(), std::memory_order_relaxed);
            position.recording.store (pos->getIsRecording(), std::memory_order_relaxed);
            if (auto q = pos->getPpqPosition()) position.ppq.store (*q, std::memory_order_relaxed);
            if (auto b = pos->getBpm()) position.bpm.store (*b, std::memory_order_relaxed);
            if (auto s = pos->getPpqPositionOfLastBarStart()) position.barStartPpq.store (*s, std::memory_order_relaxed);
            else position.barStartPpq.store (-1.0, std::memory_order_relaxed);
            if (auto ts = pos->getTimeSignature()) { position.num.store (ts->numerator, std::memory_order_relaxed); position.den.store (ts->denominator, std::memory_order_relaxed); }
            position.valid.store (pos->getPpqPosition().hasValue(), std::memory_order_relaxed);
            position.stamp.store (juce::Time::getMillisecondCounter(), std::memory_order_relaxed);
        }
}

void TakeNotesProcessor::timerCallback()
{
    // learn the song's metre as it plays, even with the window closed
    if (position.valid.load() && position.playing.load())
    {
        const double bs = position.barStartPpq.load();
        if (bs >= 0.0)
        {
            const juce::ScopedLock sl (lock);
            if (model.meter.learn (bs, position.num.load(), position.den.load())) dirty = true;
        }
    }
    // a safety copy every few seconds when something's changed
    if (++ticks >= 40)
    {
        ticks = 0;
        if (dirty) writeBackupNow();
    }
}

juce::File TakeNotesProcessor::backupFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Take Notes").getChildFile ("Backups");
}

void TakeNotesProcessor::writeBackupNow()
{
    juce::String json, id;
    {
        const juce::ScopedLock sl (lock);
        if (model.takes.empty() && model.lyrics.empty() && model.sections.empty()) { dirty = false; return; }
        json = model.toJSON();
        id = model.instanceId;
    }
    dirty = false;
    auto dir = backupFolder();
    if (! dir.createDirectory()) return;
    // one rolling file per sheet, plus the last few hourly copies
    dir.getChildFile (id + ".json").replaceWithText (json);
    const auto stamp = juce::Time::getCurrentTime().formatted ("%Y%m%d-%H");
    dir.getChildFile (id + "-" + stamp + ".json").replaceWithText (json);
    auto old = dir.findChildFiles (juce::File::findFiles, false, id + "-*.json");
    std::sort (old.begin(), old.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName() > b.getFileName(); });
    for (int i = 6; i < old.size(); ++i) old.getReference (i).deleteFile();
}

void TakeNotesProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::String json;
    { const juce::ScopedLock sl (lock); json = model.toJSON(); }
    juce::MemoryOutputStream (dest, false).writeString (json);
}

void TakeNotesProcessor::setStateInformation (const void* data, int size)
{
    juce::MemoryInputStream in (data, (size_t) size, false);
    const auto json = in.readString();
    const juce::ScopedLock sl (lock);
    if (model.fromJSON (json)) ++modelVersion;
}

juce::AudioProcessorEditor* TakeNotesProcessor::createEditor() { return new TakeNotesEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TakeNotesProcessor(); }

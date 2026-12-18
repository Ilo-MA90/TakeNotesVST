#pragma once
#include <juce_core/juce_core.h>
#include <atomic>
#include <cmath>

// Finds phrases in the audio passing through: sound well above the room's quiet for 30 ms starts one,
// a third of a second back near the quiet ends it. It only measures; the audio isn't touched.
// Runs on the audio thread; the screen reads the results through the atomics.
struct PhraseFinder
{
    struct Phrase { double a = 0.0, b = 0.0; };   // in ppq
    static constexpr int numPhrases = 64;
    Phrase phrases[numPhrases];
    std::atomic<int> count { 0 };
    std::atomic<bool> inPhrase { false };
    std::atomic<double> start { 0.0 };

    void process (const float* const* chans, int numChans, int n, double sampleRate, double ppq, double bpm, bool playing)
    {
        if (n <= 0 || sampleRate <= 0.0) return;
        const double dt = n / sampleRate;
        const double ppqEnd = ppq + dt * bpm / 60.0;
        if (! playing || (lastPpqEnd >= 0.0 && std::abs (ppq - lastPpqEnd) > 0.05))
        {
            if (hearing) end (lastPpqEnd >= 0.0 ? lastPpqEnd : ppq);
            aboveFor = belowFor = 0.0;
            if (! playing) { lastPpqEnd = -1.0; return; }
        }
        lastPpqEnd = ppqEnd;
        float peak = 0.0f;
        for (int c = 0; c < numChans; ++c)
            for (int i = 0; i < n; ++i) peak = juce::jmax (peak, std::abs (chans[c][i]));
        const float db = peak > 1.0e-5f ? 20.0f * std::log10 (peak) : -100.0f;
        // the floor drops straight to any quiet and creeps up slowly (never while a phrase is going),
        // so it settles on the room noise; it starts high so the first quiet moment sets it
        if (db < floorDb) floorDb = db;
        else if (! hearing) floorDb = juce::jmin (-35.0f, floorDb + (float) (3.0 * dt));
        floorDb = juce::jmax (-90.0f, floorDb);
        const bool loud = db > juce::jmax (floorDb + 15.0f, -58.0f);
        const bool quiet = db < floorDb + 8.0f || db < -64.0f;
        if (! hearing)
        {
            if (loud) { if (aboveFor == 0.0) candidate = ppq; aboveFor += dt; }
            else aboveFor = 0.0;
            if (aboveFor >= 0.03)
            {
                hearing = true; belowFor = 0.0;
                start.store (candidate, std::memory_order_relaxed);
                inPhrase.store (true, std::memory_order_relaxed);
            }
        }
        else
        {
            if (quiet) { if (belowFor == 0.0) quietFrom = ppq; belowFor += dt; }
            else belowFor = 0.0;
            if (belowFor >= 0.33) { end (quietFrom); aboveFor = 0.0; }
        }
    }

private:
    void end (double at)
    {
        const int i = count.load (std::memory_order_relaxed);
        phrases[i % numPhrases] = { candidate, at };
        count.store (i + 1, std::memory_order_release);
        hearing = false;
        inPhrase.store (false, std::memory_order_relaxed);
    }
    float floorDb = 0.0f;
    double aboveFor = 0.0, belowFor = 0.0, candidate = 0.0, quietFrom = 0.0, lastPpqEnd = -1.0;
    bool hearing = false;
};

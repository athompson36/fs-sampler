#include "PadGridComponent.h"

#include "padsmith/models/SessionModels.h"

namespace
{
juce::Colour padColour(bool selected)
{
    return selected ? juce::Colour(0xff2c5280) : juce::Colour(0xff3d3d3d);
}
} // namespace

PadGridComponent::PadGridComponent()
{
    for (size_t i = 0; i < pads_.size(); ++i)
    {
        pads_[i].setButtonText("Pad " + juce::String(static_cast<int>(i) + 1));
        pads_[i].setClickingTogglesState(false);
        pads_[i].onClick = [this, i] { armPad(static_cast<int>(i)); };
        addAndMakeVisible(pads_[i]);
    }
    armPad(0);
}

void PadGridComponent::setSelectedPad(int padIndex)
{
    armPad(padIndex);
}

void PadGridComponent::armPad(int padIndex)
{
    if (padIndex < 0 || padIndex > 15)
    {
        return;
    }
    selectedPad_ = padIndex;
    for (size_t j = 0; j < pads_.size(); ++j)
    {
        pads_[j].setColour(
            juce::TextButton::buttonColourId,
            padColour(static_cast<int>(j) == selectedPad_));
    }
    if (onSelectionChanged)
    {
        onSelectionChanged(selectedPad_);
    }
}

void PadGridComponent::syncPadLabelsFromSession(const padsmith::models::Session& session)
{
    if (session.kits.empty())
    {
        return;
    }
    const auto& kit = session.kits.front();
    for (size_t i = 0; i < pads_.size(); ++i)
    {
        const int idx = static_cast<int>(i);
        juce::String t = "Pad " + juce::String(idx + 1);
        for (const auto& p : kit.pads)
        {
            if (p.index == idx)
            {
                t = juce::String(p.label);
                if (!p.sampleId.empty())
                {
                    t += " *";
                }
                break;
            }
        }
        pads_[i].setButtonText(t);
    }
}

void PadGridComponent::resized()
{
    auto r = getLocalBounds();
    const int w = juce::jmax(1, r.getWidth() / 4);
    const int h = juce::jmax(1, r.getHeight() / 4);
    for (size_t i = 0; i < pads_.size(); ++i)
    {
        const int ii = static_cast<int>(i);
        const int col = ii % 4;
        const int row = ii / 4;
        pads_[i].setBounds(r.getX() + col * w, r.getY() + row * h, w, h - 1);
    }
}

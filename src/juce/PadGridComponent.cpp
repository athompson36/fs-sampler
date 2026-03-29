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
        pads_[i].onClick = [this, i] { handlePadClick(static_cast<int>(i)); };
        addAndMakeVisible(pads_[i]);
    }
    armPad(0);
}

void PadGridComponent::setSelectedPad(int padIndex)
{
    armPad(padIndex);
}

void PadGridComponent::handlePadClick(int padIndex)
{
    if (padIndex < 0 || padIndex > 15)
    {
        return;
    }

    const uint32_t now = juce::Time::getMillisecondCounter();
    if (lastClickPad_ == padIndex && (now - lastClickTimeMs_) < 400u)
    {
        lastClickPad_ = -1;
        armPad(padIndex);
        if (onPadDoubleClick)
        {
            onPadDoubleClick(padIndex);
        }
        return;
    }

    lastClickPad_ = padIndex;
    lastClickTimeMs_ = now;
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

juce::Rectangle<int> PadGridComponent::getPadCellBounds(int padIndex) const
{
    auto r = getLocalBounds();
    const int w = juce::jmax(1, r.getWidth() / 4);
    const int h = juce::jmax(1, r.getHeight() / 4);
    const int col = padIndex % 4;
    const int row = padIndex / 4;
    return {r.getX() + col * w, r.getY() + row * h, w, h - 1};
}

int PadGridComponent::padIndexAtLocalPosition(int localX, int localY) const
{
    auto r = getLocalBounds();
    if (!r.contains(localX, localY))
    {
        return -1;
    }

    const int w = juce::jmax(1, r.getWidth() / 4);
    const int h = juce::jmax(1, r.getHeight() / 4);
    const int col = juce::jlimit(0, 3, (localX - r.getX()) / w);
    const int row = juce::jlimit(0, 3, (localY - r.getY()) / h);
    return row * 4 + col;
}

void PadGridComponent::setDropHoverPad(int padIndex)
{
    if (dropHoverPad_ == padIndex)
    {
        return;
    }
    dropHoverPad_ = padIndex;
    repaint();
}

bool PadGridComponent::fileLooksImportable(const juce::File& f) const
{
    if (isImportableAudioFile)
    {
        return isImportableAudioFile(f);
    }
    return false;
}

bool PadGridComponent::hasAnyImportableAudioFile(const juce::StringArray& files) const
{
    for (int i = 0; i < files.size(); ++i)
    {
        if (fileLooksImportable(juce::File{files[i]}))
        {
            return true;
        }
    }
    return false;
}

juce::File PadGridComponent::firstImportableAudioFile(const juce::StringArray& files) const
{
    for (int i = 0; i < files.size(); ++i)
    {
        juce::File f{files[i]};
        if (fileLooksImportable(f))
        {
            return f;
        }
    }
    return {};
}

bool PadGridComponent::isInterestedInFileDrag(const juce::StringArray& files)
{
    return hasAnyImportableAudioFile(files);
}

void PadGridComponent::fileDragEnter(const juce::StringArray& files, int x, int y)
{
    juce::FileDragAndDropTarget::fileDragEnter(files, x, y);
    if (hasAnyImportableAudioFile(files))
    {
        setDropHoverPad(padIndexAtLocalPosition(x, y));
    }
}

void PadGridComponent::fileDragMove(const juce::StringArray& files, int x, int y)
{
    juce::FileDragAndDropTarget::fileDragMove(files, x, y);
    if (hasAnyImportableAudioFile(files))
    {
        setDropHoverPad(padIndexAtLocalPosition(x, y));
    }
}

void PadGridComponent::fileDragExit(const juce::StringArray& files)
{
    juce::FileDragAndDropTarget::fileDragExit(files);
    juce::ignoreUnused(files);
    setDropHoverPad(-1);
}

void PadGridComponent::filesDropped(const juce::StringArray& files, int x, int y)
{
    setDropHoverPad(-1);

    const juce::File file = firstImportableAudioFile(files);
    if (file == juce::File{})
    {
        return;
    }

    const int padIndex = padIndexAtLocalPosition(x, y);
    if (padIndex < 0 || padIndex > 15)
    {
        return;
    }

    if (onAudioFileDropped)
    {
        onAudioFileDropped(padIndex, file);
    }
}

void PadGridComponent::paintOverChildren(juce::Graphics& g)
{
    if (dropHoverPad_ < 0 || dropHoverPad_ > 15)
    {
        return;
    }

    g.setColour(juce::Colours::white.withAlpha(0.35f));
    g.fillRect(getPadCellBounds(dropHoverPad_));
    g.setColour(juce::Colours::white.withAlpha(0.95f));
    g.drawRect(getPadCellBounds(dropHoverPad_), 2);
}

void PadGridComponent::syncPadLabelsFromSession(const padsmith::models::Session& session, const std::string& kitId)
{
    const padsmith::models::Kit* kitPtr = nullptr;
    if (!kitId.empty())
    {
        for (const auto& k : session.kits)
        {
            if (k.id == kitId)
            {
                kitPtr = &k;
                break;
            }
        }
    }
    if (kitPtr == nullptr && !session.kits.empty())
    {
        kitPtr = &session.kits.front();
    }
    if (kitPtr == nullptr)
    {
        return;
    }
    const auto& kit = *kitPtr;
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
    for (size_t i = 0; i < pads_.size(); ++i)
    {
        pads_[i].setBounds(getPadCellBounds(static_cast<int>(i)));
    }
}

#include <JuceHeader.h>

class BigKnob : public juce::Component
{
public:
    BigKnob()
    {
        value = 0.65;
        lfoActive = true;
        lfoLo = 0.3f;
        lfoHi = 0.8f;
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff1a1a2e));

        auto bounds = getLocalBounds().toFloat();
        float size = juce::jmin(bounds.getWidth(), bounds.getHeight());
        auto area = juce::Rectangle<float>(bounds.getCentreX() - size / 2,
            bounds.getCentreY() - size / 2, size, size).reduced(size * 0.15f);
        float cx = area.getCentreX(), cy = area.getCentreY();
        float radius = area.getWidth() / 2;
        float totalThickness = radius * 0.39f;
        float gap = 1.0f;
        float halfThick = (totalThickness - gap) / 2.0f;
        float outerRadius = radius - halfThick / 2.0f;
        float innerRadius = radius - halfThick - gap - halfThick / 2.0f;

        // Background track (outer band)
        {
            juce::Path track;
            track.addCentredArc(cx, cy, outerRadius, outerRadius, 0, startAngle, endAngle, true);
            g.setColour(juce::Colour(0xff2a2a4a));
            g.strokePath(track, juce::PathStrokeType(halfThick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Background track (inner band)
        if (lfoActive)
        {
            juce::Path track;
            track.addCentredArc(cx, cy, innerRadius, innerRadius, 0, startAngle, endAngle, true);
            g.setColour(juce::Colour(0xff2a2a4a));
            g.strokePath(track, juce::PathStrokeType(halfThick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Value arc (green) — outer band
        float valAngle = startAngle + static_cast<float>(value) * arcRange;
        if (valAngle > startAngle + 0.01f)
        {
            juce::Path arc;
            arc.addCentredArc(cx, cy, outerRadius, outerRadius, 0, startAngle, valAngle, true);
            g.setColour(juce::Colour(0xff00e676));
            g.strokePath(arc, juce::PathStrokeType(halfThick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // LFO range — inner band
        if (lfoActive)
        {
            float loAngle = startAngle + lfoLo * arcRange;
            float hiAngle = startAngle + lfoHi * arcRange;
            float innerThickness = halfThick;
            if (hiAngle > loAngle + 0.001f)
            {
                juce::Path lfoArc;
                lfoArc.addCentredArc(cx, cy, innerRadius, innerRadius, 0, loAngle, hiAngle, true);
                g.setColour(juce::Colours::white);
                g.strokePath(lfoArc, juce::PathStrokeType(innerThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }

        // Center letter — bold
        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(juce::FontOptions(size * 0.15f)).boldened());
        g.drawText("P", area, juce::Justification::centred);

        // Debug info
        g.setFont(juce::FontOptions(14.0f));
        g.setColour(juce::Colours::grey);
        g.drawText("Value: " + juce::String(value, 3) + "  LFO: " + juce::String(lfoLo, 2) + " - " + juce::String(lfoHi, 2),
                    0, getHeight() - 30, getWidth(), 20, juce::Justification::centred);
        g.drawText("Drag knob to change value | Hold Shift+drag to adjust LFO range",
                    0, getHeight() - 50, getWidth(), 20, juce::Justification::centred);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        dragStartY = e.position.y;
        draggingLfo = e.mods.isShiftDown();
        if (draggingLfo)
        {
            if (!lfoActive) { lfoActive = true; lfoLo = 0.4f; lfoHi = 0.6f; }
            dragStartLfoLo = lfoLo;
            dragStartLfoHi = lfoHi;
            // Left half of knob = lo end, right half = hi end
            // (arc goes from bottom-left through top to bottom-right)
            auto bounds = getLocalBounds().toFloat();
            float cx = bounds.getCentreX();
            lfoGrabbedEnd = (e.position.x >= cx) ? 1 : 0; // right=hi, left=lo
        }
        else
        {
            dragStartVal = value;
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        float dy = dragStartY - e.position.y;
        if (draggingLfo)
        {
            float delta = static_cast<float>(dy / 300.0);
            if (lfoGrabbedEnd == 1)
            {
                lfoHi = juce::jlimit(0.0f, 1.0f, dragStartLfoHi + delta);
                // Crossed: swap values, flip to controlling lo
                if (lfoHi < lfoLo)
                {
                    std::swap(lfoLo, lfoHi);
                    dragStartLfoLo = lfoLo;
                    dragStartY = e.position.y;
                    lfoGrabbedEnd = 0;
                }
            }
            else
            {
                lfoLo = juce::jlimit(0.0f, 1.0f, dragStartLfoLo + delta);
                // Crossed: swap values, flip to controlling hi
                if (lfoLo > lfoHi)
                {
                    std::swap(lfoLo, lfoHi);
                    dragStartLfoHi = lfoHi;
                    dragStartY = e.position.y;
                    lfoGrabbedEnd = 1;
                }
            }
            repaint();
        }
        else
        {
            value = juce::jlimit(0.0, 1.0, dragStartVal + dy / 300.0);
            repaint();
        }
    }

    void mouseDoubleClick(const juce::MouseEvent&) override
    {
        if (lfoActive) { lfoActive = false; repaint(); }
        else { value = 0.5; repaint(); }
    }

private:
    double value = 0.5;
    float dragStartY = 0;
    double dragStartVal = 0;

    bool lfoActive = false;
    float lfoLo = 0, lfoHi = 1;
    bool draggingLfo = false;
    float dragStartLfoLo = 0, dragStartLfoHi = 0;
    int lfoGrabbedEnd = 1; // 0=lo, 1=hi

    static constexpr float startAngle = 225.0f * juce::MathConstants<float>::pi / 180.0f;
    static constexpr float endAngle = 495.0f * juce::MathConstants<float>::pi / 180.0f;
    static constexpr float arcRange = endAngle - startAngle;
};

class MainWindow : public juce::DocumentWindow
{
public:
    MainWindow() : DocumentWindow("Knob Design", juce::Colour(0xff1a1a2e), allButtons)
    {
        setContentOwned(new BigKnob(), true);
        setResizable(true, true);
        centreWithSize(1200, 880);
        setVisible(true);
    }
    void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
};

class KnobDesignApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "KnobDesign"; }
    const juce::String getApplicationVersion() override { return "1.0"; }
    void initialise(const juce::String&) override { window = std::make_unique<MainWindow>(); }
    void shutdown() override { window.reset(); }
private:
    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION(KnobDesignApp)

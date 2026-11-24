#include "PluginEditor.h"
#include "BinaryData.h"
#include "BexarLogo.h"

using namespace juce;

//==============================================================================
// Palettes, fonts, small drawing helpers
//==============================================================================
namespace ui
{
const Palette& palette (Finish f)
{
    // All three are eggshell enamel: low-sheen paint with a fine orange-peel texture.
    static const Palette silver { Colour (0xffc2c3bf), Colours::transparentBlack, Colours::transparentBlack,
                                  Colour (0xff1a1a1a), Colours::white.withAlpha (0.55f), 0.9f, false };
    static const Palette olive  { Colour (0xff5e6640), Colours::transparentBlack, Colours::transparentBlack,
                                  Colour (0xffede5cd), Colours::black.withAlpha (0.45f), 0.12f, true };
    static const Palette copper { Colour (0xff97593a), Colour (0xff5c3220), Colour (0xff5f8a72),
                                  Colour (0xfff3e7d0), Colours::black.withAlpha (0.45f), 0.35f, true };
    switch (f)
    {
        case Finish::Olive:      return olive;
        case Finish::AgedCopper: return copper;
        case Finish::Silver:
        default:                 return silver;
    }
}

Font font (FontKind k, float height)
{
    static Typeface::Ptr sans  = Typeface::createSystemTypefaceFor (BinaryData::LiberationSansBold_ttf,  BinaryData::LiberationSansBold_ttfSize);
    static Typeface::Ptr serif = Typeface::createSystemTypefaceFor (BinaryData::LiberationSerifBold_ttf, BinaryData::LiberationSerifBold_ttfSize);
    static Typeface::Ptr cond  = Typeface::createSystemTypefaceFor (BinaryData::DejaVuSansCondensedBold_ttf, BinaryData::DejaVuSansCondensedBold_ttfSize);
    auto tf = k == FontKind::Serif ? serif : (k == FontKind::Condensed ? cond : sans);
    return Font (FontOptions (tf).withHeight (height));
}
} // namespace ui

namespace
{
constexpr float kPi = MathConstants<float>::pi;

Point<float> polar (float cx, float cy, float r, float a) { return { cx + r * std::sin (a), cy - r * std::cos (a) }; }

void print (Graphics& g, const ui::Palette& p, const String& s, Rectangle<float> r, const Font& f,
            Justification j = Justification::centred, float alpha = 1.0f)
{
    g.setFont (f);
    g.setColour (p.letterEdge.withMultipliedAlpha (alpha));
    g.drawText (s, r.translated (0.0f, 0.9f), j, false);
    g.setColour (p.lettering.withMultipliedAlpha (alpha));
    g.drawText (s, r, j, false);
}

const Colour kAmber   (0xffffb02e);
const Colour kRed     (0xffff3b2e);
const Colour kGreen   (0xff58f06a);
const Colour kCream   (0xffeee6cf);

void drawLed (Graphics& g, Point<float> c, float r, Colour col, bool on)
{
    // chrome bezel
    g.setGradientFill (ColourGradient (Colour (0xffe8e8e8), c.x, c.y - r * 1.6f, Colour (0xff4a4a4a), c.x, c.y + r * 1.6f, false));
    g.fillEllipse (c.x - r * 1.55f, c.y - r * 1.55f, r * 3.1f, r * 3.1f);
    g.setColour (Colour (0xff101010));
    g.fillEllipse (c.x - r * 1.15f, c.y - r * 1.15f, r * 2.3f, r * 2.3f);

    if (on)
    {
        ColourGradient glow (col.withAlpha (0.55f), c.x, c.y, col.withAlpha (0.0f), c.x + r * 3.4f, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (c.x - r * 3.4f, c.y - r * 3.4f, r * 6.8f, r * 6.8f);
        ColourGradient lens (Colours::white, c.x - r * 0.25f, c.y - r * 0.3f, col, c.x + r, c.y + r, true);
        lens.addColour (0.35, col.brighter (0.6f));
        g.setGradientFill (lens);
    }
    else
    {
        ColourGradient lens (col.withMultipliedSaturation (0.5f).withMultipliedBrightness (0.45f), c.x - r * 0.3f, c.y - r * 0.4f,
                             col.withMultipliedBrightness (0.12f), c.x + r, c.y + r, true);
        g.setGradientFill (lens);
    }
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
    g.setColour (Colours::white.withAlpha (on ? 0.7f : 0.25f));
    g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.65f, r * 0.5f, r * 0.38f);
}

void drawScrew (Graphics& g, float cx, float cy, float r, float angle)
{
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillEllipse (cx - r + 0.8f, cy - r + 1.6f, r * 2.0f, r * 2.0f);
    ColourGradient head (Colour (0xfff4f4f2), cx - r * 0.5f, cy - r * 0.7f, Colour (0xff6d6d6a), cx + r * 0.6f, cy + r, true);
    head.addColour (0.55, Colour (0xffb9b9b5));
    g.setGradientFill (head);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 0.6f);

    // Phillips recess
    Path cross;
    const float l = r * 0.62f, w = r * 0.2f;
    cross.addRectangle (-l, -w, 2 * l, 2 * w);
    cross.addRectangle (-w, -l, 2 * w, 2 * l);
    cross.applyTransform (AffineTransform::rotation (angle).translated (cx, cy));
    g.setColour (Colour (0xff2b2b2a));
    g.fillPath (cross);
    g.setColour (Colours::white.withAlpha (0.35f));
    g.strokePath (cross, PathStrokeType (0.5f), AffineTransform::translation (0.4f, 0.6f));
}

// value noise
inline float hash2 (int x, int y, int seed)
{
    uint32 h = (uint32) x * 374761393u + (uint32) y * 668265263u + (uint32) seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (float) (h & 0xffffffu) / (float) 0xffffffu * 2.0f - 1.0f;
}

inline float vnoise (float x, float y, int seed)
{
    const float fx0 = std::floor (x), fy0 = std::floor (y);
    const int ix = (int) fx0, iy = (int) fy0;
    float fx = x - fx0, fy = y - fy0;
    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);
    const float a = hash2 (ix, iy, seed),     b = hash2 (ix + 1, iy, seed);
    const float c = hash2 (ix, iy + 1, seed), d = hash2 (ix + 1, iy + 1, seed);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}

inline float smooth (float e0, float e1, float x)
{
    const float t = jlimit (0.0f, 1.0f, (x - e0) / (e1 - e0));
    return t * t * (3.0f - 2.0f * t);
}

String fmtTime (double ms)
{
    if (ms < 0.1)    return String (roundToInt (ms * 1000.0)) + String::fromUTF8 ("\xc2\xb5s");
    if (ms < 10.0)   return (std::abs (ms - std::round (ms)) < 0.01 ? String (roundToInt (ms)) : String (ms, 1)) + "ms";
    if (ms < 1000.0) return String (roundToInt (ms)) + "ms";
    const double s = ms / 1000.0;
    return (std::abs (s - std::round (s)) < 0.05 ? String (roundToInt (s)) : String (s, 1)) + "s";
}
} // namespace

//==============================================================================
// Knobs
//==============================================================================
Knob::Knob (Style s, float d) : style (s), diameter (d)
{
    setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    setMouseDragSensitivity (220);
    setVelocityBasedMode (false);
}

void WorkhorseLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, Slider& s)
{
    auto* k = dynamic_cast<Knob*> (&s);
    const float R  = (k != nullptr ? k->diameter : (float) jmin (w, h)) * 0.5f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    if (k == nullptr || k->style == Knob::Style::Bakelite)
    {
        Path body; body.addEllipse (cx - R, cy - R, 2 * R, 2 * R);
        DropShadow (Colours::black.withAlpha (0.5f), roundToInt (R * 0.22f), { roundToInt (R * 0.06f), roundToInt (R * 0.12f) }).drawForPath (g, body);

        // fluted skirt
        g.setGradientFill (ColourGradient (Colour (0xff2a2a2a), cx, cy - R, Colour (0xff050505), cx, cy + R, false));
        g.fillPath (body);
        const int flutes = 36;
        for (int i = 0; i < flutes; ++i)
        {
            const float a = angle + (float) i * 2.0f * kPi / (float) flutes;
            const float light = 0.5f + 0.5f * std::cos (a + 0.7f);   // lit from the upper left
            g.setColour (Colours::white.withAlpha (0.04f + 0.12f * light));
            g.drawLine (Line<float> (polar (cx, cy, R * 0.84f, a), polar (cx, cy, R * 0.985f, a)), R * 0.05f);
            g.setColour (Colours::black.withAlpha (0.55f));
            const float a2 = a + kPi / (float) flutes;
            g.drawLine (Line<float> (polar (cx, cy, R * 0.84f, a2), polar (cx, cy, R * 0.985f, a2)), R * 0.035f);
        }
        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawEllipse (cx - R, cy - R, 2 * R, 2 * R, 1.0f);

        // domed cap
        const float rc = R * 0.80f;
        ColourGradient cap (Colour (0xff3d3d3d), cx - rc * 0.4f, cy - rc * 0.8f, Colour (0xff070707), cx + rc * 0.3f, cy + rc, true);
        cap.addColour (0.45, Colour (0xff1c1c1c));
        g.setGradientFill (cap);
        g.fillEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc);
        g.setColour (Colours::white.withAlpha (0.10f));
        g.drawEllipse (cx - rc, cy - rc, 2 * rc, 2 * rc, 0.8f);
        // gloss
        ColourGradient gloss (Colours::white.withAlpha (0.28f), cx - rc * 0.35f, cy - rc * 0.55f,
                              Colours::white.withAlpha (0.0f), cx - rc * 0.35f + rc * 0.75f, cy - rc * 0.55f, true);
        g.setGradientFill (gloss);
        g.fillEllipse (cx - rc * 0.95f, cy - rc * 0.98f, rc * 1.3f, rc * 0.95f);

        // pointer
        g.setColour (Colours::black.withAlpha (0.4f));
        g.drawLine (Line<float> (polar (cx, cy, R * 0.3f, angle), polar (cx, cy, R * 0.94f, angle)), R * 0.10f);
        g.setColour (kCream);
        Path ptr;
        ptr.startNewSubPath (polar (cx, cy, R * 0.28f, angle));
        ptr.lineTo (polar (cx, cy, R * 0.93f, angle));
        g.strokePath (ptr, PathStrokeType (R * 0.075f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    else
    {
        // Chicken-head selector
        const float rb = R * 0.68f;
        Path base; base.addEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb);
        Path head;
        head.startNewSubPath (0.0f, -R);
        head.cubicTo (R * 0.12f, -R * 0.9f, R * 0.30f, -R * 0.2f, R * 0.30f, R * 0.25f);
        head.cubicTo (R * 0.30f,  R * 0.62f, R * 0.18f,  R * 0.72f, 0.0f,  R * 0.72f);
        head.cubicTo (-R * 0.18f, R * 0.72f, -R * 0.30f, R * 0.62f, -R * 0.30f, R * 0.25f);
        head.cubicTo (-R * 0.30f, -R * 0.2f, -R * 0.12f, -R * 0.9f, 0.0f, -R);
        head.closeSubPath();
        head.applyTransform (AffineTransform::rotation (angle).translated (cx, cy));

        Path both (base); both.addPath (head);
        DropShadow (Colours::black.withAlpha (0.5f), roundToInt (R * 0.2f), { roundToInt (R * 0.06f), roundToInt (R * 0.12f) }).drawForPath (g, both);

        ColourGradient bg (Colour (0xff353535), cx - rb * 0.5f, cy - rb, Colour (0xff060606), cx + rb * 0.5f, cy + rb, false);
        g.setGradientFill (bg);
        g.fillPath (base);
        g.setColour (Colours::black);
        g.drawEllipse (cx - rb, cy - rb, 2 * rb, 2 * rb, 0.8f);

        ColourGradient hg (Colour (0xff444444), cx - R * 0.4f, cy - R * 0.6f, Colour (0xff090909), cx + R * 0.4f, cy + R * 0.6f, false);
        hg.addColour (0.4, Colour (0xff1f1f1f));
        g.setGradientFill (hg);
        g.fillPath (head);
        g.setColour (Colours::white.withAlpha (0.14f));
        g.strokePath (head, PathStrokeType (0.8f));

        // ridge highlight and index line
        g.setColour (Colours::white.withAlpha (0.10f));
        g.drawLine (Line<float> (polar (cx - 1.0f, cy, R * 0.1f, angle), polar (cx - 1.0f, cy, R * 0.8f, angle)), R * 0.08f);
        Path idx;
        idx.startNewSubPath (polar (cx, cy, R * 0.35f, angle));
        idx.lineTo (polar (cx, cy, R * 0.9f, angle));
        g.setColour (kCream);
        g.strokePath (idx, PathStrokeType (R * 0.06f, PathStrokeType::curved, PathStrokeType::rounded));
    }
}

//==============================================================================
// Buttons
//==============================================================================
LedButton::LedButton (const String& text, Colour ledColour, const std::atomic<float>* pw)
    : Button (text), led (ledColour), power (pw) {}

void LedButton::paintButton (Graphics& g, bool highlighted, bool down)
{
    const bool on  = getToggleState();
    const bool pwr = power == nullptr || power->load() > 0.5f;
    const auto b   = getLocalBounds().toFloat();

    drawLed (g, { b.getCentreX(), 9.0f }, 4.6f, led, on && pwr);

    auto well = Rectangle<float> (b.getX() + 1.0f, 21.0f, b.getWidth() - 2.0f, b.getHeight() - 22.0f);
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (well, 4.0f);

    const bool pressed = on || down;
    auto cap = well.reduced (2.5f).translated (0.0f, pressed ? 1.0f : 0.0f);
    if (! pressed)
    {
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (cap.translated (0.0f, 1.5f), 3.0f);
    }
    ColourGradient cg (Colour (pressed ? 0xff262626 : 0xff3a3a3a), cap.getX(), cap.getY(),
                       Colour (pressed ? 0xff0c0c0c : 0xff141414), cap.getX(), cap.getBottom(), false);
    g.setGradientFill (cg);
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (Colours::white.withAlpha (pressed ? 0.06f : (highlighted ? 0.22f : 0.16f)));
    g.drawLine (cap.getX() + 3.0f, cap.getY() + 0.7f, cap.getRight() - 3.0f, cap.getY() + 0.7f, 1.0f);
    g.setColour (Colours::black);
    g.drawRoundedRectangle (cap, 3.0f, 0.8f);

    g.setFont (ui::font (ui::FontKind::Condensed, 12.0f).withExtraKerningFactor (0.08f));
    g.setColour (kCream.withAlpha (pressed ? 1.0f : 0.72f));
    g.drawText (getButtonText(), cap, Justification::centred, false);
}

void BatToggle::paintButton (Graphics& g, bool highlighted, bool)
{
    const auto b = getLocalBounds().toFloat();
    const float cx = b.getCentreX(), cy = b.getCentreY();
    const bool on = getToggleState();

    // hex nut
    Path nut;
    for (int i = 0; i < 6; ++i)
    {
        const auto p = polar (cx, cy, 15.0f, (float) i * kPi / 3.0f + kPi / 6.0f);
        if (i == 0) nut.startNewSubPath (p); else nut.lineTo (p);
    }
    nut.closeSubPath();
    DropShadow (Colours::black.withAlpha (0.5f), 5, { 1, 3 }).drawForPath (g, nut);
    g.setGradientFill (ColourGradient (Colour (0xfff0f0ee), cx - 12, cy - 12, Colour (0xff5e5e5c), cx + 12, cy + 14, false));
    g.fillPath (nut);
    g.setColour (Colours::black.withAlpha (0.4f));
    g.strokePath (nut, PathStrokeType (0.7f));
    ColourGradient bush (Colour (0xffd8d8d6), cx - 5, cy - 6, Colour (0xff3e3e3c), cx + 6, cy + 7, true);
    g.setGradientFill (bush);
    g.fillEllipse (cx - 8.5f, cy - 8.5f, 17.0f, 17.0f);
    g.setColour (Colour (0xff1a1a1a));
    g.fillEllipse (cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);

    // bat handle
    const float dir = on ? -1.0f : 1.0f;
    const float len = 30.0f;
    Path lever;
    lever.startNewSubPath (cx - 4.5f, cy);
    lever.lineTo (cx - 3.0f, cy + dir * len);
    lever.lineTo (cx + 3.0f, cy + dir * len);
    lever.lineTo (cx + 4.5f, cy);
    lever.closeSubPath();
    lever.addEllipse (cx - 5.2f, cy + dir * len - 5.2f, 10.4f, 10.4f);
    g.setColour (Colours::black.withAlpha (0.3f));
    g.fillPath (lever, AffineTransform::translation (3.0f, 4.0f));
    ColourGradient chrome (Colour (0xff8a8a88), cx - 5.0f, cy, Colour (0xff9a9a98), cx + 5.0f, cy, false);
    chrome.addColour (0.35, Colour (0xfffbfbfa));
    chrome.addColour (0.7,  Colour (0xffc4c4c2));
    g.setGradientFill (chrome);
    g.fillPath (lever);
    g.setColour (Colours::black.withAlpha (highlighted ? 0.55f : 0.4f));
    g.strokePath (lever, PathStrokeType (0.6f));
}

//==============================================================================
// Meter
//==============================================================================
void GrMeter::setGr (float db)
{
    const float target = jlimit (0.0f, 22.0f, db);
    const float next = needle + (target - needle) * (target > needle ? 0.45f : 0.22f);
    if (std::abs (next - needle) > 0.005f || (needle != 0.0f && next < 0.005f))
    {
        needle = next < 0.005f ? 0.0f : next;
        repaint();
    }
}

void GrMeter::paint (Graphics& g)
{
    const bool lit = power == nullptr || power->load() > 0.5f;
    auto b = getLocalBounds().toFloat();

    // bezel
    g.setGradientFill (ColourGradient (Colour (0xff2a2a2a), b.getX(), b.getY(), Colour (0xff0a0a0a), b.getX(), b.getBottom(), false));
    g.fillRoundedRectangle (b, 7.0f);
    g.setGradientFill (ColourGradient (Colour (0xffd9d9d7), b.getX(), b.getY(), Colour (0xff545452), b.getX(), b.getBottom(), false));
    g.drawRoundedRectangle (b.reduced (5.0f), 5.0f, 1.6f);
    for (auto p : { Point<float> (11.0f, 11.0f), Point<float> (b.getRight() - 11.0f, 11.0f),
                    Point<float> (11.0f, b.getBottom() - 11.0f), Point<float> (b.getRight() - 11.0f, b.getBottom() - 11.0f) })
        drawScrew (g, p.x, p.y, 3.6f, 0.6f);

    auto face = b.reduced (18.0f, 16.0f);
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face.toNearestInt());

        if (lit)
        {
            ColourGradient fg (Colour (0xfffff3d2), face.getCentreX(), face.getBottom() + 10.0f,
                               Colour (0xffe4cf9c), face.getCentreX(), face.getY() - 30.0f, true);
            fg.addColour (0.55, Colour (0xfff6e6bb));
            g.setGradientFill (fg);
        }
        else
        {
            g.setGradientFill (ColourGradient (Colour (0xffb3a98f), face.getX(), face.getY(), Colour (0xff958b72), face.getX(), face.getBottom(), false));
        }
        g.fillRect (face);

        const float px = face.getCentreX(), py = face.getBottom() + 34.0f;
        const float rr = face.getHeight() * 0.98f;
        const float rs = rr * 0.80f;
        const float span = 0.84f;   // radians either side
        auto angFor = [&] (float gr) { const float t = std::pow (jlimit (0.0f, 20.0f, gr) / 20.0f, 0.75f); return span - 2.0f * span * t; };

        const Colour ink (0xff222018);
        Path arc;
        arc.addCentredArc (px, py, rs, rs, 0.0f, -span, span, true);
        g.setColour (ink);
        g.strokePath (arc, PathStrokeType (1.4f));
        Path red;
        red.addCentredArc (px, py, rs + 3.5f, rs + 3.5f, 0.0f, angFor (20.0f), angFor (10.0f), true);
        g.setColour (Colour (0xffb22a1c));
        g.strokePath (red, PathStrokeType (4.0f));

        g.setFont (ui::font (ui::FontKind::Condensed, 13.0f));
        for (float v : { 0.f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f, 10.f, 12.f, 14.f, 16.f, 18.f, 20.f })
        {
            const bool major = (v == 0 || v == 2 || v == 4 || v == 6 || v == 8 || v == 10 || v == 14 || v == 20);
            const float a = angFor (v);
            g.setColour (v >= 10.0f ? Colour (0xffb22a1c) : ink);
            g.drawLine (Line<float> (polar (px, py, rs, a), polar (px, py, rs + (major ? 11.0f : 6.0f), a)), major ? 1.6f : 1.0f);
            if (major)
            {
                const auto lp = polar (px, py, rs + 22.0f, a);
                g.drawText (String ((int) v), Rectangle<float> (30.0f, 16.0f).withCentre (lp), Justification::centred, false);
            }
        }
        g.setColour (ink);
        g.setFont (ui::font (ui::FontKind::Sans, 11.0f).withExtraKerningFactor (0.18f));
        g.drawText ("DB GAIN REDUCTION", Rectangle<float> (face.getX(), face.getY() + face.getHeight() * 0.66f, face.getWidth(), 14.0f), Justification::centred, false);
        g.setFont (ui::font (ui::FontKind::Condensed, 11.0f).withExtraKerningFactor (0.1f));
        g.drawText (name, Rectangle<float> (face.getX() + 10.0f, face.getY() + 6.0f, 90.0f, 13.0f), Justification::centredLeft, false);
        g.drawText ("WORKHORSE", Rectangle<float> (face.getRight() - 100.0f, face.getY() + 6.0f, 90.0f, 13.0f), Justification::centredRight, false);

        // needle + shadow
        const float a = angFor (needle);
        g.setColour (Colours::black.withAlpha (0.16f));
        g.drawLine (Line<float> (polar (px + 3.0f, py + 4.0f, rr * 0.45f, a), polar (px + 3.0f, py + 4.0f, rs + 14.0f, a)), 1.8f);
        g.setColour (Colour (0xff121212));
        g.drawLine (Line<float> (polar (px, py, rr * 0.45f, a), polar (px, py, rs + 14.0f, a)), 1.5f);

        // lower cover
        Path cover;
        cover.addCentredArc (px, py, 54.0f, 54.0f, 0.0f, -kPi * 0.5f, kPi * 0.5f, true);
        cover.closeSubPath();
        g.setGradientFill (ColourGradient (Colour (0xff3a3a3a), px, py - 54.0f, Colour (0xff0e0e0e), px, py, false));
        g.fillPath (cover);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.strokePath (cover, PathStrokeType (0.8f));

        // glass reflection and inner shadow
        Path glass;
        glass.startNewSubPath (face.getX(), face.getY());
        glass.lineTo (face.getRight(), face.getY());
        glass.lineTo (face.getRight(), face.getY() + face.getHeight() * 0.18f);
        glass.quadraticTo (face.getCentreX(), face.getY() + face.getHeight() * 0.5f, face.getX(), face.getY() + face.getHeight() * 0.62f);
        glass.closeSubPath();
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.20f), face.getX(), face.getY(),
                                           Colours::white.withAlpha (0.02f), face.getX() + 60.0f, face.getY() + face.getHeight() * 0.6f, false));
        g.fillPath (glass);
        for (int i = 0; i < 4; ++i)
        {
            g.setColour (Colours::black.withAlpha (0.16f - 0.035f * (float) i));
            g.drawRect (face.reduced ((float) i), 1.0f);
        }
    }
}

//==============================================================================
// Panel layout
//==============================================================================
struct Panel::KnobSpec
{
    enum Scale { Input, Ten, Bias, TC, Agc, Output, Mix };
    String paramId;
    String label;
    float cx, cy, d;
    Knob::Style style;
    float start, end;
    Scale scale;
};

namespace geo
{
    constexpr float big = 96.0f, tcD = 78.0f, small = 56.0f, mid = 64.0f, agcD = 70.0f;
    constexpr float row1 = 360.0f, row2 = 515.0f;
    const Rectangle<float> meter[2] { { 60.0f, 44.0f, 320.0f, 196.0f }, { 820.0f, 44.0f, 320.0f, 196.0f } };
    const Rectangle<float> logo { 396.0f, 30.0f, 408.0f, 76.0f };
    const float charX[4] { 465.0f, 555.0f, 645.0f, 735.0f };
    constexpr float charY = 140.0f, charW = 78.0f, charH = 56.0f;
    const Point<float> link   { 664.0f, row1 };
    const Point<float> lamp   { 400.0f, row2 };
    const Point<float> toggle { 800.0f, row2 };
    const Rectangle<float> badge { 1028.0f, 456.0f, 108.0f, 108.0f };
    constexpr float swatchY = 563.0f;
    const float swatchX[kNumFinishes] { 66.0f, 94.0f, 122.0f };
}

static const std::vector<Panel::KnobSpec>& knobSpecs()
{
    using KS = Panel::KnobSpec;
    const float bigS = kPi * 1.25f, bigE = kPi * 2.75f;
    const float tcS = 2.0f * kPi - degreesToRadians (75.0f), tcE = 2.0f * kPi + degreesToRadians (75.0f);
    const float agS = 2.0f * kPi - degreesToRadians (40.0f), agE = 2.0f * kPi + degreesToRadians (40.0f);
    static const std::vector<KS> s {
        { ids::input[0],     "INPUT GAIN",    110.0f, geo::row1, geo::big,   Knob::Style::Bakelite, bigS, bigE, KS::Input },
        { ids::threshold[0], "THRESHOLD",     250.0f, geo::row1, geo::big,   Knob::Style::Bakelite, bigS, bigE, KS::Ten },
        { ids::timeConst[0], "TIME CONSTANT", 390.0f, geo::row1, geo::tcD,   Knob::Style::Selector, tcS,  tcE,  KS::TC },
        { ids::input[1],     "INPUT GAIN",   1090.0f, geo::row1, geo::big,   Knob::Style::Bakelite, bigS, bigE, KS::Input },
        { ids::threshold[1], "THRESHOLD",     950.0f, geo::row1, geo::big,   Knob::Style::Bakelite, bigS, bigE, KS::Ten },
        { ids::timeConst[1], "TIME CONSTANT", 810.0f, geo::row1, geo::tcD,   Knob::Style::Selector, tcS,  tcE,  KS::TC },
        { ids::bias[0],      "DC THRESHOLD",  250.0f, geo::row2, geo::small, Knob::Style::Bakelite, bigS, bigE, KS::Bias },
        { ids::bias[1],      "DC THRESHOLD",  950.0f, geo::row2, geo::small, Knob::Style::Bakelite, bigS, bigE, KS::Bias },
        { ids::agc,          "AGC",           546.0f, geo::row1, geo::agcD,  Knob::Style::Selector, agS,  agE,  KS::Agc },
        { ids::output,       "OUTPUT",        530.0f, geo::row2, geo::mid,   Knob::Style::Bakelite, bigS, bigE, KS::Output },
        { ids::mix,          "MIX",           670.0f, geo::row2, geo::mid,   Knob::Style::Bakelite, bigS, bigE, KS::Mix },
    };
    return s;
}

static Rectangle<float> readoutRect (const Panel::KnobSpec& k)
{
    const float w = k.scale == Panel::KnobSpec::TC ? 98.0f : 66.0f;
    return Rectangle<float> (w, 18.0f).withCentre ({ k.cx, k.cy + k.d * 0.5f + 17.0f });
}

//==============================================================================
Panel::Panel (WorkhorseProcessor& p)
    : proc (p),
      finish (p.getFinish()),
      pPower (p.apvts.getRawParameterValue (ids::power)),
      pChar  (p.apvts.getRawParameterValue (ids::character)),
      pAgc   (p.apvts.getRawParameterValue (ids::agc)),
      linkButton ("LINK", kGreen, pPower),
      meters { GrMeter (pPower), GrMeter (pPower) }
{
    setLookAndFeel (&lnf);
    setSize (ui::W, ui::H);
    setOpaque (true);

    for (const auto& s : knobSpecs())
    {
        auto* k = knobs.add (new Knob (s.style, s.d));
        k->setRotaryParameters (s.start, s.end, true);
        const float pad = s.d * 0.22f;
        k->setBounds (Rectangle<float> (s.d + 2 * pad, s.d + 2 * pad).withCentre ({ s.cx, s.cy }).toNearestInt());
        addAndMakeVisible (k);
        sliderAtts.add (new AudioProcessorValueTreeState::SliderAttachment (proc.apvts, s.paramId, *k));
        if (auto* param = proc.apvts.getParameter (s.paramId))
            k->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        if (s.scale == KnobSpec::TC || s.scale == KnobSpec::Agc)
            k->setMouseDragSensitivity (120);
    }

    const char* names[4] { "NORMAL", "OPTICAL", "FET", "INSANE" };
    for (int i = 0; i < 4; ++i)
    {
        auto* b = characterButtons.add (new LedButton (names[i], i == 3 ? kRed : kAmber, pPower));
        b->setBounds (Rectangle<float> (geo::charW, geo::charH).withCentre ({ geo::charX[i], geo::charY + geo::charH * 0.5f }).toNearestInt());
        b->onClick = [this, i] { if (characterAtt) characterAtt->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    characterAtt = std::make_unique<ParameterAttachment> (*proc.apvts.getParameter (ids::character),
        [this] (float v)
        {
            for (int i = 0; i < characterButtons.size(); ++i)
                characterButtons[i]->setToggleState (i == roundToInt (v), dontSendNotification);
            repaint();
        });
    characterAtt->sendInitialUpdate();

    linkButton.setClickingTogglesState (true);
    linkButton.setBounds (Rectangle<float> (64.0f, 52.0f).withCentre (geo::link).toNearestInt());
    addAndMakeVisible (linkButton);
    linkAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ids::link, linkButton);

    powerSwitch.setBounds (Rectangle<float> (60.0f, 80.0f).withCentre (geo::toggle).toNearestInt());
    addAndMakeVisible (powerSwitch);
    powerAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ids::power, powerSwitch);

    for (int c = 0; c < 2; ++c)
    {
        meters[c].setBounds (geo::meter[c].toNearestInt());
        meters[c].setInterceptsMouseClicks (false, false);
        addAndMakeVisible (meters[c]);
    }
    tick();
}

Panel::~Panel() { setLookAndFeel (nullptr); }

void Panel::setFinish (Finish f, bool remember)
{
    finish = f;
    if (remember) proc.setFinish (f);
    repaint();
}

void Panel::setPreviewGr (float a, float b)
{
    previewMode = true;
    meters[0].needle = a; meters[1].needle = b;
    meters[0].repaint(); meters[1].repaint();
}

String Panel::readoutText (int i) const
{
    const auto& s = knobSpecs()[(size_t) i];
    auto* k = knobs[i];
    if (s.scale == KnobSpec::Agc) return {};
    if (s.scale == KnobSpec::TC)
    {
        const auto& spec = workhorse::characterSpec ((workhorse::Character) jlimit (0, 3, roundToInt (pChar->load())));
        const auto& tc = spec.tc[(size_t) jlimit (0, 5, roundToInt (k->getValue()))];
        String rel = fmtTime (tc.releaseMs);
        for (const auto& sc : tc.slow)
            if (sc.chargeMs > 0.0) rel << "/" << fmtTime (sc.releaseMs);
        return fmtTime (tc.attackMs) + " / " + rel;
    }
    return k->getTextFromValue (k->getValue());
}

void Panel::tick()
{
    const bool pw = powered();
    for (int c = 0; c < 2; ++c)
    {
        const float gr = proc.grDb[c].exchange (0.0f);
        if (! previewMode) meters[c].setGr (pw ? gr : 0.0f);
    }
    const bool lv = roundToInt (pAgc->load()) == 1;
    meters[0].setChannelName (lv ? "CH 1  LAT" : "CH 1  LEFT");
    meters[1].setChannelName (lv ? "CH 2  VERT" : "CH 2  RIGHT");

    StringArray r;
    for (int i = 0; i < knobs.size(); ++i) r.add (readoutText (i));
    if (r != lastReadouts || pw != lastPowered)
    {
        if (pw != lastPowered)
        {
            for (auto* b : characterButtons) b->repaint();
            linkButton.repaint();
            meters[0].repaint(); meters[1].repaint();
        }
        lastReadouts = r;
        lastPowered = pw;
        repaint();
    }
}

//==============================================================================
// Static faceplate (enamel, lettering, scales, screws) rendered once per scale
//==============================================================================
void Panel::drawScale (Graphics& g, const KnobSpec& s) const
{
    const auto& pal = ui::palette (finish);
    const float R = s.d * 0.5f;
    auto tick = [&] (float a, float len, float w)
    {
        g.setColour (pal.letterEdge);
        g.drawLine (Line<float> (polar (s.cx, s.cy + 0.9f, R + 7.0f, a), polar (s.cx, s.cy + 0.9f, R + 7.0f + len, a)), w);
        g.setColour (pal.lettering);
        g.drawLine (Line<float> (polar (s.cx, s.cy, R + 7.0f, a), polar (s.cx, s.cy, R + 7.0f + len, a)), w);
    };
    auto num = [&] (float a, const String& t, float rOff = 21.0f, float size = 12.0f)
    {
        const auto p = polar (s.cx, s.cy, R + rOff, a);
        print (g, pal, t, Rectangle<float> (40.0f, 14.0f).withCentre (p), ui::font (ui::FontKind::Condensed, size));
    };
    auto angAt = [&] (float t) { return s.start + t * (s.end - s.start); };

    switch (s.scale)
    {
        case KnobSpec::Input:
            for (int v = -20; v <= 20; v += 2) tick (angAt ((float) (v + 20) / 40.0f), v % 10 == 0 ? 7.0f : 4.0f, v % 10 == 0 ? 1.6f : 1.0f);
            for (int v : { -20, -10, 0, 10, 20 }) num (angAt ((float) (v + 20) / 40.0f), (v > 0 ? "+" : "") + String (v), 25.0f);
            break;
        case KnobSpec::Ten:
            for (int v = 0; v <= 20; ++v) tick (angAt ((float) v / 20.0f), v % 2 == 0 ? 7.0f : 4.0f, v % 2 == 0 ? 1.6f : 1.0f);
            for (int v = 0; v <= 10; ++v) num (angAt ((float) v / 10.0f), String (v));
            break;
        case KnobSpec::Bias:
            for (int v = 0; v <= 10; ++v) tick (angAt ((float) v / 10.0f), v % 5 == 0 ? 6.0f : 3.5f, v % 5 == 0 ? 1.4f : 0.9f);
            for (int v : { 0, 5, 10 }) num (angAt ((float) v / 10.0f), String (v), 17.0f, 11.0f);
            break;
        case KnobSpec::Output:
            for (int v = -24; v <= 24; v += 3) tick (angAt ((float) (v + 24) / 48.0f), v % 12 == 0 ? 6.0f : 3.5f, v % 12 == 0 ? 1.4f : 0.9f);
            for (int v : { -24, -12, 0, 12, 24 }) num (angAt ((float) (v + 24) / 48.0f), (v > 0 ? "+" : "") + String (v), 22.0f, 11.0f);
            break;
        case KnobSpec::Mix:
            for (int v = 0; v <= 100; v += 10) tick (angAt ((float) v / 100.0f), v % 50 == 0 ? 6.0f : 3.5f, v % 50 == 0 ? 1.4f : 0.9f);
            num (angAt (0.0f), "DRY", 20.0f, 11.0f);
            num (angAt (0.5f), "50", 18.0f, 11.0f);
            num (angAt (1.0f), "WET", 20.0f, 11.0f);
            break;
        case KnobSpec::TC:
            for (int v = 0; v < 6; ++v)
            {
                const float a = angAt ((float) v / 5.0f);
                tick (a, 5.0f, 1.6f);
                num (a, String (v + 1), 19.0f, 13.0f);
            }
            break;
        case KnobSpec::Agc:
            tick (angAt (0.0f), 5.0f, 1.6f);
            tick (angAt (1.0f), 5.0f, 1.6f);
            print (g, pal, "L/R",      Rectangle<float> (60.0f, 14.0f).withCentre (polar (s.cx, s.cy, R + 22.0f, angAt (0.0f)) + Point<float> (-10.0f, 0.0f)), ui::font (ui::FontKind::Condensed, 11.5f));
            print (g, pal, "LAT/VERT", Rectangle<float> (64.0f, 14.0f).withCentre (polar (s.cx, s.cy, R + 22.0f, angAt (1.0f)) + Point<float> (14.0f, 0.0f)), ui::font (ui::FontKind::Condensed, 11.5f));
            break;
    }

    // section label
    const float top = s.cy - R - (s.scale == KnobSpec::TC ? 40.0f : (s.scale == KnobSpec::Agc ? 42.0f : (s.d < 70.0f ? 36.0f : 42.0f)));
    print (g, pal, s.label, Rectangle<float> (160.0f, 14.0f).withCentre ({ s.cx, top }),
           ui::font (ui::FontKind::Sans, 11.5f).withExtraKerningFactor (0.16f));
}

void Panel::renderBackground (float scale)
{
    const auto& pal = ui::palette (finish);
    const int w = roundToInt ((float) ui::W * scale), h = roundToInt ((float) ui::H * scale);
    Image img (Image::ARGB, w, h, false);

    {
        Image::BitmapData bd (img, Image::BitmapData::writeOnly);
        const float pr = pal.paint.getFloatRed(), pg = pal.paint.getFloatGreen(), pb = pal.paint.getFloatBlue();
        const float mr = pal.mottle.getFloatRed(), mg = pal.mottle.getFloatGreen(), mb = pal.mottle.getFloatBlue();
        const float vr = pal.patina.getFloatRed(), vg = pal.patina.getFloatGreen(), vb = pal.patina.getFloatBlue();
        const bool aged = pal.mottle.getAlpha() > 0;
        const float inv = 1.0f / scale;

        for (int y = 0; y < h; ++y)
        {
            const float fy = (float) y * inv;
            auto* row = bd.getLinePointer (y);
            for (int x = 0; x < w; ++x)
            {
                const float fx = (float) x * inv;
                // eggshell: fine orange peel + soft cloudiness + satin sheen
                const float peel  = 0.6f * vnoise (fx / 3.2f, fy / 3.2f, 11) + 0.4f * vnoise (fx / 1.6f, fy / 1.6f, 12);
                const float cloud = vnoise (fx / 85.0f, fy / 85.0f, 13);
                const float broad = vnoise (fx / 330.0f, fy / 330.0f, 14);
                const float diag  = (fx - fy * 1.6f - 150.0f) / 520.0f;
                const float sheen = 0.055f * (0.5f - fy / (float) ui::H) + 0.04f * std::exp (-diag * diag);
                float lum = 1.0f + 0.020f * peel + 0.010f * cloud + 0.016f * broad + sheen;

                float r = pr, gg = pg, b = pb;
                if (aged)
                {
                    const float m = smooth (-0.15f, 0.75f, 0.6f * vnoise (fx / 140.0f, fy / 140.0f, 21) + 0.4f * vnoise (fx / 22.0f, fy / 22.0f, 22)) * 0.20f;
                    r += (mr - r) * m; gg += (mg - gg) * m; b += (mb - b) * m;
                    const float ex = std::min ({ fx, (float) ui::W - fx, fy, (float) ui::H - fy });
                    const float edge = 1.0f - smooth (0.0f, 140.0f, ex);
                    const float v = smooth (0.35f, 0.95f, vnoise (fx / 55.0f, fy / 55.0f, 23)) * (0.03f + 0.22f * edge);
                    r += (vr - r) * v; gg += (vg - gg) * v; b += (vb - b) * v;
                    lum -= 0.05f * edge;
                }
                if (pal.flake > 0.0f && hash2 (x, y, 99) > 0.9935f)
                    lum += 0.07f * pal.flake * (0.5f + 0.5f * hash2 (x, y, 98));

                auto* px = reinterpret_cast<PixelARGB*> (row + x * bd.pixelStride);
                px->setARGB (255, (uint8) jlimit (0, 255, roundToInt (r * lum * 255.0f)),
                                  (uint8) jlimit (0, 255, roundToInt (gg * lum * 255.0f)),
                                  (uint8) jlimit (0, 255, roundToInt (b * lum * 255.0f)));
            }
        }
    }

    Graphics g (img);
    g.addTransform (AffineTransform::scale (scale));
    const float W = (float) ui::W, H = (float) ui::H;

    // panel edge: rounded bevel
    g.setColour (Colours::white.withAlpha (0.22f));
    g.drawLine (2.0f, 1.0f, W - 2.0f, 1.0f, 2.0f);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawLine (2.0f, H - 1.0f, W - 2.0f, H - 1.0f, 2.0f);
    g.setColour (Colours::black.withAlpha (0.18f));
    g.drawLine (1.0f, 0.0f, 1.0f, H, 2.0f);
    g.drawLine (W - 1.0f, 0.0f, W - 1.0f, H, 2.0f);

    // rack slots with screws
    int screwN = 0;
    for (auto p : { Point<float> (22.0f, 40.0f), Point<float> (22.0f, 560.0f), Point<float> (W - 22.0f, 40.0f), Point<float> (W - 22.0f, 560.0f) })
    {
        auto slot = Rectangle<float> (30.0f, 14.0f).withCentre (p);
        g.setColour (Colours::black.withAlpha (0.62f));
        g.fillRoundedRectangle (slot, 7.0f);
        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.5f), slot.getX(), slot.getY(), Colours::transparentBlack, slot.getX(), slot.getY() + 6.0f, false));
        g.fillRoundedRectangle (slot, 7.0f);
        g.setColour (Colours::white.withAlpha (0.18f));
        g.drawLine (slot.getX() + 6.0f, slot.getBottom() + 0.5f, slot.getRight() - 6.0f, slot.getBottom() + 0.5f, 1.0f);
        // nylon washer + screw
        g.setColour (Colour (0xff1b1b1b));
        g.fillEllipse (p.x - 9.5f, p.y - 9.5f, 19.0f, 19.0f);
        drawScrew (g, p.x, p.y, 8.0f, 0.35f + 0.6f * (float) screwN++);
    }

    // meter recesses
    for (const auto& m : geo::meter)
    {
        for (int i = 6; i > 0; --i)
        {
            g.setColour (Colours::black.withAlpha (0.045f * (float) (7 - i)));
            g.fillRoundedRectangle (m.expanded ((float) i * 0.8f).translated (0.0f, (float) i * 0.5f), 9.0f);
        }
        g.setColour (Colours::white.withAlpha (pal.lightLettering ? 0.12f : 0.4f));
        g.drawRoundedRectangle (m.expanded (2.5f).translated (0.0f, 0.8f), 8.0f, 0.8f);
    }

    // channel captions
    print (g, pal, "CHANNEL 1", { geo::meter[0].getX(), 18.0f, geo::meter[0].getWidth(), 16.0f },
           ui::font (ui::FontKind::Sans, 12.0f).withExtraKerningFactor (0.3f));
    print (g, pal, "CHANNEL 2", { geo::meter[1].getX(), 18.0f, geo::meter[1].getWidth(), 16.0f },
           ui::font (ui::FontKind::Sans, 12.0f).withExtraKerningFactor (0.3f));

    // logo
    print (g, pal, "WORKHORSE 67", geo::logo.withHeight (56.0f), ui::font (ui::FontKind::Serif, 43.0f).withExtraKerningFactor (0.06f));
    {
        const float y = 96.0f;
        print (g, pal, "VARIABLE-MU LIMITER", { geo::logo.getX(), y - 8.0f, geo::logo.getWidth(), 16.0f },
               ui::font (ui::FontKind::Sans, 12.0f).withExtraKerningFactor (0.32f));
        for (float sx : { 1.0f, -1.0f })
        {
            const float x0 = 600.0f + sx * 112.0f, x1 = 600.0f + sx * 176.0f;
            g.setColour (pal.letterEdge); g.drawLine (x0, y + 0.9f, x1, y + 0.9f, 1.2f);
            g.setColour (pal.lettering);  g.drawLine (x0, y, x1, y, 1.2f);
        }
    }
    print (g, pal, "CHARACTER", { 420.0f, 116.0f, 360.0f, 16.0f }, ui::font (ui::FontKind::Sans, 11.5f).withExtraKerningFactor (0.3f));

    // button wells (subtle) and link label
    print (g, pal, "STEREO", Rectangle<float> (90.0f, 14.0f).withCentre ({ geo::link.x, geo::row1 - 42.0f }),
           ui::font (ui::FontKind::Sans, 11.5f).withExtraKerningFactor (0.16f));

    // knob scales and labels
    for (const auto& s : knobSpecs())
    {
        // subtle seat under each knob
        if (s.style == Knob::Style::Bakelite)
        {
            g.setColour (Colours::black.withAlpha (0.10f));
            g.fillEllipse (Rectangle<float> (s.d + 6.0f, s.d + 6.0f).withCentre ({ s.cx + 1.0f, s.cy + 2.0f }));
        }
        drawScale (g, s);
    }

    // pilot lamp and power switch legends
    print (g, pal, "PILOT", Rectangle<float> (90.0f, 14.0f).withCentre ({ geo::lamp.x, geo::row2 - 36.0f }),
           ui::font (ui::FontKind::Sans, 11.5f).withExtraKerningFactor (0.16f));
    print (g, pal, "POWER", Rectangle<float> (90.0f, 14.0f).withCentre ({ geo::toggle.x, geo::row2 - 52.0f }),
           ui::font (ui::FontKind::Sans, 11.5f).withExtraKerningFactor (0.16f));
    print (g, pal, "ON",  Rectangle<float> (40.0f, 12.0f).withCentre ({ geo::toggle.x + 34.0f, geo::row2 - 26.0f }), ui::font (ui::FontKind::Condensed, 11.0f));
    print (g, pal, "OFF", Rectangle<float> (40.0f, 12.0f).withCentre ({ geo::toggle.x + 34.0f, geo::row2 + 26.0f }), ui::font (ui::FontKind::Condensed, 11.0f));

    // lamp bezel
    {
        const auto c = geo::lamp;
        Path nut;
        for (int i = 0; i < 6; ++i)
        {
            const auto p = polar (c.x, c.y, 21.0f, (float) i * kPi / 3.0f);
            if (i == 0) nut.startNewSubPath (p); else nut.lineTo (p);
        }
        nut.closeSubPath();
        DropShadow (Colours::black.withAlpha (0.45f), 5, { 1, 3 }).drawForPath (g, nut);
        g.setGradientFill (ColourGradient (Colour (0xffefefed), c.x - 16, c.y - 16, Colour (0xff595957), c.x + 16, c.y + 18, false));
        g.fillPath (nut);
        g.setColour (Colours::black.withAlpha (0.35f));
        g.strokePath (nut, PathStrokeType (0.7f));
        g.setGradientFill (ColourGradient (Colour (0xff6a6a68), c.x, c.y - 15, Colour (0xffe6e6e4), c.x, c.y + 15, false));
        g.fillEllipse (c.x - 15.0f, c.y - 15.0f, 30.0f, 30.0f);
    }

    // Humble Bexar Audio circle badge with the name printed below
    {
        const auto r = geo::badge;
        // white backing disc so the ring lettering reads on every finish
        Path disc; disc.addEllipse (r.reduced (1.2f));
        DropShadow (Colours::black.withAlpha (0.45f), 6, { 1, 3 }).drawForPath (g, disc);
        g.setColour (Colour (0xfffbfaf7));
        g.fillPath (disc);
        static const Image badge = ImageCache::getFromMemory (BinaryData::badge_png, BinaryData::badge_pngSize);
        if (badge.isValid())
        {
            g.setOpacity (1.0f);
            g.setImageResamplingQuality (Graphics::highResamplingQuality);
            g.drawImage (badge, r, RectanglePlacement::stretchToFit);
        }
        // [bear] HUMBLE BEXAR AUDIO. Silver, Olive and Aged Copper are light and mid-tone finishes: black-filled bear on all.
        const auto brandFont = ui::font (ui::FontKind::Sans, 10.5f).withExtraKerningFactor (0.22f);
        const auto textArea = bexar::drawBearBeforeLabel (g, "HUMBLE BEXAR AUDIO", brandFont,
                                                          { r.getCentreX() - 90.0f, r.getBottom() + 6.0f, 180.0f, 14.0f },
                                                          Justification::centred, false);
        print (g, pal, "HUMBLE BEXAR AUDIO", textArea, brandFont);
    }

    print (g, pal, "FINISH", { 54.0f, 538.0f, 80.0f, 14.0f }, ui::font (ui::FontKind::Sans, 10.5f).withExtraKerningFactor (0.25f), Justification::centredLeft);

    background = img;
    backgroundScale = scale;
    backgroundFinish = finish;
}

//==============================================================================
void Panel::drawReadouts (Graphics& g)
{
    const bool pw = powered();
    for (int i = 0; i < knobs.size(); ++i)
    {
        const auto& s = knobSpecs()[(size_t) i];
        if (s.scale == KnobSpec::Agc) continue;
        const auto r = readoutRect (s);
        g.setColour (Colours::white.withAlpha (ui::palette (finish).lightLettering ? 0.10f : 0.45f));
        g.drawRoundedRectangle (r.expanded (1.0f).translated (0.0f, 0.8f), 3.5f, 0.8f);
        g.setColour (Colour (0xff0b0b0a));
        g.fillRoundedRectangle (r, 3.0f);
        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.7f), r.getX(), r.getY(), Colours::transparentBlack, r.getX(), r.getY() + 5.0f, false));
        g.fillRoundedRectangle (r, 3.0f);
        g.setFont (ui::font (ui::FontKind::Condensed, 12.0f));
        g.setColour (pw ? kAmber : kAmber.withMultipliedBrightness (0.3f).withAlpha (0.7f));
        g.drawText (i < lastReadouts.size() ? lastReadouts[i] : String(), r, Justification::centred, false);
    }
}

void Panel::drawSwatches (Graphics& g)
{
    const auto& pal = ui::palette (finish);
    for (int i = 0; i < kNumFinishes; ++i)
    {
        const auto c = Point<float> (geo::swatchX[i], geo::swatchY);
        const auto& sp = ui::palette ((Finish) i);
        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillEllipse (c.x - 10.0f, c.y - 9.0f, 20.0f, 20.0f);
        ColourGradient sg (sp.paint.brighter (0.25f), c.x - 4.0f, c.y - 6.0f, sp.paint.darker (0.3f), c.x + 6.0f, c.y + 8.0f, true);
        if (sp.mottle.getAlpha() > 0) sg.addColour (0.7, sp.paint.interpolatedWith (sp.mottle, 0.35f));
        g.setGradientFill (sg);
        g.fillEllipse (c.x - 9.0f, c.y - 9.0f, 18.0f, 18.0f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawEllipse (c.x - 9.0f, c.y - 9.0f, 18.0f, 18.0f, 0.8f);
        if ((int) finish == i)
        {
            g.setColour (kAmber);
            g.drawEllipse (c.x - 12.0f, c.y - 12.0f, 24.0f, 24.0f, 2.0f);
        }
    }
    print (g, pal, finishName (finish).toUpperCase(), { 108.0f, 538.0f, 120.0f, 14.0f },
           ui::font (ui::FontKind::Condensed, 10.5f).withExtraKerningFactor (0.14f), Justification::centredLeft);
}

void Panel::paint (Graphics& g)
{
    const float phys = g.getInternalContext().getPhysicalPixelScaleFactor();
    const float want = jlimit (0.5f, 4.0f, std::ceil (phys * 4.0f) / 4.0f);
    if (background.isNull() || want != backgroundScale || finish != backgroundFinish)
        renderBackground (want);

    g.drawImageTransformed (background, AffineTransform::scale (1.0f / backgroundScale), false);

    drawReadouts (g);
    drawSwatches (g);

    // pilot jewel
    const auto c = geo::lamp;
    const bool pw = powered();
    if (pw)
    {
        g.setGradientFill (ColourGradient (Colour (0x90ff3020), c.x, c.y, Colour (0x00ff3020), c.x + 40.0f, c.y, true));
        g.fillEllipse (c.x - 40.0f, c.y - 40.0f, 80.0f, 80.0f);
    }
    ColourGradient jewel (pw ? Colour (0xffffd0b0) : Colour (0xff8a3a30), c.x - 3.0f, c.y - 4.0f,
                          pw ? Colour (0xffb01208) : Colour (0xff2a0705), c.x + 11.0f, c.y + 11.0f, true);
    jewel.addColour (0.3, pw ? Colour (0xffff3a22) : Colour (0xff5a1610));
    g.setGradientFill (jewel);
    g.fillEllipse (c.x - 11.0f, c.y - 11.0f, 22.0f, 22.0f);
    // facets
    g.setColour (Colours::white.withAlpha (pw ? 0.28f : 0.12f));
    for (int i = 0; i < 8; ++i)
    {
        const float a = (float) i * kPi / 4.0f;
        g.drawLine (Line<float> (polar (c.x, c.y, 4.0f, a), polar (c.x, c.y, 10.5f, a)), 0.6f);
    }
    Path oct;
    for (int i = 0; i < 8; ++i)
    {
        const auto p = polar (c.x, c.y, 4.5f, (float) i * kPi / 4.0f + kPi / 8.0f);
        if (i == 0) oct.startNewSubPath (p); else oct.lineTo (p);
    }
    oct.closeSubPath();
    g.strokePath (oct, PathStrokeType (0.6f));
    g.setColour (Colours::white.withAlpha (pw ? 0.75f : 0.3f));
    g.fillEllipse (c.x - 6.0f, c.y - 7.0f, 4.5f, 3.0f);
}

void Panel::showFinishMenu()
{
    PopupMenu m;
    m.addSectionHeader ("Faceplate finish");
    for (int i = 0; i < kNumFinishes; ++i)
        m.addItem (i + 1, finishName ((Finish) i), true, (int) finish == i);
    SafePointer<Panel> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                     [safe] (int r) { if (safe != nullptr && r > 0) safe->setFinish ((Finish) (r - 1), true); });
}

void Panel::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showFinishMenu(); return; }
    const auto p = e.position;
    for (int i = 0; i < kNumFinishes; ++i)
        if (p.getDistanceFrom ({ geo::swatchX[i], geo::swatchY }) < 13.0f) { setFinish ((Finish) i, true); return; }
    if (geo::logo.contains (p)) showFinishMenu();
}

//==============================================================================
WorkhorseEditor::WorkhorseEditor (WorkhorseProcessor& p)
    : AudioProcessorEditor (p), proc (p), panel (p), shownFinish (p.getFinish())
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (ui::W / 2, ui::H / 2, ui::W * 3 / 2, ui::H * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) ui::W / (double) ui::H);
    setSize (ui::W, ui::H);
    startTimerHz (30);
}

WorkhorseEditor::~WorkhorseEditor() { stopTimer(); }

void WorkhorseEditor::resized()
{
    const float s = (float) getWidth() / (float) ui::W;
    panel.setBounds (0, 0, ui::W, ui::H);
    panel.setTransform (AffineTransform::scale (s));
}

void WorkhorseEditor::timerCallback()
{
    if (proc.getFinish() != shownFinish)
    {
        shownFinish = proc.getFinish();
        panel.setFinish (shownFinish, false);
    }
    panel.tick();
}

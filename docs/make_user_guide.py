#!/usr/bin/env python3
"""Builds 'docs/Workhorse 67 User Guide.pdf'.  Needs: pip install reportlab pillow
Same structure as the Frazzler guide: install on macOS / Windows / iOS, every
control, the finishes, starting settings, troubleshooting, uninstalling."""
import os
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import inch
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.enums import TA_CENTER
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, Image,
                                Table, TableStyle, PageBreak, KeepTogether, NextPageTemplate)

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
FONTS = os.path.join(ROOT, "Resources", "fonts")
IMG = os.path.join(HERE, "images")

# Humble Bexar bear head icon, centred at the top of the cover page (Humble-Bexar-Logo-Options.md)
BEAR_ICON = os.path.join(os.path.dirname(HERE), "Resources", "logo", "humble-bexar-bear-head-icon.png")
OUT = os.path.join(HERE, "Workhorse 67 User Guide.pdf")

pdfmetrics.registerFont(TTFont("Body", os.path.join(FONTS, "LiberationSans-Regular.ttf")))
pdfmetrics.registerFont(TTFont("Body-Bold", os.path.join(FONTS, "LiberationSans-Bold.ttf")))
pdfmetrics.registerFont(TTFont("Body-Italic", os.path.join(FONTS, "LiberationSans-Italic.ttf")))
pdfmetrics.registerFont(TTFont("Title", os.path.join(FONTS, "LiberationSerif-Bold.ttf")))
pdfmetrics.registerFontFamily("Body", normal="Body", bold="Body-Bold", italic="Body-Italic", boldItalic="Body-Bold")

INK = colors.HexColor("#1f1d1a")
ACCENT = colors.HexColor("#8a4a2b")      # aged copper
MUTED = colors.HexColor("#6b665d")
RULE = colors.HexColor("#d9d3c7")
SHADE = colors.HexColor("#f4f1ea")

body = ParagraphStyle("body", fontName="Body", fontSize=10.5, leading=14.5, textColor=INK, spaceAfter=6)
small = ParagraphStyle("small", parent=body, fontSize=9, leading=12, textColor=MUTED)
h1 = ParagraphStyle("h1", fontName="Title", fontSize=22, leading=26, textColor=INK, spaceBefore=4, spaceAfter=10)
h2 = ParagraphStyle("h2", fontName="Body-Bold", fontSize=13, leading=17, textColor=ACCENT, spaceBefore=10, spaceAfter=5)
cell = ParagraphStyle("cell", parent=body, fontSize=9.5, leading=12.5, spaceAfter=0)
cellb = ParagraphStyle("cellb", parent=cell, fontName="Body-Bold")
bullet = ParagraphStyle("bullet", parent=body, leftIndent=14, bulletIndent=3, spaceAfter=3)
caption = ParagraphStyle("caption", parent=small, alignment=TA_CENTER, spaceBefore=3, spaceAfter=10)

W, H = letter
M = 0.85 * inch
CW = W - 2 * M


def page_deco(c, doc):
    c.saveState()
    c.setStrokeColor(RULE); c.setLineWidth(0.6)
    c.line(M, H - 0.6 * inch, W - M, H - 0.6 * inch)
    c.setFont("Body", 8.5); c.setFillColor(MUTED)
    c.drawString(M, H - 0.5 * inch, "Workhorse 67 User Guide")
    c.drawRightString(W - M, H - 0.5 * inch, "Humble Bexar Audio")
    c.line(M, 0.6 * inch, W - M, 0.6 * inch)
    c.drawCentredString(W / 2, 0.42 * inch, str(doc.page))
    c.restoreState()


def cover_deco(c, doc):
    c.saveState()
    c.setFillColor(ACCENT); c.rect(0, H - 0.35 * inch, W, 0.35 * inch, stroke=0, fill=1)
    c.setFont("Body", 9); c.setFillColor(MUTED)
    c.drawCentredString(W / 2, 0.55 * inch, "Version 1.1.0  ·  macOS 12.7 or later  ·  Windows 10/11  ·  iOS / iPadOS 13 or later")
    c.restoreState()


def P(t, s=body): return Paragraph(t, s)
def bullets(items): return [Paragraph(i, bullet, bulletText="•") for i in items]


def shot(name, width=CW, cap=None):
    path = os.path.join(IMG, name)
    from PIL import Image as PI
    w, h = PI.open(path).size
    out = [Image(path, width=width, height=width * h / w)]
    if cap: out.append(P(cap, caption))
    return KeepTogether(out)


def table(rows, widths, header=True):
    data = [[P(c, cellb if (header and r == 0) or (j == 0) else cell) if isinstance(c, str) else c
             for j, c in enumerate(row)] for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    st = [("VALIGN", (0, 0), (-1, -1), "TOP"),
          ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE),
          ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
          ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5)]
    if header:
        st += [("BACKGROUND", (0, 0), (-1, 0), SHADE), ("LINEBELOW", (0, 0), (-1, 0), 0.8, ACCENT)]
    t.setStyle(TableStyle(st))
    return t


story = []

# ---------------------------------------------------------------- cover
story += [Spacer(1, 0.15 * inch), Image(BEAR_ICON, width=1.05 * inch, height=1.05 * inch), Spacer(1, 0.15 * inch),
          P("WORKHORSE 67", ParagraphStyle("ct", parent=h1, fontSize=40, leading=46, alignment=TA_CENTER)),
          P("Variable-Mu Limiter", ParagraphStyle("cs", parent=h2, fontSize=16, alignment=TA_CENTER, textColor=MUTED)),
          P("User Guide", ParagraphStyle("cg", parent=body, fontSize=12, alignment=TA_CENTER, textColor=MUTED)),
          Spacer(1, 0.3 * inch), shot("silver.png"), Spacer(1, 0.2 * inch),
          Image(os.path.join(ROOT, "Resources", "badge.png"), width=1.1 * inch, height=1.1 * inch),
          P("HUMBLE BEXAR AUDIO", ParagraphStyle("cb", parent=h2, fontSize=13, alignment=TA_CENTER, textColor=INK)),
          P("AU · VST3 · AUv3 · Standalone", ParagraphStyle("cf", parent=small, alignment=TA_CENTER)),
          NextPageTemplate("normal"), PageBreak()]

# ---------------------------------------------------------------- welcome
story += [P("Welcome", h1),
          P("Workhorse 67 is a two-channel variable-mu tube limiter modelled on the behaviour of the most famous "
            "limiter of the late 1950s. Like the original, its gain reduction comes from remote-cutoff tubes that are "
            "biased towards cut-off by a feedback side-chain, so the ratio grows smoothly the harder you push it: "
            "gentle, almost invisible levelling at first, firm limiting on loud peaks. Its six Time Constant settings, "
            "including the two program-dependent ones, its DC Threshold (bias) control and its Lat/Vert (mid/side) mode "
            "follow the original unit."),
          P("A <b>Character</b> switch adds three other kinds of gain cell on top: <b>Optical</b>, <b>FET</b> and "
            "<b>Insane</b>. Every mode keeps the same controls, so you can hear the same settings through four "
            "different compressors."),
          P("What's in this guide", h2)]
story += bullets(["Installing on macOS, Windows, iPhone and iPad",
                  "Quick start", "Every control on the faceplate", "Time constants and characters in detail",
                  "Faceplate finishes", "Starting settings", "Troubleshooting and uninstalling"])
story += [P("System requirements", h2),
          table([["Platform", "Requirement", "Formats"],
                 ["macOS", "macOS 12.7 (Monterey) or later, Apple Silicon or Intel", "AU, VST3, Standalone app"],
                 ["Windows", "Windows 10 or 11, 64-bit", "VST3, Standalone app"],
                 ["iPhone / iPad", "iOS / iPadOS 13 or later", "AUv3 (GarageBand, Logic Pro for iPad, AUM, Cubasis…), Standalone app"]],
                [1.1 * inch, 2.9 * inch, CW - 4.0 * inch]),
          PageBreak()]

# ---------------------------------------------------------------- installing
story += [P("Installing", h1), P("macOS", h2)]
story += bullets([
    "Quit your DAW, then double-click <b>Workhorse67-1.1.0-macOS.pkg</b> and follow the steps. "
    "<b>Customize</b> lets you choose AU, VST3 and the user guide separately.",
    "The plug-ins go to <i>/Library/Audio/Plug-Ins/Components</i> (AU) and <i>/Library/Audio/Plug-Ins/VST3</i>. "
    "This guide goes to <i>/Applications/Humble Bexar Audio</i>.",
    "If macOS says the installer can't be opened because it is from an unidentified developer, Control-click it and "
    "choose <b>Open</b>, or open <b>System Settings → Privacy &amp; Security</b> (on macOS 12: <b>System Preferences → "
    "Security &amp; Privacy</b>) and click <b>Open Anyway</b>. A signed and notarized installer opens without this step.",
    "<b>Logic Pro:</b> open <b>Audio FX → Audio Units → Humble Bexar Audio → Workhorse 67</b>. If it isn't listed, open "
    "<b>Logic Pro → Settings → Plug-in Manager</b>, select it and click <b>Reset &amp; Rescan Selection</b>."])
story += [P("Windows", h2)]
story += bullets([
    "Close your DAW and run <b>Workhorse67-1.1.0-Windows-Setup.exe</b>. If SmartScreen warns you, click "
    "<b>More info → Run anyway</b>.",
    "The VST3 goes to <i>C:\\Program Files\\Common Files\\VST3</i>. The standalone app and this guide go to "
    "<i>C:\\Program Files\\Humble Bexar Audio\\Workhorse 67</i>, with Start menu shortcuts.",
    "Open your DAW and rescan plug-ins if it doesn't do so automatically. Look for <b>Humble Bexar Audio → Workhorse 67</b>."])
story += [P("iPhone and iPad", h2)]
story += bullets([
    "Install Workhorse 67 from TestFlight or the App Store link you were given (or build it yourself with Xcode; see the "
    "README).",
    "Open the Workhorse 67 app once. This registers the Audio Unit extension with iOS.",
    "In GarageBand, Logic Pro for iPad, AUM, Cubasis or any AUv3 host, add it as an effect: "
    "<b>Audio Units → Humble Bexar Audio → Workhorse 67</b>.",
    "Turn the device sideways: the faceplate is designed for landscape."])

story += [P("Quick start", h1)]
story += bullets([
    "Insert Workhorse 67 on a vocal, bass, drum bus or your mix bus. It starts at <b>Normal</b>, <b>Time Constant 1</b>, "
    "Threshold 5, Input Gain 0 dB.",
    "Play the track and raise <b>THRESHOLD</b> (or <b>INPUT GAIN</b>) until the needle swings 2–6 dB on loud passages.",
    "Pick a <b>TIME CONSTANT</b>: 1–2 for fast, punchy control; 3–4 for smooth levelling; 5–6 for program-dependent "
    "release that relaxes on its own.",
    "Use <b>OUTPUT</b> to match the level you had with the plug-in off. Compare with the <b>POWER</b> switch.",
    "Try the other <b>CHARACTER</b> buttons with the same settings."])
story += [PageBreak()]

# ---------------------------------------------------------------- controls
story += [P("The faceplate", h1), shot("silver.png", width=CW * 0.8, cap="Silver finish. Channel 1 on the left, Channel 2 on the right, shared controls in the centre."),
          P("The two channels are mirror images of each other. In <b>L/R</b> mode Channel 1 processes the left side and "
            "Channel 2 the right; in <b>LAT/VERT</b> mode Channel 1 processes the middle (lateral) and Channel 2 the "
            "sides (vertical). The meter faces show which is which."),
          P("Per-channel controls", h2),
          table([["Control", "Range", "What it does"],
                 ["INPUT GAIN", "−20 to +20 dB", "Level into the limiter. More input means more limiting and more tube colour."],
                 ["THRESHOLD", "0 to 10", "Side-chain gain. Higher numbers start limiting at a lower level: around +2 dBFS at 0, "
                                          "around −14 dBFS at 5 and around −30 dBFS at 10."],
                 ["TIME CONSTANT", "1 to 6", "Attack and release network (see the next page). The readout shows the times for "
                                             "the current Character."],
                 ["DC THRESHOLD", "0 to 10", "Bias of the gain cell. Low settings give a softer, wider knee and gentler ratio; "
                                             "high settings bite harder and sooner. 5 is the calibrated centre."],
                 ["GR meter", "0 to 20 dB", "Gain reduction, with a back-lit needle. The red zone starts at 10 dB."]],
                [1.25 * inch, 1.05 * inch, CW - 2.3 * inch]),
          P("Shared controls", h2),
          table([["Control", "Setting", "What it does"],
                 ["CHARACTER", "Normal, Optical, FET, Insane", "Chooses the kind of gain cell. The lit LED shows the active one."],
                 ["AGC", "L/R or LAT/VERT", "L/R limits left and right. LAT/VERT limits mid and side, so you can control the "
                                            "centre without touching the width, or the reverse."],
                 ["STEREO LINK", "on / off", "Green LED. Both channels share one control voltage so the stereo image never "
                                             "shifts. Each channel's own Threshold still feeds the shared side-chain."],
                 ["OUTPUT", "−24 to +24 dB", "Make-up gain after the limiter."],
                 ["MIX", "Dry to Wet", "Parallel limiting. Dry and wet stay time-aligned."],
                 ["POWER / PILOT", "on / off", "Bat-handle switch with a red pilot jewel. Off is a click-free bypass that "
                                               "keeps the same latency."],
                 ["FINISH", "3 swatches, bottom left", "Faceplate colour (see Finishes)."]],
                [1.25 * inch, 1.6 * inch, CW - 2.85 * inch]),
          Spacer(1, 6),
          P("<b>Knobs:</b> drag up/down or left/right. Double-click to return to the default. "
            "<b>Resizing:</b> drag the bottom-right corner; the panel scales from half size to 150 % and keeps its shape.", small),
          PageBreak()]

# ---------------------------------------------------------------- time constants & characters
story += [P("Time constants", h1),
          P("In <b>Normal</b> the six positions follow the original unit's published figures. Release times are the "
            "time constant of the network; actual recovery depends on how deep the gain reduction went."),
          table([["Position", "Attack", "Release", "Use it for"],
                 ["1", "0.2 ms", "0.3 s", "Fast, punchy peak control: drums, percussion, plucked bass."],
                 ["2", "0.2 ms", "0.8 s", "General purpose: vocals, bass, guitars."],
                 ["3", "0.4 ms", "2 s", "Smooth levelling of vocals and acoustic instruments."],
                 ["4", "0.8 ms", "5 s", "Slow, almost AGC-like levelling; mix bus and mastering."],
                 ["5", "0.4 ms", "2 s, then 10 s", "Program dependent: single peaks recover in about 2 s; "
                                                    "repeated or sustained peaks recover over about 10 s."],
                 ["6", "0.4 ms", "0.3 s, 10 s, 25 s", "Program dependent: quick recovery from short peaks, "
                                                       "much slower after sustained limiting. Natural on full mixes."]],
                [0.75 * inch, 0.75 * inch, 1.3 * inch, CW - 2.8 * inch]),
          P("The Optical, FET and Insane characters use their own six-step tables, shown on the readout under each "
            "Time Constant knob.", small),
          P("Characters", h1),
          table([["Character", "How it behaves", "Sound"],
                 ["NORMAL", "Variable-mu feedback limiter. The ratio rises with level (roughly 2:1 near threshold, "
                            "far higher on loud peaks). Times as in the table above.",
                  "Thick and smooth. Low-level detail stays open; push-pull tubes add mostly 3rd harmonic, more as gain "
                  "reduction deepens. Low end saturates gently in the input transformer."],
                 ["OPTICAL", "Electro-optical cell: 5–20 ms attack, a quick first release to about half, then a slow "
                             "tail of 0.5–15 s that remembers how hard it has been working. About 3:1.",
                  "Soft, warm and forgiving; mostly 2nd harmonic. Great on vocals and bass."],
                 ["FET", "Very fast field-effect cell: 20 µs to 0.8 ms attack, 50 ms to 1.1 s release, firm ratio "
                         "around 8:1 and a harder knee.",
                  "Bright, aggressive and present. Odd harmonics grow with level. Drums, rock vocals, room mics."],
                 ["INSANE", "Steep limiting plus a feed-forward stage that over-compresses: past the knee, louder "
                            "input comes out <i>quieter</i>. 20 µs attack, 30 ms to 1 s release, hot output stage.",
                  "Explosive pumping and heavy saturation. Drum room smash, parallel crush (use Mix), sound design."]],
                [0.95 * inch, 2.75 * inch, CW - 3.7 * inch]),
          PageBreak()]

# ---------------------------------------------------------------- finishes
story += [P("Faceplate finishes", h1),
          P("Choose a finish with the three <b>FINISH</b> swatches at the bottom left of the faceplate. The selected "
            "swatch has an amber ring and its name is shown beside the FINISH label. Right-clicking the faceplate, or "
            "clicking the WORKHORSE 67 logo, gives the same choices. All three are an <b>eggshell enamel</b>: a low-sheen "
            "painted finish with a fine orange-peel texture. The <b>Humble Bexar</b> circle badge sits at the "
            "bottom right of every finish, with HUMBLE BEXAR AUDIO printed beneath it."),
          table([["Finish", "Look", "Lettering"],
                 ["Silver (default)", "Silver-grey eggshell enamel with a faint metallic flake", "Black"],
                 ["Olive", "Olive-green eggshell enamel", "Cream"],
                 ["Aged Copper", "Copper eggshell enamel, softly darkened and mottled with age, with a hint of patina at the edges", "Cream"]],
                [1.3 * inch, 3.9 * inch, CW - 5.2 * inch]),
          Spacer(1, 8),
          shot("olive.png", width=CW * 0.7, cap="Olive (Optical character selected)"),
          shot("aged-copper.png", width=CW * 0.7, cap="Aged Copper (Insane character, stereo link on)"),
          P("The finish only changes the look. It is saved with your session, and the last finish you pick becomes "
            "the default for new instances. That default is stored in "
            "<i>~/Library/Application Support/Humble Bexar Audio/Workhorse67.settings</i> on a Mac and "
            "<i>%APPDATA%\\Humble Bexar Audio\\Workhorse67.settings</i> on Windows.", small),
          PageBreak()]

# ---------------------------------------------------------------- starting settings
story += [P("Starting settings", h1),
          table([["Source", "Settings"],
                 ["Lead vocal", "Normal or Optical, TC 2 or 3, Threshold so the needle moves 3–6 dB on loud phrases, "
                                "DC Threshold 5, Link on."],
                 ["Bass guitar", "Normal, TC 2, 4–8 dB of reduction. Raise Input Gain for more low-end tube weight."],
                 ["Drum bus", "Normal, TC 1, 2–4 dB. For more punch, FET at TC 2 with Mix around 50 %."],
                 ["Drum room smash", "Insane, TC 2, Threshold 7–9, Input +6 to +12 dB, Mix 25–40 %."],
                 ["Mix bus glue", "Normal, TC 6 (or 5), Link on, 1–2 dB of reduction, DC Threshold 4."],
                 ["Mastering, wide mix", "Normal, LAT/VERT, TC 4 or 6. Limit Channel 1 (mid) 1–2 dB and leave "
                                         "Channel 2 (side) lighter, or set Channel 2's Threshold higher to tame wide, peaky reverbs."],
                 ["Acoustic guitar", "Optical, TC 3, 2–4 dB."],
                 ["Colour only", "Threshold 0, raise Input Gain until it thickens, pull Output down to match."]],
                [1.6 * inch, CW - 1.6 * inch]),
          P("Tips", h2)]
story += bullets([
    "The needle should come back to rest between phrases. If it never returns, the release is too slow for the "
    "material: pick a lower Time Constant or turn Threshold down.",
    "DC Threshold changes the character more than the amount: lower it for gentler, more transparent levelling, raise "
    "it when you want the limiter to grab.",
    "In Lat/Vert, Link usually stays off so the mid and side work independently.",
    "Workhorse 67 runs at 2× oversampling internally and adds 49 samples of latency, which your DAW compensates "
    "automatically."])
story += [PageBreak()]

# ---------------------------------------------------------------- troubleshooting + uninstall
story += [P("Troubleshooting", h1),
          table([["Problem", "What to do"],
                 ["It doesn't show up in Logic", "Logic Pro → Settings → Plug-in Manager, select Workhorse 67, Reset & Rescan "
                                                 "Selection. Make sure the AU was selected in the installer's Customize step."],
                 ["It doesn't show up in another DAW", "Rescan plug-ins and check that the DAW scans the standard VST3 folder "
                                                      "(macOS /Library/Audio/Plug-Ins/VST3, Windows C:\\Program Files\\Common Files\\VST3)."],
                 ["macOS blocks the installer", "Control-click → Open, or Privacy & Security → Open Anyway (see Installing)."],
                 ["Windows SmartScreen warning", "More info → Run anyway."],
                 ["No sound / the meter doesn't move", "Check the POWER switch and pilot lamp. With Threshold at 0 and low "
                                                       "input there is little or no gain reduction: that is normal."],
                 ["It pumps too much", "Lower Threshold, choose a slower Time Constant, lower DC Threshold, turn Link off, "
                                       "or use Mix."],
                 ["It distorts on bass", "Fast settings (TC 1, FET, Insane) follow the waveform of low notes on purpose. "
                                         "Use TC 2–4 or lower Input Gain."],
                 ["It doesn't appear in an iOS host", "Open the Workhorse 67 app once, then restart the host app."]],
                [2.0 * inch, CW - 2.0 * inch]),
          P("Uninstalling", h1),
          P("<b>macOS:</b> quit your DAW and delete these, then empty the Trash:"),
          table([["What", "Where"],
                 ["Audio Unit", "/Library/Audio/Plug-Ins/Components/Workhorse 67.component"],
                 ["VST3", "/Library/Audio/Plug-Ins/VST3/Workhorse 67.vst3"],
                 ["User guide", "/Applications/Humble Bexar Audio/Workhorse 67 User Guide.pdf"],
                 ["Saved default finish", "~/Library/Application Support/Humble Bexar Audio/Workhorse67.settings"]],
                [1.6 * inch, CW - 1.6 * inch]),
          Spacer(1, 6),
          P("<b>Windows:</b> Settings → Apps → Installed apps → <b>Workhorse 67 (Humble Bexar Audio)</b> → Uninstall, or use "
            "<b>Uninstall Workhorse 67</b> in the Start menu. The saved default finish is in "
            "%APPDATA%\\Humble Bexar Audio\\Workhorse67.settings."),
          P("<b>iPhone and iPad:</b> press and hold the Workhorse 67 app icon and choose <b>Remove App</b>. This also "
            "removes the Audio Unit."),
          Spacer(1, 14),
          P("Workhorse 67 is an independent design by Humble Bexar Audio. It is not affiliated with, endorsed by or "
            "connected to the makers of the hardware that inspired it, and all trademarks belong to their owners.", small)]

doc = BaseDocTemplate(OUT, pagesize=letter, leftMargin=M, rightMargin=M, topMargin=0.85 * inch,
                      bottomMargin=0.85 * inch, title="Workhorse 67 User Guide", author="Humble Bexar Audio")
frame = Frame(M, 0.8 * inch, CW, H - 1.65 * inch, id="f")
doc.addPageTemplates([PageTemplate(id="cover", frames=[frame], onPage=cover_deco),
                      PageTemplate(id="normal", frames=[frame], onPage=page_deco)])
doc.build(story)
print("Wrote", OUT)

#pragma once
#include "effects/VerityQuiz.h"
#include <QDialog>

namespace te {
// Verity's question in the look of the settings window. Choosing answer i finishes the dialog
// with i + 10, so answers never collide with QDialog's Accepted and Rejected. A lime bar runs
// down for the seconds left to answer.
QDialog* createVerityPrompt(const VerityQuestion& question, float secondsLeft, float totalSeconds);
// Registers the fonts of the panel ahead of time, so the first question does not stall a frame.
void loadPromptFonts();
}

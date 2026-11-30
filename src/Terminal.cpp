#include "Game.h"
#include "Cinematics.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace {
constexpr float Connected = 0.5f;
constexpr float Ready = 1.15f;
constexpr float Verified = 0.38f;
constexpr float Transfer = 1.3f;
constexpr int TemporalAnswer = 21;
constexpr char HorizonAnswer[] = "event horizon";
constexpr Rectangle VerifyButton{974, 526, 183, 44};
constexpr Rectangle BackupButton{868, 577, 290, 36};
constexpr Rectangle ReplayButton{130, 583, 232, 41};
constexpr Rectangle ReturnButton{843, 583, 310, 41};
constexpr float MorseUnit = 0.18f;
const char* const MorseSignals[]{".----", "./...."};
const char* const Digits[]{"-----",".----","..---","...--","....-",".....",
                           "-....","--...","---..","----."};
const char* const Letters[]{".-","-...","-.-.","-..",".","..-.","--.","....","..",".---",
                            "-.-",".-..","--","-.","---",".--.","--.-",".-.","...","-",
                            "..-","...-",".--","-..-","-.--","--.."};
constexpr Color Black{4, 5, 10, 255}, Teal{159, 225, 203, 255}, Green{93, 202, 165, 255};
constexpr Color Amber{232, 145, 58, 255}, Red{226, 75, 74, 255}, Cream{244, 232, 210, 255};
constexpr Color Muted{143, 163, 184, 255}, Grid{28, 55, 60, 255}, Panel{9, 17, 23, 255};

// Lowercase letters and reduce a run of spaces or hyphens to one separator.
bool IsHorizonAnswer(const char* input) {
    char normalized[33]{};
    int length = 0;
    bool separator = false;
    for (int i = 0; input[i] != '\0'; ++i) {
        char c = input[i];
        if (c == ' ' || c == '-') {
            if (length > 0) separator = true;
            continue;
        }
        if (separator) normalized[length++] = ' ';
        separator = false;
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        normalized[length++] = c;
    }
    return std::strcmp(normalized, HorizonAnswer) == 0 ||
           std::strcmp(normalized, "eventhorizon") == 0 ||
           std::strcmp(normalized, "the event horizon") == 0;
}

void TerminalText(const Cinematics* cinema, const char* text, float x, float y, float size,
                  Color color, Cinematics::FontRole role = Cinematics::Body) {
    const Font font = cinema == nullptr ? GetFontDefault() : cinema->GetFont(role);
    DrawTextEx(font, text, {x, y}, size, 1, color);
}

// Keep the line's footprint fixed while the trailing telemetry resolves.
void ResearchLine(const Cinematics* cinema, const char* text, int y, float decoded, int seed) {
    char line[90]{};
    const int length = static_cast<int>(std::strlen(text));
    for (int i = 0; i < length && i < 89; ++i) {
        line[i] = text[i];
        if (i >= decoded * length && text[i] != ' ') {
            const char symbols[] = "#/01+";
            line[i] = symbols[(i + seed) % 5];
        }
    }
    TerminalText(cinema, line, 661, static_cast<float>(y), 19, Cream);
}

void TemporalGraph(const Cinematics* cinema, float age, bool solved) {
    constexpr int x = 177, y = 441, width = 376, height = 192;
    for (int i = 0; i <= 6; ++i) {
        const int px = x + width * i / 6;
        const int py = y - height * i / 6;
        DrawLine(px, y - height, px, y, Grid);
        DrawLine(x, py, x + width, py, Grid);
        if (i % 2 == 0 || i == 6) {
            TerminalText(cinema, TextFormat("%d", i * 5), px - 8, y + 8, 13, Muted, Cinematics::Mono);
        }
    }
    TerminalText(cinema, "35", x - 27, y - height - 6, 13, Muted, Cinematics::Mono);
    TerminalText(cinema, "0", x - 20, y - 6, 13, Muted, Cinematics::Mono);
    TerminalText(cinema, "EARTH ELAPSED / YEARS", 151, 215, 15, Teal, Cinematics::Mono);
    TerminalText(cinema, "LOCAL ELAPSED / MINUTES", 322, 473, 14, Teal, Cinematics::Mono);
    const float first = 12.0f / 30, last = 24.0f / 30, target = 18.0f / 30;
    DrawLineEx({x, y}, {x + width * first, y - height * first}, 2, Teal);
    DrawLineEx({x + width * last, y - height * last}, {x + width, y - height}, 2, Teal);
    DrawRectangleRec({x + width * first, y - height, width * (last - first), height}, Fade(Amber, 0.1f));
    const int marker = x + static_cast<int>(width * target);
    DrawLine(marker, y - height, marker, y, Amber);
    if (solved) {
        DrawLineEx({x + width * first, y - height * first}, {x + width * last, y - height * last}, 2, Green);
        DrawCircle(marker, y - static_cast<int>(height * target), 5, Green);
    }
    const int scan = x + static_cast<int>(std::fmod(age * 39, width));
    DrawLine(scan, y - height, scan, y, Fade(Teal, 0.42f));
    TerminalText(cinema, "REFERENCE    60 LOCAL MIN = 70 EARTH YEARS", 143, 503, 15, Teal, Cinematics::Mono);
}

void HorizonGraph(const Cinematics* cinema, float age, bool solved) {
    constexpr Vector2 center{349, 330};
    for (int x = 147; x <= 603; x += 24) DrawLine(x, 240, x, 450, Grid);
    for (int y = 242; y <= 451; y += 24) DrawLine(145, y, 604, y, Grid);
    DrawEllipse(349, 331, 105, 22, Fade(Amber, 0.24f));
    DrawRing(center, 57, 64, 206, 334, 44, Fade(Amber, 0.82f));
    DrawRing(center, 51, 58, 210, 330, 44, Fade(Amber, 0.44f));
    DrawCircleV(center, 48, Black);
    DrawRing(center, 47, 49, 0, 360, 48, Fade(Teal, 0.87f));
    DrawEllipseLines(349, 338, 95, 13, Fade(Amber, 0.85f));
    const Vector2 start{155, 275}, bend{231, 399}, end{301, 325};
    Vector2 previous = start;
    for (int i = 1; i <= 22; ++i) {
        const Vector2 point = cfx::Bezier(start, bend, end, i / 22.0f);
        if (i % 2 == 0) DrawLineEx(previous, point, 1, Muted);
        previous = point;
    }
    const float cycle = std::fmod(age, 5.0f);
    const Vector2 probe = cfx::Bezier(start, bend, end, cfx::Ease(cfx::Win(cycle, 0, 3.6f)));
    if (cycle < 3.65f) {
        cfx::Begin2D();
        cfx::Shuttle(age, probe.x, probe.y, 0.05f, 0.36f, 1, 0.4f);
        cfx::End2D();
    }
    DrawLine(400, 324, 441, 298, Amber);
    TerminalText(cinema, solved ? "EVENT HORIZON" : "UNCLASSIFIED", 447, 280, 15, Amber, Cinematics::Mono);
    TerminalText(cinema, "RECOVERED SIGNAL / PROBE DESCENT", 148, 473, 14, Teal, Cinematics::Mono);
    Vector2 old{151, 515};
    for (int i = 1; i < 150; ++i) {
        const float strength = i < 105 && cycle < 3.65f ? 1.0f : 0.0f;
        const Vector2 point{151.0f + 3 * i,
                            515 + strength * 13 * std::sin(i * .32f - age * 8) * std::sin(i * .14f)};
        DrawLineEx(old, point, 1, i < 105 ? Teal : Amber);
        old = point;
    }
    TerminalText(cinema, "SIGNAL TERMINATED", 452, 534, 14, Amber, Cinematics::Mono);
}
}

bool Game::ControlRequirementsMet() const {
    return cards_[0] && cards_[1] && ciphers_[0].solved && ciphers_[1].solved;
}

bool Game::TerminalSolved() const {
    if (activeTerminal_ == Control) return extractionAuthorized_;
    return (activeTerminal_ == Servers || activeTerminal_ == Security) &&
           ciphers_[activeTerminal_ - Servers].solved;
}

void Game::CloseBackupReceiver() {
    backupReceiver_ = morsePlaying_ = morseLit_ = false;
    morsePulse_ = 0;
    morseRemaining_ = 0;
    morseIndex_ = 0;
}

void Game::StartMorse() {
    if (morsePlaying_) return;
    morseIndex_ = 0;
    morseRevealed_[activeTerminal_ - Servers] = 0;
    morseRemaining_ = 0;
    morseLit_ = false;
    morsePlaying_ = true;
    UpdateMorse(0);
}

// Advance at most one phase per frame so a slow frame cannot drop a symbol.
void Game::UpdateMorse(float deltaTime) {
    if (!morsePlaying_) return;
    morseRemaining_ -= deltaTime;
    if (morseRemaining_ > 0) return;
    const int cipher = activeTerminal_ - Servers;
    const char* signal = MorseSignals[cipher];
    if (!morseLit_) {
        morseLit_ = true;
        morsePulse_ = signal[morseIndex_];
        morseRemaining_ = MorseUnit * (morsePulse_ == '-' ? 3 : 1);
        morseRevealed_[cipher] = morseIndex_ + 1;
        return;
    }

    morseLit_ = false;
    morsePulse_ = 0;
    ++morseIndex_;
    if (signal[morseIndex_] == '\0') {
        morsePlaying_ = false;
        return;
    }
    morseRemaining_ = MorseUnit;
    if (signal[morseIndex_] == '/') {
        ++morseIndex_;
        morseRevealed_[cipher] = morseIndex_;
        morseRemaining_ = 3 * MorseUnit;
    }
}

void Game::CloseTerminal() {
    CloseBackupReceiver();
    if (activeTerminal_ != NoTerminal) {
        const int keys[]{KEY_W, KEY_A, KEY_S, KEY_D, KEY_Q, KEY_E, KEY_M, KEY_SPACE, KEY_LEFT_SHIFT};
        for (int key : keys) if (IsKeyDown(key)) terminalInputHeld_ = true;
    }
    activeTerminal_ = nearbyTerminal_ = NoTerminal;
    terminalLength_ = 0;
    terminalInput_[0] = '\0';
    terminalAge_ = verificationAge_ = 0;
    terminalFeedback_ = NoFeedback;
    lastDeduction_ = 0;
}

void Game::ApplyAuthenticationPenalty() {
    lastDeduction_ = std::min(15.0, timeRemaining_);
    timeRemaining_ -= lastDeduction_;
    purgeDeducted_ += lastDeduction_;
    ++incorrectSubmissions_;
    if (timeRemaining_ <= 0) {
        defeatReason_ = TimeExpired;
        EndMission(Defeat);
    }
}

void Game::UpdateTerminal(float deltaTime, int terminalKey) {
    if (IsResearchLog(activeTerminal_)) {
        while (GetCharPressed() != 0) {}
        return;
    }
    const bool backupKey = terminalKey == KEY_F1 || IsKeyPressed(KEY_F1);
    const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const Vector2 mouse = GetMousePosition();
    if (backupReceiver_) {
        while (GetCharPressed() != 0) {}
        if (click && CheckCollisionPointRec(mouse, ReturnButton)) {
            CloseBackupReceiver();
        } else if (!morsePlaying_ && (backupKey || (click && CheckCollisionPointRec(mouse, ReplayButton)))) {
            StartMorse();
        } else {
            UpdateMorse(deltaTime);
        }
        return;
    }
    const float step = std::min(deltaTime, 0.05f);
    terminalAge_ += step;
    verificationAge_ += step;
    if ((activeTerminal_ == Servers || activeTerminal_ == Security) && !TerminalSolved() &&
        terminalAge_ >= Ready && (terminalFeedback_ == NoFeedback || verificationAge_ >= Verified) &&
        (backupKey || (click && CheckCollisionPointRec(mouse, BackupButton)))) {
        backupReceiver_ = true;
        if (morseRevealed_[activeTerminal_ - Servers] == 0) StartMorse();
        while (GetCharPressed() != 0) {}
        return;
    }
    const bool submit = terminalKey == KEY_ENTER || terminalKey == KEY_KP_ENTER ||
                        IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) ||
                        (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                         CheckCollisionPointRec(GetMousePosition(), VerifyButton));
    if (terminalAge_ < Ready) {
        if (submit || terminalKey == KEY_SPACE || IsKeyPressed(KEY_SPACE)) terminalAge_ = Ready;
        while (GetCharPressed() != 0) {}
        return;
    }
    if (TerminalSolved() || (terminalFeedback_ != NoFeedback && verificationAge_ < Verified)) {
        while (GetCharPressed() != 0) {}
        return;
    }
    if ((terminalKey == KEY_BACKSPACE || IsKeyPressed(KEY_BACKSPACE)) && terminalLength_ > 0) {
        terminalInput_[--terminalLength_] = '\0';
    }
    const int limit = activeTerminal_ == Servers ? 2 : activeTerminal_ == Control ? 4 : TerminalInputLimit;
    for (int c = GetCharPressed(); c != 0; c = GetCharPressed()) {
        const bool letters = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == ' ' || c == '-';
        if (terminalLength_ < limit && (activeTerminal_ == Security ? letters : c >= '0' && c <= '9')) {
            terminalInput_[terminalLength_++] = static_cast<char>(c);
            terminalInput_[terminalLength_] = '\0';
        }
    }
    if (!submit || terminalLength_ == 0) return;
    if (activeTerminal_ != Security && terminalLength_ != limit) return;
    if (activeTerminal_ == Control && !ControlRequirementsMet()) return;

    bool correct = false;
    if (activeTerminal_ == Servers) {
        correct = (terminalInput_[0] - '0') * 10 + terminalInput_[1] - '0' == TemporalAnswer;
    } else if (activeTerminal_ == Security) {
        int first = 0;
        while (terminalInput_[first] == ' ') ++first;
        if (terminalInput_[first] == '\0') return;
        correct = IsHorizonAnswer(terminalInput_);
    } else {
        char combined[5];
        for (int i = 0; i < 2; ++i) {
            combined[2 * i] = static_cast<char>('0' + ciphers_[i].fragment / 10);
            combined[2 * i + 1] = static_cast<char>('0' + ciphers_[i].fragment % 10);
        }
        combined[4] = '\0';
        correct = std::strcmp(combined, terminalInput_) == 0;
    }

    terminalLength_ = 0;
    terminalInput_[0] = '\0';
    verificationAge_ = 0;
    if (!correct) {
        terminalFeedback_ = Rejected;
        ApplyAuthenticationPenalty();
        return;
    }
    terminalFeedback_ = Accepted;
    if (activeTerminal_ == Control) {
        extractionAuthorized_ = true;
        accessMessage_ = "Experiment 42 recovered. Extraction authorized.";
        accessMessageTime_ = 3;
    } else {
        ciphers_[activeTerminal_ - Servers].solved = true;
    }
}

void Game::DrawTerminal() const {
    if (IsResearchLog(activeTerminal_)) {
        DrawResearchLog();
        return;
    }
    const Cinematics* font = cinematics_;
    const bool temporal = activeTerminal_ == Servers;
    const bool horizon = activeTerminal_ == Security;
    const bool control = activeTerminal_ == Control;
    const bool checking = terminalFeedback_ != NoFeedback && verificationAge_ < Verified;
    const bool solved = TerminalSolved() && !checking;
    const float decoded = cfx::Win(terminalAge_, Connected, Ready);
    const float transfer = cfx::Win(verificationAge_, Verified, Verified + Transfer);
    const bool transferring = control && solved && terminalFeedback_ == Accepted && transfer < 1;
    const char* node = temporal ? "SERVERS" : horizon ? "SECURITY" : "CONTROL";
    const char* title = temporal ? "TEMPORAL DISCREPANCY" : horizon ? "THE POINT OF NO RETURN" : "EXPERIMENT 42 // CLASSIFIED ARCHIVE";
    const char* record = temporal ? "CLASSIFIED RECORD // EXPERIMENT 38" :
                         horizon ? "CLASSIFIED RECORD // ACHERON DESCENT" : "AUTHORIZATION REQUIRED";

    DrawRectangle(0, 0, 1280, 720, Fade(Black, .76f));
    DrawRectangle(96, 45, 1088, 630, Black);
    DrawRectangleLines(96, 45, 1088, 630, Grid);
    DrawRectangle(96, 45, 1088, 2, Teal);
    TerminalText(font, "CHRONOS OS", 120, 62, 35, Teal, Cinematics::Heading);
    TerminalText(font, "SECURE RESEARCH ENVIRONMENT", 121, 105, 13, Muted, Cinematics::Mono);
    TerminalText(font, TextFormat("PROJECT CHRONOS // %s", node), 415, 74, 16, Teal, Cinematics::Mono);
    const bool connected = terminalAge_ >= Connected;
    DrawCircle(422, 109, 4, connected ? Green : Amber);
    TerminalText(font, connected ? "CONNECTION ESTABLISHED" : "TUNING SECURE CHANNEL", 436, 101, 14,
                 connected ? Green : Amber, Cinematics::Mono);
    if (font != nullptr) {
        // The same mission values as the gameplay HUD, placed inside this interface.
        const int seconds = SecondsRemaining();
        TerminalText(font, "PURGE", 927, 62, 13, Muted, Cinematics::Mono);
        TerminalText(font, "EARTH TIME", 1041, 62, 13, Muted, Cinematics::Mono);
        TerminalText(font, TextFormat("%02d:%02d", seconds / 60, seconds % 60), 927, 80, 25, TimerColor(), Cinematics::Mono);
        const std::string earth = cfx::EarthTime(elapsedGameplay_);
        TerminalText(font, earth.c_str(), 1041, 80, 23, Teal, Cinematics::Mono);
    }
    DrawRectangle(120, 132, 1038, 1, Grid);
    if (backupReceiver_) {
        DrawBackupReceiver();
        return;
    }
    TerminalText(font, title, 121, 148, control ? 24 : 27, Cream, Cinematics::Heading);
    TerminalText(font, control && solved ? "PURGE SEQUENCE IRREVERSIBLE" : record, 122, 180, 14, Amber, Cinematics::Mono);
    TerminalText(font, checking ? "VERIFYING" : solved ? "AUTHENTICATED" : "AUTHENTICATION PENDING",
                 920, 177, 14, solved ? Green : Muted, Cinematics::Mono);
    DrawRectangle(120, 211, 505, 357, Panel);
    DrawRectangleLines(120, 211, 505, 357, Grid);
    DrawRectangle(641, 211, 517, 357, Panel);
    DrawRectangleLines(641, 211, 517, 357, Grid);

    if (temporal) {
        TemporalGraph(font, terminalAge_, solved);
        TerminalText(font, "EXPOSURE  00:18:00", 145, 534, 15, Teal, Cinematics::Mono);
        TerminalText(font, solved ? "EARTH  21 YEARS" : "EARTH  ?? YEARS", 405, 534, 15, Amber, Cinematics::Mono);
        TerminalText(font, "RECOVERED RESEARCH RECORD", 661, 233, 15, Teal, Cinematics::Mono);
        ResearchLine(font, "A Chronos researcher departed Earth shortly after", 269, decoded, 1);
        ResearchLine(font, "the birth of his daughter. He spent only 18 minutes", 296, decoded, 2);
        ResearchLine(font, "within Acheron's temporal field before returning.", 323, decoded, 4);
        ResearchLine(font, "The Earth-side clock record has been corrupted.", 365, decoded, 1);
        ResearchLine(font, "How many Earth years passed during that exposure?", 392, decoded, 3);
        ResearchLine(font, "Exclude travel time.", 419, decoded, 0);
    } else if (horizon) {
        TerminalText(font, "ACHERON / TELEMETRY RECONSTRUCTION", 146, 219, 14, Teal, Cinematics::Mono);
        HorizonGraph(font, terminalAge_, solved);
        TerminalText(font, "RECOVERED FINAL TRANSMISSION", 661, 233, 15, Teal, Cinematics::Mono);
        ResearchLine(font, "\"The instruments are still operational. There is", 269, decoded, 0);
        ResearchLine(font, "no physical surface ahead of us. But once we", 296, decoded, 3);
        ResearchLine(font, "cross this boundary, not even light will be able", 323, decoded, 4);
        ResearchLine(font, "to carry our signal back to the outside universe.\"", 350, decoded, 1);
        if (!solved) ResearchLine(font, "Identify the gravitational boundary.", 407, decoded, 2);
        else {
            TerminalText(font, "CLASSIFICATION VERIFIED // EVENT HORIZON", 661, 388, 16, Green, Cinematics::Mono);
            TerminalText(font, "Beyond this boundary, signals cannot escape", 661, 417, 19, Cream);
            TerminalText(font, "to the distant universe.", 661, 444, 19, Cream);
        }
    } else {
        TerminalText(font, "AUTHORIZATION DEPENDENCIES", 145, 232, 17, Teal, Cinematics::Mono);
        const char* labels[]{"ACCESS CARD A", "ACCESS CARD B", "01  TEMPORAL FRAGMENT", "02  HORIZON FRAGMENT"};
        for (int i = 0; i < 4; ++i) {
            const int y = 283 + i * 54;
            DrawLine(145, y + 32, 602, y + 32, Grid);
            TerminalText(font, labels[i], 145, static_cast<float>(y), 17, Cream, Cinematics::Mono);
            const bool present = i < 2 ? cards_[i] : ciphers_[i - 2].solved;
            const char* status = "MISSING";
            if (present) status = i < 2 ? "PRESENT" : TextFormat("%02d", ciphers_[i - 2].fragment);
            TerminalText(font, status, 485, static_cast<float>(y), 17, present ? Green : Amber, Cinematics::Mono);
        }
        TerminalText(font, "ORDER  TEMPORAL THEN HORIZON", 145, 520, 16, Teal, Cinematics::Mono);
        TerminalText(font, "EXPERIMENT 42 // WRAITH SUIT LINK", 661, 233, 16, Teal, Cinematics::Mono);
        if (!solved) {
            TerminalText(font, "Both cards and fragments are required.", 661, 285, 20, Cream);
            TerminalText(font, ControlRequirementsMet() ? "Enter the combined four-digit authorization." :
                         "Recover all items marked MISSING to proceed.", 661, 319, 20, Cream);
            TerminalText(font, "Archive recovery does not halt Protocol Zero.", 661, 381, 19, Muted);
        } else {
            const float progress = transferring ? transfer : 1;
            const int blocks = static_cast<int>(20 * progress);
            TerminalText(font, transferring ? "ARCHIVE TRANSFER IN PROGRESS" : "EXPERIMENT 42 RECOVERED",
                         661, 308, 22, Green, Cinematics::Heading);
            for (int i = 0; i < 20; ++i) DrawRectangle(661 + 23 * i, 359, 18, 18, i < blocks ? Green : Grid);
            TerminalText(font, TextFormat("%d%% // WRAITH SUIT", static_cast<int>(100 * progress)), 661, 394, 17, Teal, Cinematics::Mono);
            if (!transferring) TerminalText(font, "EXTRACTION AUTHORIZED", 661, 437, 22, Green, Cinematics::Heading);
        }
    }

    if (!solved) {
        TerminalText(font, temporal ? "RECONSTRUCT EARTH YEARS" : horizon ? "SCIENTIFIC CLASSIFICATION" : "FOUR-DIGIT AUTHORIZATION",
                     661, 494, 15, Teal, Cinematics::Mono);
        DrawRectangle(661, 526, 301, 43, Black);
        DrawRectangleLines(661, 526, 301, 43, checking ? Amber : Grid);
        const float inputSize = horizon ? 13 : 24;
        TerminalText(font, terminalInput_, 673, horizon ? 539 : 532, inputSize, Cream, Cinematics::Mono);
        const Font inputFont = font == nullptr ? GetFontDefault() : font->GetFont(Cinematics::Mono);
        const float cursor = MeasureTextEx(inputFont, terminalInput_, inputSize, 1).x;
        if (!checking && terminalAge_ >= Ready && std::fmod(terminalAge_, 1) < .6f) {
            DrawRectangle(674 + static_cast<int>(cursor), 537, 2, 18, Teal);
        }
        const bool hover = CheckCollisionPointRec(GetMousePosition(), VerifyButton);
        DrawRectangleRec(VerifyButton, Fade(Teal, hover ? .18f : .06f));
        DrawRectangleLinesEx(VerifyButton, 1, hover ? Teal : Grid);
        TerminalText(font, checking ? "VERIFYING..." : "VERIFY", 997, 538, 17, Teal, Cinematics::Mono);
    } else if (!control) {
        const int fragment = ciphers_[activeTerminal_ - Servers].fragment;
        TerminalText(font, "RECOVERED AUTHORIZATION FRAGMENT", 661, 480, 15, Green, Cinematics::Mono);
        TerminalText(font, TextFormat("%02d", fragment), 661, 510, 39, Green, Cinematics::Mono);
        TerminalText(font, temporal ? "01 / TEMPORAL" : "02 / HORIZON", 765, 535, 15, Muted, Cinematics::Mono);
    }

    const bool pulse = terminalFeedback_ != NoFeedback && verificationAge_ < 1.5f;
    if (pulse) {
        const Color feedback = checking ? Amber : terminalFeedback_ == Accepted ? Green : Red;
        DrawLine(120, 211 + static_cast<int>(350 * cfx::Win(verificationAge_, 0, Verified)), 1158,
                 211 + static_cast<int>(350 * cfx::Win(verificationAge_, 0, Verified)), Fade(feedback, .45f));
        if (!checking && terminalFeedback_ == Rejected) {
            for (int i = 0; i < 4; ++i) {
                const int y = 216 + static_cast<int>(cfx::Hash(i + std::floor(verificationAge_ * 24)) * 340);
                DrawRectangle(121, y, 1035, 2, Fade(Red, .24f * (1 - verificationAge_ / 1.5f)));
            }
            TerminalText(font, TextFormat("AUTHENTICATION REJECTED  //  PURGE ACCELERATED  //  -%.2f s", lastDeduction_),
                         121, 591, 16, Red, Cinematics::Mono);
        } else if (!checking) {
            TerminalText(font, "AUTHENTICATION ACCEPTED", 121, 591, 16, Green, Cinematics::Mono);
        }
    }
    DrawLine(120, 625, 1158, 625, Grid);
    if ((temporal || horizon) && !TerminalSolved() && !checking && terminalAge_ >= Ready) {
        DrawRectangleLinesEx(BackupButton, 1, Grid);
        TerminalText(font, "F1  RECOVER BACKUP SIGNAL", 882, 585, 15, Teal, Cinematics::Mono);
    }
    TerminalText(font, decoded < 1 ? "ENTER / SPACE  REVEAL RECORD" : "ENTER  VERIFY   BACKSPACE  DELETE",
                 121, 639, 15, Muted, Cinematics::Mono);
    TerminalText(font, "ESC  DISCONNECT", 990, 639, 15, Teal, Cinematics::Mono);
    if (!connected) {
        DrawRectangle(120, 212, 1038, 356, Fade(Black, 1 - .65f * cfx::Win(terminalAge_, 0, Connected)));
        DrawLine(121, 216 + static_cast<int>(342 * terminalAge_ / Connected),
                 1157, 216 + static_cast<int>(342 * terminalAge_ / Connected), Teal);
        TerminalText(font, TextFormat("ESTABLISHING LINK // %s", node), 450, 369, 19, Teal, Cinematics::Mono);
    }
}

void Game::DrawBackupReceiver() const {
    const Cinematics* font = cinematics_;
    const bool temporal = activeTerminal_ == Servers;
    const int cipher = activeTerminal_ - Servers;
    TerminalText(font, "BACKUP SIGNAL RECEIVER", 121, 150, 27, Cream, Cinematics::Heading);
    TerminalText(font, temporal ? "SERVERS // EMERGENCY CHANNEL" : "SECURITY // EMERGENCY CHANNEL",
                 121, 184, 15, Muted, Cinematics::Mono);
    DrawRectangle(120, 218, 490, 339, Panel);
    DrawRectangle(628, 218, 530, 339, Panel);
    DrawRectangleLines(120, 218, 490, 339, Grid);
    DrawRectangleLines(628, 218, 530, 339, Grid);
    TerminalText(font, "RECEIVER / CHRONOS BACKUP", 144, 241, 16, Teal, Cinematics::Mono);
    DrawCircle(153, 287, 8, morseLit_ ? Amber : Grid);
    TerminalText(font, morsePlaying_ ? "RECEIVING" : "PLAYBACK STOPPED", 175, 277, 16, Teal, Cinematics::Mono);
    char signal[12]{};
    int length = 0;
    for (int i = 0; i < morseRevealed_[cipher]; ++i) {
        const char symbol = MorseSignals[cipher][i];
        if (symbol == '/') signal[length++] = ' ';
        signal[length++] = symbol;
        if (symbol == '/') signal[length++] = ' ';
    }
    TerminalText(font, signal, 143, 312, 42, Amber, Cinematics::Mono);
    const bool complete = MorseSignals[cipher][morseRevealed_[cipher]] == '\0' && !morsePlaying_;
    if (complete) {
        TerminalText(font, temporal ? "PARTIAL NUMERICAL TELEMETRY RECOVERED" :
                     "PARTIAL SCIENTIFIC CLASSIFICATION RECOVERED", 144, 387, 14, Green, Cinematics::Mono);
        TerminalText(font, temporal ? "The final digit of the corrupted timestamp has\nbeen recovered from the emergency transmission." :
                     "Only the initial characters of the original\nclassification survived signal corruption.",
                     144, 422, 18, Cream);
    } else {
        TerminalText(font, "Partial data is shown as the signal arrives.", 144, 417, 18, Muted);
    }
    TerminalText(font, "MORSE DECODING REFERENCE", 651, 242, 17, Teal, Cinematics::Mono);
    TerminalText(font, "Short pulses are dots. Long pulses are dashes.", 651, 275, 17, Cream);
    const int columns = temporal ? 2 : 4;
    const int count = temporal ? 10 : 26;
    for (int i = 0; i < count; ++i) {
        const int x = 652 + (i % columns) * (temporal ? 233 : 120);
        const int y = 316 + (i / columns) * 31;
        const char label = static_cast<char>((temporal ? '0' : 'A') + i);
        TerminalText(font, TextFormat("%c  %s", label, temporal ? Digits[i] : Letters[i]),
                     static_cast<float>(x), static_cast<float>(y), 17, Cream, Cinematics::Mono);
    }
    DrawRectangleLinesEx(ReplayButton, 1, Grid);
    DrawRectangleLinesEx(ReturnButton, 1, Grid);
    TerminalText(font, morsePlaying_ ? "SIGNAL IN PROGRESS" : "F1  REPLAY SIGNAL", 145, 595,
                 16, morsePlaying_ ? Muted : Teal, Cinematics::Mono);
    TerminalText(font, "ESC  RETURN TO RESEARCH RECORD", 856, 595, 15, Teal, Cinematics::Mono);
    TerminalText(font, "BACKUP CHANNEL / LIVE SESSION", 130, 642, 14, Muted, Cinematics::Mono);
}

void Game::DrawResearchLog() const {
    struct Record { const char* id; const char* title; const char* body; };
    static constexpr Record records[]{
        {"LOG 041 / LABORATORY", "PROJECT CHRONOS // EXPERIMENTAL RECORD",
         "Forty-one attempts. Forty-one failures. Today, for the first time, the field remained\nstable. Experiment 42 may be the beginning of something greater than any of us imagined."},
        {"LOG 017 / MAINTENANCE", "ENGINEERING // PRIVATE RECORD",
         "AEGIS received an encrypted directive outside the station's normal command network.\nThe researchers weren't informed. Whatever it contains, someone wanted it hidden from us."},
        {"LOG 063 / SECURITY", "INTERNAL SECURITY // RESTRICTED",
         "The researchers intend to release the findings without sponsor authorization. Command has\nclassified unrestricted transmission of Experiment 42 as a critical security threat."},
        {"LOG 009 / REACTOR", "EMERGENCY SYSTEMS // FINAL ENTRY",
         "Protocol Zero is irreversible once initiated. Even a successful archive recovery cannot\nstop the purge. Whoever finds this, don't try to save the station. Get the research out."}
    };
    const Record& record = records[activeTerminal_ - FirstLog];
    const Cinematics* font = cinematics_;
    DrawRectangle(0, 0, 1280, 720, Fade(Black, .76f));
    DrawRectangle(138, 147, 1004, 423, Black);
    DrawRectangleLines(138, 147, 1004, 423, Grid);
    DrawLine(138, 147, 1142, 147, Teal);
    if (font != nullptr) font->DrawClocks(SecondsRemaining(), elapsedGameplay_, TimerColor());
    TerminalText(font, "CHRONOS OS", 169, 171, 33, Teal, Cinematics::Heading);
    TerminalText(font, "SECURE RESEARCH ENVIRONMENT / ARCHIVE", 170, 219, 15, Muted, Cinematics::Mono);
    DrawLine(169, 250, 1111, 250, Grid);
    TerminalText(font, record.id, 170, 272, 18, Amber, Cinematics::Mono);
    TerminalText(font, record.title, 170, 310, 24, Cream, Cinematics::Heading);
    TerminalText(font, record.body, 170, 376, 19, Cream);
    DrawLine(169, 503, 1111, 503, Grid);
    TerminalText(font, "ESC  CLOSE RECORD", 170, 525, 16, Teal, Cinematics::Mono);
}

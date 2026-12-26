// The row look of MKW Together's and Orbitals Together's settings rows (their ui/menu/option_rows.h), which the shared
// start-screen look fills (ui/launcher/launcher_look.cpp, sinedgiveaways/bibliotheque-commune). This project's own rows
// are MTF Recomp's (ui/option_rows.h) and do not take a look yet: only the type is here, for launcher_look_rows.
#pragma once
#include "imgui.h"

struct OptLook {
    ImU32 select, select_off;   // the border of the row under the cursor, of one greyed out; group headings: group
    ImU32 divider;              // the line between the rows and the description
    ImU32 dim, off;             // descriptions and header cells; a greyed-out row's text
    ImU32 arrow;                // a choice's arrows at rest
    ImU32 label, value, value_default;
    ImU32 note, note_off;       // the note under a value, under a greyed-out row's label
    ImU32 fill, fill_hot;       // a row's fill at rest, under the cursor
    ImU32 border, border_off;   // a row's border at rest, greyed out
    ImU32 cell_off;             // the border of a binding cell that takes no input
    ImU32 group, warn;          // opt_group's heading, opt_text's warning
    float radius;               // a row's corners, at 1080 lines
};

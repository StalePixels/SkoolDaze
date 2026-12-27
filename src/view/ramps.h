/* The colours of the program, indexes 224 to 255 of Layer 2. The values are
 * 0xRGB with 3 bits each. */
#ifndef RAMPS_H
#define RAMPS_H

#define C_FLASH      223        /* a flashing shield. In the set skool */
#define C_PANEL      147        /* the ground of the panel's boxes. In the set skool */
#define C_PANEL_TEXT 155        /* and their letters */

#define C_CHALK      224
#define C_PAPER      225        /* a speech bubble */
#define C_INK        226
#define C_TEXT       228        /* 228 to 235: letters on the stage, one a row */
/* The bubble of a teacher, in front of the sprites. */
#define C_LINES      240        /* its letters */
#define C_LINES_BACK 241        /* 241 ERIC, 242 BOY WANDER, 243 the others, 244 the safe */

#define V_CHALK      0x776
#define V_PAPER      0x777
#define V_INK        0x112
#define V_TEXT       0x777, 0x777, 0x776, 0x775, 0x774, 0x763, 0x752, 0x641
#define V_LINES      0x777
#define V_LINES_BACK 0x500, 0x405, 0x031, 0x000

#endif

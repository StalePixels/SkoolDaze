/* The numbers of what a person can do. In the original they are the addresses
 * of its routines: the command lists on the tape have them. The others have
 * the same kind of number, so that a log of the original can be compared. */
#ifndef ROUTINES_H
#define ROUTINES_H

#include "rules/rules.h"

/* commands of the lists, and the points where a command goes on */
#define NOTHING         25247
#define STROLL          25303
#define STROLL_ON       25317
#define GO_TO           25534
#define GO_ON           25553
#define GO_RANDOM       27111
#define STAMPEDE        27246
#define STAMPEDE_AFTER  27266
#define STROLLS_ON      27442
#define STROLLS         27453
#define SIGNAL_DOWN     27476
#define SIGNAL_UP       27480
#define FIND_SEAT       27808
#define ANSWER          31162
#define ANSWERED        31178
#define RESTART_EARLY   31807
#define RESTART         31815
#define SET_ALWAYS      31834
#define SET_ALWAYS_2    31838   /* the same: some lists go in four bytes later */
#define DINNER          31854
#define DINNER_RIGHT    31861
#define DINNER_LEFT     31895
#define CLASS_ALONE     32048
#define ALONE_WIPED     32068
#define ALONE_MIDDLE    32084
#define ALONE_WROTE     32097
#define ALONE_ESSAY     32110
#define ALONE_PAGE      32115
#define ALONE_WALKED    32129
#define SIT_DOWN        32132
#define SIT_DOWN_SAID   32155
#define WRITE           32158
#define WROTE           32164
#define WRITE_IF_EARLY  32167
#define CLASS           32178
#define CLASS_ERIC      62208
#define ABSENT_TOLD     62219
#define ABSENT_PAGE     62225
#define CLASS_CHECK     62260
#define HIT_TOLD        62284
#define HIT_CHECK       62297
#define BOARD_TOLD      62348
#define CLASS_WIPED     62375
#define CLASS_MIDDLE    62391
#define CLASS_WROTE     62404
#define CLASS_ESSAY     62417
#define CLASS_WALK      62429
#define CLASS_WALKED    62451
#define QUESTIONS       62464
#define QUESTIONS_CHECK 62468
#define QUESTION_ASKED  62489
#define QUESTION_NEXT   62493
#define FIND_ERIC       63374
#define LINES_2000      63456
#define LINES_2000_SAID 63462
#define TELL_ERIC       63488
#define TOLD_ERIC       63525
#define TOLD_PRESS_U    63543
#define SEND_HOME       63964
#define SENT_HOME       63996
#define MUMPS_AGAIN     64035

/* tasks: a command waits for them */
#define TASK_WALK          25404
#define TASK_UP            25484
#define TASK_DOWN          25488
#define TASK_WIPE          29148
#define TASK_WIPE_ON       29175
#define TASK_WRITE         29284
#define TASK_WRITE_ON      29329
#define TASK_SPEAK         31110
#define TASK_SPEAK_WAIT    31116
#define TASK_SPEAK_ON      31130
#define TASK_SEARCH        31648
#define TASK_SEARCH_STRIDE 31739
#define TASK_LISTEN        31944
#define LOW_SEARCH         160  /* the low bytes of the two of the search */
#define LOW_SEARCH_STRIDE  251

/* what goes before all else */
#define BUSY_DOWN       27206
#define BUSY_PUSHED     27733
#define BUSY_PUSHED_2   27748
#define BUSY_SEAT       27772
#define BUSY_PELLET     27932
#define BUSY_PELLET_UP  28102
#define BUSY_HIT_1      28544
#define BUSY_HIT_2      28558
#define BUSY_HIT_3      28642
#define BUSY_HIT_4      28655
#define BUSY_FIRE_1     28716
#define BUSY_FIRE_2     28733
#define BUSY_FIRE_3     28744
#define BUSY_FIRE_4     28775
#define BUSY_FIRE_5     28786
#define BUSY_FIRE_6     28799
#define BUSY_FIND       63390

/* beside the command */
#define ALWAYS_TRIP     27126
#define ALWAYS_HIT      28446
#define ALWAYS_FIRE     28672
#define ALWAYS_FAST     32234
#define ALWAYS_MUMPS    64042

uint8_t lesson_task(person_t *p);

#endif

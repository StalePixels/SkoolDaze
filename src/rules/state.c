/* The state that the rules, the view and the tests share. */
#include "rules/rules.h"

person_t people[PEOPLE];
state_t g;
tables_t tables;
uint8_t dirty[88];

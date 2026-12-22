#include "cardwait.h"
#include <string.h>

#define SLOW_MS 200           // montar que tarde mas se nota
#define SAY_EVERY 300000u

CardWait gCard;

void CardWait::next(uint32_t now) {
  static const uint16_t SECS[] = { 30, 60, 120, 240, 300 };
  at = now;
  wait = SECS[tries] * 1000u;
  if (tries < 4) tries++;
}

void CardWait::boot(bool mounted) {
  *this = CardWait();
  st = mounted ? CARD_OK : CARD_ABSENT;
}

void CardWait::lost(uint32_t now, int16_t spot) {
  if (st >= CARD_OTHER) return;
  set(once, spot, true);
  st = CARD_WAIT;
  next(now);
}

void CardWait::noMem(uint32_t now) {
  if (st >= CARD_OTHER) return;
  st = CARD_MEM;
  next(now);
}

bool CardWait::due(uint32_t now, bool quiet) const {
  return (st == CARD_MEM || (st == CARD_WAIT && (!slow || quiet))) && now - at >= wait;
}

void CardWait::mounted(uint32_t now, CardMount r, uint32_t ms) {
  slow = ms > SLOW_MS;
  if (r == CM_OTHER) st = CARD_OTHER;
  if (r == CM_NO) next(now);
}

void CardWait::set(uint8_t *b, int16_t s, bool v) {
  if (s < 0 || s >= CARD_SPOTS) return;
  if (v) b[s >> 3] |= 1 << (s & 7);
  else b[s >> 3] &= ~(1 << (s & 7));
}

void CardWait::forget() {
  memset(once, 0, sizeof(once));
  memset(off, 0, sizeof(off));
}

int CardWait::skips() const {
  int n = 0;
  for (int s = 0; s < CARD_SPOTS; s++) n += skipped(s);
  return n;
}

bool CardWait::say(uint32_t now, int id, bool seen) {
  if (id < 0) saying = -1;
  if (id < 0 || !seen || (id == saying && now - sayAt < SAY_EVERY)) return false;
  said(now, id);
  return true;
}

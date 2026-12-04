#include "guest.h"
#include <string.h>

uint8_t guestGx(uint8_t kind, uint8_t mode) {
  if (kind > GX_DECLINE || mode > GS_WORK) return GX_NORMAL;
  return kind | (mode << 3);
}

uint8_t guestKind(uint8_t gx) {
  uint8_t kind = gx & 7;
  if ((gx & 0x60) || kind > GX_DECLINE || ((gx >> 3) & 3) > GS_WORK) return GX_NORMAL;
  return kind;
}

uint8_t guestMode(uint8_t gx) {
  return guestKind(gx) ? (gx >> 3) & 3 : 0;
}

uint16_t guestHour(uint32_t wall) { return (uint16_t)(wall / 3600); }
int16_t guestHourDiff(uint16_t a, uint16_t b) { return (int16_t)(a - b); }

uint32_t guestHourToWall(uint16_t hour, uint32_t nowWall) {
  int64_t seconds = ((int64_t)(nowWall / 3600) + guestHourDiff(hour, guestHour(nowWall))) * 3600;
  if (seconds < 0) return 0;
  return seconds > UINT32_MAX ? UINT32_MAX : (uint32_t)seconds;
}

bool guestCanInviteAt(uint8_t mode, uint32_t wall) {
  uint16_t minute = (wall / 60) % 1440;
  switch (mode) {
    case GS_STAY: return minute >= 7 * 60 && minute <= 20 * 60;
    case GS_NIGHT: return minute >= 12 * 60 && minute <= 21 * 60 + 30;
    case GS_WORK: return minute >= 6 * 60 && minute <= 14 * 60;
    default: return false;
  }
}

static uint32_t hourCeil(uint32_t wall) { return wall / 3600 + (wall % 3600 != 0); }

uint16_t guestReplyDeadline(uint8_t mode, uint32_t wall) {
  uint32_t midnight = wall / 86400 * 24;
  if (mode == GS_NIGHT) return (uint16_t)(midnight + 22);
  if (mode == GS_WORK) return (uint16_t)(midnight + 15);
  return (uint16_t)(hourCeil(wall) + 12);
}

uint16_t guestEndHour(uint8_t mode, uint32_t wall) {
  uint32_t midnight = wall / 86400 * 24;
  if (mode == GS_NIGHT) return (uint16_t)(midnight + 9 + (wall % 86400 >= 7 * 3600 ? 24 : 0));
  if (mode == GS_WORK) {
    uint32_t earliest = hourCeil(wall) + 2;
    return (uint16_t)(earliest > midnight + 17 ? earliest : midnight + 17);
  }
  return (uint16_t)(hourCeil(wall) + 24);
}

uint16_t guestGraceEnd(uint8_t mode, uint16_t deadline, uint32_t nowWall) {
  uint32_t last = guestHourToWall(deadline, nowWall);
  uint16_t end = guestEndHour(mode, last ? last - 1 : 0);  // contesto justo antes del plazo
  return guestHourDiff(end, deadline) > 12 ? (uint16_t)(deadline + 12) : end;
}

uint16_t guestClampEnd(uint16_t end, uint32_t nowWall) {
  uint16_t now = guestHour(nowWall);
  int16_t delta = guestHourDiff(end, now);
  // La hora entera debe dejar al menos sesenta minutos, aun a las xx:59.
  int first = 1 + (nowWall % 3600 != 0);
  if (delta < first) return (uint16_t)(now + first);
  if (delta > 26) return (uint16_t)(now + 26);
  return end;
}

bool guestFixCooldown(uint32_t &lastInviteAt, uint32_t now) {
  if (!now || lastInviteAt <= now || lastInviteAt - now <= 3600) return false;
  lastInviteAt = now;
  return true;
}

bool guestCooldownOver(uint32_t lastInviteAt, uint32_t now) {
  return !lastInviteAt || (now >= lastInviteAt && now - lastInviteAt >= 86400);
}

bool guestTakePlayDay(GuestState &state, uint16_t dayNow) {
  if (state.played && state.playDay == dayNow) return false;
  state.playDay = dayNow;
  state.played = 1;
  return true;
}

uint16_t guestWorkProgress(uint32_t startWall, uint32_t endWall, uint32_t nowWall) {
  if (endWall <= startWall || nowWall <= startWall) return 0;
  if (nowWall >= endWall) return 1000;
  return (uint16_t)((uint64_t)(nowWall - startWall) * 1000 / (endWall - startWall));
}

uint16_t guestReportNumber(uint8_t mode, uint32_t startWall, uint32_t endWall) {
  uint32_t seed = (startWall * 2654435761u) ^ (endWall * 16777619u) ^ mode;
  seed ^= seed >> 16;
  if (mode == GS_WORK) return (uint16_t)(30 + seed % 240);
  if (mode == GS_STAY) return (uint16_t)(1 + seed % 9);
  return 2;  // dos camitas
}

bool guestLoadBlob(GuestState &out, const uint8_t *blob, size_t n) {
  if (!blob || !n) return false;
  GuestState s;
  if (n == sizeof(GuestState) && blob[0] == GUEST_VERSION) {
    memcpy(&s, blob, n);
  } else if (n == GUEST_V1_SIZE && blob[0] == 1) {
    memcpy(&s, blob, n);  // lo de la version 2 se queda como en GuestState()
    s.version = GUEST_VERSION;
    s.report.met = s.report.on ? 1 : 0;  // era relleno: un informe ya pendiente se cuenta entero, como antes
  } else {
    return false;
  }
  if (s.answeredAt >= GUEST_ANSWERED) s.answeredAt = 0;
  out = s;
  return true;
}

void guestNoteAnswered(GuestState &state, uint32_t inviteId) {
  if (!inviteId || guestWasAnswered(state, inviteId)) return;
  if (state.answeredAt >= GUEST_ANSWERED) state.answeredAt = 0;
  state.answered[state.answeredAt] = inviteId;
  state.answeredAt = (uint8_t)((state.answeredAt + 1) % GUEST_ANSWERED);
}

bool guestWasAnswered(const GuestState &state, uint32_t inviteId) {
  if (!inviteId) return false;
  for (uint8_t i = 0; i < GUEST_ANSWERED; i++)
    if (state.answered[i] == inviteId) return true;
  return false;
}
